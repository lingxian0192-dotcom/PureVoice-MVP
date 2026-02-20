#pragma once

#include <string>
#include <functional>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>

// Minimal NetworkManager for Glue Code integration
class NetworkManager {
public:
    using SignalingCallback = std::function<void(const std::string& json_msg)>;
    using AudioCallback = std::function<void(const std::vector<uint8_t>& audio_data, uint32_t sender_id)>;

    NetworkManager();
    ~NetworkManager();

    // Initialize network resources (Winsock)
    bool Initialize();
    
    // Cleanup resources
    void Shutdown();

    // Connect to Signaling Server (WebSocket)
    void ConnectSignaling(const std::string& url);
    
    // Send JSON message to Signaling Server
    void SendSignalingMessage(const std::string& json_msg);

    // Start UDP Socket for Audio
    bool StartUDP(const std::string& local_ip, int port);

    // Send Audio Packet via UDP
    void SendAudioPacket(const std::vector<uint8_t>& data, const std::string& target_ip, int target_port);

    // Set callbacks
    void SetSignalingCallback(SignalingCallback cb) { signaling_callback_ = cb; }
    void SetAudioCallback(AudioCallback cb) { audio_callback_ = cb; }

private:
    void SignalingThreadFunc();
    void UDPThreadFunc();

    std::atomic<bool> running_{false};
    std::thread signaling_thread_;
    std::thread udp_thread_;
    
    SignalingCallback signaling_callback_;
    AudioCallback audio_callback_;
    
    // Mock state for simulation
    bool connected_{false};
};
