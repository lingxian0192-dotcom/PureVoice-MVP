#pragma once
#include <windows.h>
#include <functional>
#include <mutex>

namespace PureVoice {
    enum class PTTEvent {
        Voice_Start,
        Voice_Stop
    };

    using PTTCallback = std::function<void(PTTEvent)>;

    class KeyboardHook {
    public:
        static KeyboardHook& GetInstance();
        
        // Disable copy/move
        KeyboardHook(const KeyboardHook&) = delete;
        KeyboardHook& operator=(const KeyboardHook&) = delete;

        // Initialize the hook with the key code to listen for (e.g., VK_Xbutton1 for Mouse 4, or a specific key)
        bool StartHook(int targetKeyCode, PTTCallback callback);
        void StopHook();
        
        bool IsHookActive() const { return m_hook != nullptr; }

    private:
        KeyboardHook() = default;
        ~KeyboardHook();

        static LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);

        HHOOK m_hook = nullptr;
        int m_targetKeyCode = 0;
        PTTCallback m_callback;
        bool m_isPressed = false;
        
        // Ensure thread safety for callback access if needed, though hook runs on UI thread usually
        std::mutex m_mutex;
    };
}
