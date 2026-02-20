#include "AppManager.h"
#include "gui/MainWindow.h"
#include "audio/OpusEngine.h"
#include "network/NetworkManager.h"
#include "system/KeyboardHook.h"
#include "system/ProtocolHandler.h"

#include <iostream>
#include <chrono>
#include <cmath>

// ============================================================================
// Mock Audio Device (Simulating WASAPI Capture/Render)
// ============================================================================
class MockAudioDevice {
public:
    using CaptureCallback = std::function<void(const std::vector<int16_t>& pcm)>;

    MockAudioDevice() : running_(false) {}
    ~MockAudioDevice() { Stop(); }

    void Start(CaptureCallback cb) {
        callback_ = cb;
        running_ = true;
        capture_thread_ = std::thread(&MockAudioDevice::CaptureLoop, this);
    }

    void Stop() {
        running_ = false;
        if (capture_thread_.joinable()) capture_thread_.join();
    }

    void Play(const std::vector<int16_t>& pcm) {
        // Simulate playback (just drop data or log)
        // std::cout << "[AudioDevice] Playing " << pcm.size() << " samples" << std::endl;
    }

private:
    void CaptureLoop() {
        // 48kHz, 20ms = 960 samples
        std::vector<int16_t> buffer(960);
        int phase = 0;
        
        while (running_) {
            auto start = std::chrono::steady_clock::now();

            // Generate dummy audio (sine wave)
            for (int i = 0; i < 960; ++i) {
                buffer[i] = static_cast<int16_t>(3000 * sin(phase * 0.01));
                phase++;
            }

            if (callback_) callback_(buffer);

            // Sleep to simulate 20ms interval
            std::this_thread::sleep_until(start + std::chrono::milliseconds(20));
        }
    }

    std::atomic<bool> running_;
    std::thread capture_thread_;
    CaptureCallback callback_;
};

// ============================================================================
// AppManager Implementation
// ============================================================================

// Global/Static instance for callbacks if needed (though we use lambdas here)
static AppManager* g_Instance = nullptr;

AppManager& AppManager::GetInstance() {
    if (!g_Instance) g_Instance = new AppManager(); // Leaky for simplicity or use proper singleton
    return *g_Instance;
}

AppManager::AppManager() {
    g_Instance = this;
}

AppManager::~AppManager() {
    Shutdown();
    g_Instance = nullptr;
}

bool AppManager::Initialize(HINSTANCE hInstance, int nCmdShow, const std::string& cmd_line) {
    std::cout << "[AppManager] Initializing..." << std::endl;

    // 1. Parse Arguments (purevoice://room/1234)
    protocol_ = std::make_unique<PureVoice::ProtocolHandler>();
    ParseLaunchArgs(cmd_line);

    // 2. Initialize GUI
    gui_ = std::make_unique<PureVoice::MainWindow>();
    // Assuming MainWindow::Initialize takes hInstance and cmdShow
    if (!gui_->Initialize(hInstance, nCmdShow)) {
         std::cerr << "[AppManager] Failed to init GUI" << std::endl;
         return false;
    }
    gui_->SetRoomID(current_room_id_);

    // 3. Initialize Audio Engine (Codec)
    audio_engine_ = std::make_unique<OpusEngine>();
    if (!audio_engine_->Initialize()) {
        std::cerr << "[AppManager] Failed to init OpusEngine" << std::endl;
        return false;
    }

    // 4. Initialize Network
    network_ = std::make_unique<NetworkManager>();
    if (!network_->Initialize()) {
        std::cerr << "[AppManager] Failed to init Network" << std::endl;
        return false;
    }

    // Set Network Callbacks
    network_->SetSignalingCallback([this](const std::string& msg) {
        this->OnNetworkMessage(msg);
    });

    network_->SetAudioCallback([this](const std::vector<uint8_t>& data, uint32_t sender_id) {
        this->OnAudioData(data, sender_id);
    });

    // 5. Connect to Signaling Server
    // We get the room ID from args, or default
    std::string url = "ws://localhost:8080/ws?room=" + (current_room_id_.empty() ? "default" : current_room_id_);
    network_->ConnectSignaling(url);

    // 6. Initialize System Hooks (PTT)
    // Using singleton pattern for KeyboardHook
    PureVoice::KeyboardHook::GetInstance().StartHook(0x56, [this](PureVoice::PTTEvent event) {
        bool is_talking = (event == PureVoice::PTTEvent::Voice_Start);
        this->OnPTTStatusChanged(is_talking);
    });

    // 7. Start Mock Audio Device (Simulating Microphone)
    // In reality, this would be WASAPI Capture
    static MockAudioDevice mock_mic;
    mock_mic.Start([this](const std::vector<int16_t>& pcm) {
        if (is_talking_) {
            // Encode
            std::vector<uint8_t> opus_packet;
            int bytes = audio_engine_->Encode(pcm, opus_packet);
            if (bytes > 0) {
                // Send via UDP
                // Need target IP/Port (usually from signaling), using dummy for now
                network_->SendAudioPacket(opus_packet, "127.0.0.1", 12345);
            }
        }
    });

    is_running_ = true;
    return true;
}

void AppManager::Run() {
    std::cout << "[AppManager] Running..." << std::endl;
    
    // Main Message Loop
    MSG msg;
    ZeroMemory(&msg, sizeof(msg));
    
    while (is_running_) {
        // Handle Windows Messages
        while (PeekMessage(&msg, NULL, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT) {
                is_running_ = false;
                break;
            }
        }
        
        if (!is_running_) break;

        // Render Frame
        if (gui_) {
            gui_->RenderFrame();
        }
        
        // Sleep to prevent 100% CPU usage in this glue loop if RenderFrame doesn't block/vsync
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
}

void AppManager::Shutdown() {
    is_running_ = false;

    // Singleton cleanup
    PureVoice::KeyboardHook::GetInstance().StopHook();
    if (network_) network_->Shutdown();
    if (audio_engine_) audio_engine_->Destroy();
    
    // Release resources in reverse order of creation roughly
    protocol_.reset();
    // hook_ is gone
    network_.reset();
    audio_engine_.reset();
    gui_.reset();

    std::cout << "[AppManager] Shutdown complete." << std::endl;
}

void AppManager::ParseLaunchArgs(const std::string& cmd_line) {
    // Basic parsing logic
    if (cmd_line.find("purevoice://") != std::string::npos) {
        // Extract room ID
        // purevoice://room/12345
        size_t pos = cmd_line.find_last_of('/');
        if (pos != std::string::npos) {
            current_room_id_ = cmd_line.substr(pos + 1);
        }
    }
    if (current_room_id_.empty()) current_room_id_ = "1001"; // Default
    
    std::cout << "[AppManager] Room ID: " << current_room_id_ << std::endl;
}

void AppManager::OnPTTStatusChanged(bool is_talking) {
    is_talking_ = is_talking;
    std::cout << "[AppManager] PTT: " << (is_talking ? "TALKING" : "MUTE") << std::endl;
    
    if (gui_) {
        gui_->SetPTTStatus(is_talking);
    }
}

void AppManager::OnNetworkMessage(const std::string& json_msg) {
    // Handle signaling messages (Thread-safe logic needed if accessing shared state)
    std::lock_guard<std::mutex> lock(state_mutex_);
    
    std::cout << "[AppManager] Signaling Msg: " << json_msg << std::endl;

    // Mock parsing: Check if it's "joined_room"
    if (json_msg.find("joined_room") != std::string::npos) {
        // Extract IP/Port (Mock)
        my_ip_ = "127.0.0.1"; // Parsed from JSON
        my_port_ = 12345;     // Parsed from JSON
        
        // Start UDP Listener
        if (network_) {
            network_->StartUDP(my_ip_, my_port_);
        }
    }
}

void AppManager::OnAudioData(const std::vector<uint8_t>& data, uint32_t sender_id) {
    // Decode Audio
    std::vector<int16_t> pcm_out;
    int samples = audio_engine_->Decode(data, pcm_out);
    
    if (samples > 0) {
        // Play Audio (Simulated)
        static MockAudioDevice mock_speaker;
        mock_speaker.Play(pcm_out);
    }
}
