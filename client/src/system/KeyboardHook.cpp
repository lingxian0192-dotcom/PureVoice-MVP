#include "KeyboardHook.h"
#include <iostream>

namespace PureVoice {

    KeyboardHook& KeyboardHook::GetInstance() {
        static KeyboardHook instance;
        return instance;
    }

    KeyboardHook::~KeyboardHook() {
        StopHook();
    }

    bool KeyboardHook::StartHook(int targetKeyCode, PTTCallback callback) {
        std::lock_guard<std::mutex> lock(m_mutex);
        
        if (m_hook) {
            StopHook();
        }

        m_targetKeyCode = targetKeyCode;
        m_callback = callback;
        m_isPressed = false;

        // Install the hook
        m_hook = SetWindowsHookEx(WH_KEYBOARD_LL, LowLevelKeyboardProc, GetModuleHandle(NULL), 0);
        
        if (!m_hook) {
            std::cerr << "Failed to install keyboard hook!" << std::endl;
            return false;
        }

        return true;
    }

    void KeyboardHook::StopHook() {
        std::lock_guard<std::mutex> lock(m_mutex);
        
        if (m_hook) {
            UnhookWindowsHookEx(m_hook);
            m_hook = nullptr;
        }
    }

    LRESULT CALLBACK KeyboardHook::LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
        if (nCode >= 0) {
            KBDLLHOOKSTRUCT* pKey = (KBDLLHOOKSTRUCT*)lParam;
            
            // Access singleton safely
            auto& instance = GetInstance();
            
            // Check if it's our target key
            if (pKey->vkCode == instance.m_targetKeyCode) {
                
                // Key Down
                if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
                    if (!instance.m_isPressed) {
                        instance.m_isPressed = true;
                        if (instance.m_callback) {
                            instance.m_callback(PTTEvent::Voice_Start);
                        }
                    }
                    // Swallow the key press if we want to prevent other apps from seeing it?
                    // Typically for PTT we might want to let it pass through unless it's a dedicated PTT key.
                    // For now, let's allow pass-through.
                }
                
                // Key Up
                else if (wParam == WM_KEYUP || wParam == WM_SYSKEYUP) {
                    if (instance.m_isPressed) {
                        instance.m_isPressed = false;
                        if (instance.m_callback) {
                            instance.m_callback(PTTEvent::Voice_Stop);
                        }
                    }
                }
            }
        }
        
        // Pass to next hook
        return CallNextHookEx(NULL, nCode, wParam, lParam);
    }
}
