import asyncio
import websockets
import json
import logging
from typing import Dict, Set

# 配置日志
logging.basicConfig(level=logging.INFO, format='%(asctime)s - %(levelname)s - %(message)s')
logger = logging.getLogger(__name__)

# 全局状态：房间管理
# key: room_id, value: {user_id: websocket}
rooms: Dict[str, Dict[str, websockets.WebSocketServerProtocol]] = {}
# key: websocket, value: (room_id, user_id)
clients: Dict[websockets.WebSocketServerProtocol, tuple] = {}

async def broadcast_room_sync(room_id: str):
    if room_id not in rooms:
        return

    peers = []
    # 收集当前房间所有用户的信息（为了简化，这里没有存储 public_ip/port，只存储 user_id）
    # 在实际应用中，PeerInfo 应包含更多信息
    for uid in rooms[room_id]:
        peers.append({
            "user_id": uid,
            "public_ip": "127.0.0.1", # Mock IP for local test
            "public_port": 0          # Mock Port
        })
    
    sync_msg = json.dumps({
        "event": "room_sync",
        "peers": peers
    })
    
    # 广播给房间内所有人
    active_ws = []
    for uid, ws in rooms[room_id].items():
        try:
            await ws.send(sync_msg)
            active_ws.append(ws)
        except websockets.exceptions.ConnectionClosed:
            pass # 连接已断开，稍后清理
            
    logger.info(f"Broadcast to room {room_id}: {len(active_ws)} peers")

async def handler(websocket):
    remote_addr = websocket.remote_address
    logger.info(f"New connection from {remote_addr}")
    
    try:
        async for message in websocket:
            try:
                data = json.loads(message)
                action = data.get("action")
                
                if action == "join_room":
                    room_id = data.get("room_id")
                    user_id = data.get("user_id")
                    
                    if not room_id or not user_id:
                        continue
                        
                    # 注册用户
                    if room_id not in rooms:
                        rooms[room_id] = {}
                    
                    rooms[room_id][user_id] = websocket
                    clients[websocket] = (room_id, user_id)
                    
                    logger.info(f"User {user_id} joined room {room_id}")
                    
                    # 广播更新
                    await broadcast_room_sync(room_id)
                    
            except json.JSONDecodeError:
                logger.error("Invalid JSON received")
                
    except websockets.exceptions.ConnectionClosed:
        pass
    finally:
        # 清理断开的连接
        if websocket in clients:
            room_id, user_id = clients[websocket]
            del clients[websocket]
            
            if room_id in rooms and user_id in rooms[room_id]:
                del rooms[room_id][user_id]
                logger.info(f"User {user_id} left room {room_id}")
                
                if not rooms[room_id]:
                    del rooms[room_id]
                    logger.info(f"Room {room_id} deleted (empty)")
                else:
                    await broadcast_room_sync(room_id)

async def main():
    logger.info("Starting Python Signaling Server on :8080...")
    async with websockets.serve(handler, "0.0.0.0", 8080):
        await asyncio.Future()  # run forever

if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        logger.info("Server stopped.")
