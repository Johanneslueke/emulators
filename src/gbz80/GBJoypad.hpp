#pragma once

#include <cstdint>

// Game Boy Joypad Input System
// Implements P1 register (0xFF00) with button matrix

namespace GBZ80
{

    // Joypad button bits
    enum class JoypadButton : uint8_t
    {
        Right = 0x01,
        Left = 0x02,
        Up = 0x04,
        Down = 0x08,
        A = 0x10,
        B = 0x20,
        Select = 0x40,
        Start = 0x80
    };

    class GBJoypad
    {
    public:
        GBJoypad();
        ~GBJoypad() = default;

        // Reset joypad to initial state
        void reset();

        // Register access
        uint8_t readP1() const;      // 0xFF00 - Joypad register
        void writeP1(uint8_t value); // Write to P1 (select button/direction mode)

        // Button state management
        void pressButton(JoypadButton button);
        void releaseButton(JoypadButton button);
        bool isButtonPressed(JoypadButton button) const;

        // Check if joypad interrupt is pending
        bool isInterruptPending() const { return interrupt_pending_; }
        void clearInterruptPending() { interrupt_pending_ = false; }

    private:
        // Button states (1 = not pressed, 0 = pressed - active low)
        uint8_t button_state_; // All button states combined

        // P1 register state
        uint8_t p1_;             // Current P1 register value
        bool select_buttons_;    // Bit 5: Select button keys (A, B, Select, Start)
        bool select_directions_; // Bit 4: Select direction keys (Right, Left, Up, Down)

        // Interrupt state
        bool interrupt_pending_;

        // Update P1 register based on current selection
        void updateP1();
    };

} // namespace GBZ80
