#pragma once

#include "GBJoypad.hpp"
#include <cstdint>
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>

namespace GBZ80
{
    // Forward declarations
    class NetworkManager;

    class InputDriver
    {
    public:
        /// @brief Create input driver with optional network manager
        /// @param net_mgr Shared network manager (optional, for UDP input)
        explicit InputDriver(NetworkManager *net_mgr = nullptr);
        ~InputDriver();

        // Initialize raw input mode for keyboard capture
        void enableRawMode();
        void disableRawMode();

        // Poll for keyboard input and update joypad
        void pollInput(GBJoypad &joypad);

        // Non-blocking check if input is available
        bool isInputAvailable() const;

    private:
        struct termios original_termios_;
        bool raw_mode_enabled_;

        // Map keyboard keys to Game Boy buttons
        void handleKey(char key, GBJoypad &joypad);
        void releaseAllKeys(GBJoypad &joypad);

        // Network input helpers
        void handleNetworkPacket(const uint8_t *data, size_t len, GBJoypad &joypad);

        // Currently pressed keys
        uint8_t pressed_keys_;

        // Network input state
        NetworkManager *net_mgr_;
    };

} // namespace GBZ80
