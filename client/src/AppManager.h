#pragma once

#include <memory>
#include <string>
#include <thread>
#include <mutex>
#include <atomic>
#include <vector>

// Forward declarations to reduce compilation dependencies
namespace PureVoice {
    class MainWindow;
    class KeyboardHook;
    class ProtocolHandler;
}
class OpusEngine;
class NetworkManager;

#include <windows.h>

class AppManager {
public:
    AppManager();
    ~AppManager();

    // Singleton access (optional, but useful for callbacks)
    static AppManager& GetInstance();

    // Main entry point logic
    bool Initialize(HINSTANCE hInstance, int nCmdShow, const std::string& cmd_line);
    void Run();
    void Shutdown();

    // Thread-safe status updates
    void OnPTTStatusChanged(bool is_talking);
    void OnNetworkMessage(const std::string& json_msg);
    void OnAudioData(const std::vector<uint8_t>& data, uint32_t sender_id);

private:
    // Core Modules
    std::unique_ptr<PureVoice::MainWindow> gui_;
    std::unique_ptr<OpusEngine> audio_engine_;
    std::unique_ptr<NetworkManager> network_;
    // KeyboardHook is a singleton, so we don't own it
    // std::unique_ptr<PureVoice::KeyboardHook> hook_; 
    std::unique_ptr<PureVoice::ProtocolHandler> protocol_;

    // State
    std::atomic<bool> is_running_{false};
    std::atomic<bool> is_talking_{false};
    std::string current_room_id_;
    std::string my_ip_;
    int my_port_ = 0;

    // Thread Safety
    std::mutex state_mutex_;

    // Private helpers
    void ParseLaunchArgs(const std::string& cmd_line);
    void HandleSignalingMessage(const std::string& msg);
};
