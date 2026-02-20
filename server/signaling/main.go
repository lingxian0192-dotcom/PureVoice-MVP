package main

import (
	"encoding/json"
	"log"
	"net"
	"net/http"
	"strconv"
	"sync"
	"time"

	"github.com/gorilla/websocket"
)

// Constants for WebSocket configuration
const (
	writeWait      = 10 * time.Second
	pongWait       = 60 * time.Second
	pingPeriod     = (pongWait * 9) / 10
	maxMessageSize = 512
)

// Peer represents a connected client in a room
type Peer struct {
	Conn       *websocket.Conn
	Send       chan []byte
	UserID     string
	RoomID     string
	PublicIP   string
	PublicPort int
}

// Global state
var (
	// rooms stores active rooms and their peers
	// key: room_id, value: map[user_id]*Peer
	rooms = make(map[string]map[string]*Peer)
	mu    sync.RWMutex

	// upgrader upgrades HTTP connections to WebSocket
	upgrader = websocket.Upgrader{
		ReadBufferSize:  1024,
		WriteBufferSize: 1024,
		CheckOrigin: func(r *http.Request) bool {
			return true // Allow all origins
		},
	}
)

// Message structures
type JoinRoomMessage struct {
	Action    string `json:"action"`
	RoomID    string `json:"room_id"`
	UserID    string `json:"user_id"`
	RouteMode string `json:"route_mode"`
	LocalIP   string `json:"local_ip"`
	LocalPort int    `json:"local_port"`
}

type PeerInfo struct {
	UserID     string `json:"user_id"`
	PublicIP   string `json:"public_ip"`
	PublicPort int    `json:"public_port"`
}

type RoomSyncMessage struct {
	Event string     `json:"event"`
	Peers []PeerInfo `json:"peers"`
}

func main() {
	http.HandleFunc("/ws", handleWebSocket)

	log.Println("Signaling server starting on :8080...")
	if err := http.ListenAndServe(":8080", nil); err != nil {
		log.Fatal("ListenAndServe: ", err)
	}
}

// handleWebSocket handles incoming WebSocket requests
func handleWebSocket(w http.ResponseWriter, r *http.Request) {
	conn, err := upgrader.Upgrade(w, r, nil)
	if err != nil {
		log.Println("Upgrade error:", err)
		return
	}

	// Parse Public IP and Port from RemoteAddr
	host, portStr, err := net.SplitHostPort(r.RemoteAddr)
	if err != nil {
		log.Println("SplitHostPort error:", err)
		conn.Close()
		return
	}

	port, err := strconv.Atoi(portStr)
	if err != nil {
		log.Println("Port parse error:", err)
		conn.Close()
		return
	}

	peer := &Peer{
		Conn:       conn,
		Send:       make(chan []byte, 256),
		PublicIP:   host,
		PublicPort: port,
	}

	// Start the write pump in a separate goroutine
	go peer.writePump()

	// Start the read pump in the current goroutine
	peer.readPump()
}

// readPump pumps messages from the websocket connection to the hub
func (p *Peer) readPump() {
	defer func() {
		p.remove()
		p.Conn.Close()
	}()

	p.Conn.SetReadLimit(maxMessageSize)
	p.Conn.SetReadDeadline(time.Now().Add(pongWait))
	p.Conn.SetPongHandler(func(string) error {
		p.Conn.SetReadDeadline(time.Now().Add(pongWait))
		return nil
	})

	for {
		_, message, err := p.Conn.ReadMessage()
		if err != nil {
			if websocket.IsUnexpectedCloseError(err, websocket.CloseGoingAway, websocket.CloseAbnormalClosure) {
				log.Printf("error: %v", err)
			}
			break
		}

		// Handle message
		var baseMsg map[string]interface{}
		if err := json.Unmarshal(message, &baseMsg); err != nil {
			log.Println("JSON parse error:", err)
			continue
		}

		action, ok := baseMsg["action"].(string)
		if !ok {
			continue
		}

		if action == "join_room" {
			var joinMsg JoinRoomMessage
			if err := json.Unmarshal(message, &joinMsg); err != nil {
				log.Println("Join payload error:", err)
				continue
			}

			if joinMsg.RoomID == "" || joinMsg.UserID == "" {
				continue
			}

			// Update peer info
			p.RoomID = joinMsg.RoomID
			p.UserID = joinMsg.UserID

			// Add to room
			p.add()
		}
	}
}

// writePump pumps messages from the hub to the websocket connection
func (p *Peer) writePump() {
	ticker := time.NewTicker(pingPeriod)
	defer func() {
		ticker.Stop()
		p.Conn.Close()
	}()

	for {
		select {
		case message, ok := <-p.Send:
			p.Conn.SetWriteDeadline(time.Now().Add(writeWait))
			if !ok {
				// The hub closed the channel.
				p.Conn.WriteMessage(websocket.CloseMessage, []byte{})
				return
			}

			w, err := p.Conn.NextWriter(websocket.TextMessage)
			if err != nil {
				return
			}
			w.Write(message)

			// Add queued chat messages to the current websocket message.
			n := len(p.Send)
			for i := 0; i < n; i++ {
				w.Write(<-p.Send)
			}

			if err := w.Close(); err != nil {
				return
			}
		case <-ticker.C:
			p.Conn.SetWriteDeadline(time.Now().Add(writeWait))
			if err := p.Conn.WriteMessage(websocket.PingMessage, nil); err != nil {
				return
			}
		}
	}
}

// add registers the peer to the room and broadcasts update
func (p *Peer) add() {
	mu.Lock()
	defer mu.Unlock()

	if _, ok := rooms[p.RoomID]; !ok {
		rooms[p.RoomID] = make(map[string]*Peer)
	}

	// If user already exists, we might want to kick the old one or update
	// For simplicity, we overwrite
	rooms[p.RoomID][p.UserID] = p
	log.Printf("User %s joined room %s", p.UserID, p.RoomID)

	// Broadcast sync
	broadcastRoomSyncLocked(p.RoomID)
}

// remove unregisters the peer and cleans up
func (p *Peer) remove() {
	mu.Lock()
	defer mu.Unlock()

	if p.RoomID == "" {
		return // Not in a room
	}

	if peers, ok := rooms[p.RoomID]; ok {
		if _, exists := peers[p.UserID]; exists {
			delete(peers, p.UserID)
			close(p.Send) // Close channel to stop writePump
			log.Printf("User %s left room %s", p.UserID, p.RoomID)

			if len(peers) == 0 {
				delete(rooms, p.RoomID)
				log.Printf("Room %s deleted (empty)", p.RoomID)
			} else {
				broadcastRoomSyncLocked(p.RoomID)
			}
		}
	}
}

// broadcastRoomSyncLocked sends the room state to all peers in the room.
// Caller must hold the lock.
func broadcastRoomSyncLocked(roomID string) {
	peers, ok := rooms[roomID]
	if !ok {
		return
	}

	// Prepare payload
	var peerList []PeerInfo
	for _, p := range peers {
		peerList = append(peerList, PeerInfo{
			UserID:     p.UserID,
			PublicIP:   p.PublicIP,
			PublicPort: p.PublicPort,
		})
	}

	syncMsg := RoomSyncMessage{
		Event: "room_sync",
		Peers: peerList,
	}

	msgBytes, err := json.Marshal(syncMsg)
	if err != nil {
		log.Println("JSON marshal error:", err)
		return
	}

	// Send to all peers
	for _, p := range peers {
		select {
		case p.Send <- msgBytes:
		default:
			// If buffer is full, we assume client is dead or too slow
			close(p.Send)
			delete(peers, p.UserID)
		}
	}
}
