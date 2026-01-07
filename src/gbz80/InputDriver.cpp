#include "InputDriver.hpp"
#include "NetworkManager.hpp"
#include <iostream>
#include <sys/select.h>
#include <cstring>
#include <sys/socket.h>
#include <algorithm>
#include <errno.h>

namespace GBZ80
{
    InputDriver::InputDriver(NetworkManager *net_mgr)
        : raw_mode_enabled_(false), pressed_keys_(0), net_mgr_(net_mgr)
    {
        std::memset(&original_termios_, 0, sizeof(original_termios_));
    }

    InputDriver::~InputDriver()
    {
        if (raw_mode_enabled_)
        {
            disableRawMode();
        }
    }

    void InputDriver::enableRawMode()
    {
        if (raw_mode_enabled_)
            return;

        // Get current terminal settings
        if (tcgetattr(STDIN_FILENO, &original_termios_) == -1)
        {
            return;
        }

        struct termios raw = original_termios_;

        // Disable canonical mode and echo, but keep input non-blocking
        raw.c_lflag &= ~(ICANON | ECHO);
        raw.c_cc[VMIN] = 0;  // Non-blocking read
        raw.c_cc[VTIME] = 0; // No timeout

        // Set raw mode
        if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1)
        {
            return;
        }

        raw_mode_enabled_ = true;
    }

    void InputDriver::disableRawMode()
    {
        if (!raw_mode_enabled_)
            return;

        // Restore terminal settings
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_termios_);

        raw_mode_enabled_ = false;
    }

    bool InputDriver::isInputAvailable() const
    {
        struct timeval tv = {0, 0};
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        int maxfd = STDIN_FILENO;

        int net_fd = (net_mgr_ && net_mgr_->isEnabled()) ? net_mgr_->getSocket() : -1;
        if (net_fd >= 0)
        {
            FD_SET(net_fd, &readfds);
            maxfd = std::max(maxfd, net_fd);
        }

        int ready = select(maxfd + 1, &readfds, nullptr, nullptr, &tv);
        if (ready <= 0)
            return false;

        if (FD_ISSET(STDIN_FILENO, &readfds))
            return true;
        if (net_fd >= 0 && FD_ISSET(net_fd, &readfds))
            return true;
        return false;
    }

    void InputDriver::pollInput(GBJoypad &joypad)
    {
        bool network_input_processed = false;

        // Process network input first via NetworkManager
        if (net_mgr_ && net_mgr_->isEnabled())
        {
            uint8_t buf[256];
            std::string src_host;
            uint16_t src_port;

            // Try to receive data from network manager
            ssize_t n = net_mgr_->recvFrom(buf, sizeof(buf) - 1, src_host, src_port);

            if (n > 0)
            {
                buf[n] = '\0'; // Null terminate for string processing
                std::cerr << "[InputDriver] Received " << n << " bytes from " << src_host
                          << ":" << src_port << std::endl;
                handleNetworkPacket(buf, static_cast<size_t>(n), joypad);
            }
            else if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK)
            {
                static int err_count = 0;
                if (++err_count == 1) // Log once
                {
                    std::cerr << "[InputDriver] recvFrom error: errno=" << errno
                              << " (" << strerror(errno) << "), socket=" << net_mgr_->getSocket() << std::endl;
                }
            }

            // When using network input, don't process keyboard at all
            // Network input uses explicit KEY/KEY_UP events, not polling
            return;
        }

        // Handle keyboard input (release all buttons first, they'll be re-pressed if keys are held)
        if (pressed_keys_ != 0)
        {
            releaseAllKeys(joypad);
        }

        char ch;
        ssize_t result;
        while (raw_mode_enabled_ && (result = read(STDIN_FILENO, &ch, 1)) == 1)
        {
            // Handle key press
            switch (ch)
            {
            // Arrow keys or WASD for directions
            case 'w':
            case 'W':
                joypad.pressButton(JoypadButton::Up);
                pressed_keys_ |= 0x01;
                break;
            case 's':
            case 'S':
                joypad.pressButton(JoypadButton::Down);
                pressed_keys_ |= 0x02;
                break;
            case 'a':
            case 'A':
                joypad.pressButton(JoypadButton::Left);
                pressed_keys_ |= 0x04;
                break;
            case 'd':
            case 'D':
                joypad.pressButton(JoypadButton::Right);
                pressed_keys_ |= 0x08;
                break;

            // Action buttons
            case 'y':
            case 'Y':
                joypad.pressButton(JoypadButton::A);
                pressed_keys_ |= 0x10;
                break;
            case 'x':
            case 'X':
                joypad.pressButton(JoypadButton::B);
                pressed_keys_ |= 0x20;
                break;

            // Menu buttons
            case '\r': // Enter for Start
                joypad.pressButton(JoypadButton::Start);
                pressed_keys_ |= 0x40;
                break;
            case '#': // Enter for Start
                joypad.pressButton(JoypadButton::Start);
                pressed_keys_ |= 0x40;
                break;
            case ' ': // Space for Select
                joypad.pressButton(JoypadButton::Select);
                pressed_keys_ |= 0x80;
                break;

            // Quit on ESC or 'q'
            case '\x1b': // ESC
            case 'q':
            case 'Q':
                std::cout << "\nExiting emulator..." << std::endl;
                exit(0);

            default:
                break;
            }
        }
    }

    void InputDriver::handleNetworkPacket(const uint8_t *data, size_t len, GBJoypad &joypad)
    {
        if (len < 3)
        {
            std::cerr << "[InputDriver] Packet too short: " << len << " bytes" << std::endl;
            return;
        }

        // Parse text-based protocol: "KEY <KeyName> <timestamp>" or "KEY_UP <KeyName> <timestamp>"
        std::string message(reinterpret_cast<const char *>(data), len);
        std::cerr << "[InputDriver] Parsing message: \"" << message << "\"" << std::endl;

        // Find first space
        size_t firstSpace = message.find(' ');
        if (firstSpace == std::string::npos)
        {
            std::cerr << "[InputDriver] No space found in message" << std::endl;
            return;
        }

        std::string command = message.substr(0, firstSpace);

        // Find second space
        size_t secondSpace = message.find(' ', firstSpace + 1);
        if (secondSpace == std::string::npos)
        {
            std::cerr << "[InputDriver] No second space found" << std::endl;
            return;
        }

        std::string keyName = message.substr(firstSpace + 1, secondSpace - firstSpace - 1);
        std::cerr << "[InputDriver] Command: \"" << command << "\", Key: \"" << keyName << "\"" << std::endl;

        // Map key names to Game Boy buttons
        struct KeyMapping
        {
            const char *name;
            JoypadButton button;
            uint8_t mask;
        };

        static const KeyMapping mappings[] = {
            {"ArrowUp", JoypadButton::Up, 0x01},
            {"w", JoypadButton::Up, 0x01},
            {"W", JoypadButton::Up, 0x01},
            {"ArrowDown", JoypadButton::Down, 0x02},
            {"s", JoypadButton::Down, 0x02},
            {"S", JoypadButton::Down, 0x02},
            {"ArrowLeft", JoypadButton::Left, 0x04},
            {"a", JoypadButton::Left, 0x04},
            {"A", JoypadButton::Left, 0x04},
            {"ArrowRight", JoypadButton::Right, 0x08},
            {"d", JoypadButton::Right, 0x08},
            {"D", JoypadButton::Right, 0x08},
            {"x", JoypadButton::A, 0x10},
            {"X", JoypadButton::A, 0x10},
            {"z", JoypadButton::B, 0x20},
            {"Z", JoypadButton::B, 0x20},
            {"Enter", JoypadButton::Start, 0x40},
            {"#", JoypadButton::Start, 0x40},
            {"Space", JoypadButton::Select, 0x80},
            {"Backspace", JoypadButton::Select, 0x80},
        };

        // Find matching button
        bool matched = false;
        for (const auto &mapping : mappings)
        {
            if (keyName == mapping.name)
            {
                matched = true;
                if (command == "KEY")
                {
                    std::cerr << "[InputDriver] Pressing button: " << mapping.name << std::endl;
                    joypad.pressButton(mapping.button);
                    pressed_keys_ |= mapping.mask;
                }
                else if (command == "KEY_UP")
                {
                    std::cerr << "[InputDriver] Releasing button: " << mapping.name << std::endl;
                    joypad.releaseButton(mapping.button);
                    pressed_keys_ &= ~mapping.mask;
                }
                break;
            }
        }

        if (!matched)
        {
            std::cerr << "[InputDriver] No mapping found for key: \"" << keyName << "\"" << std::endl;
        }
    }

    void InputDriver::releaseAllKeys(GBJoypad &joypad)
    {
        if (pressed_keys_ & 0x01)
            joypad.releaseButton(JoypadButton::Up);
        if (pressed_keys_ & 0x02)
            joypad.releaseButton(JoypadButton::Down);
        if (pressed_keys_ & 0x04)
            joypad.releaseButton(JoypadButton::Left);
        if (pressed_keys_ & 0x08)
            joypad.releaseButton(JoypadButton::Right);
        if (pressed_keys_ & 0x10)
            joypad.releaseButton(JoypadButton::A);
        if (pressed_keys_ & 0x20)
            joypad.releaseButton(JoypadButton::B);
        if (pressed_keys_ & 0x40)
            joypad.releaseButton(JoypadButton::Start);
        if (pressed_keys_ & 0x80)
            joypad.releaseButton(JoypadButton::Select);

        pressed_keys_ = 0;
    }

} // namespace GBZ80
