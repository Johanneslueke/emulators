#include "GBJoypad.hpp"
#include <iostream>
#include <iomanip>

namespace GBZ80
{

    GBJoypad::GBJoypad()
        : button_state_(0xFF), // All buttons unpressed (active low)
          p1_(0xFF),
          select_buttons_(false),
          select_directions_(false),
          interrupt_pending_(false)
    {
    }

    void GBJoypad::reset()
    {
        button_state_ = 0xFF;
        p1_ = 0xFF;
        select_buttons_ = false;
        select_directions_ = false;
        interrupt_pending_ = false;
    }

    uint8_t GBJoypad::readP1() const
    {
        // Joypad read logging disabled to reduce output
        return p1_;
    }

    void GBJoypad::writeP1(uint8_t value)
    {
        // Only bits 4-5 are writable (selection bits)
        // Bit 5: Select button keys (0 = select)
        // Bit 4: Select direction keys (0 = select)
        select_buttons_ = (value & 0x20) == 0;
        select_directions_ = (value & 0x10) == 0;

        updateP1();
    }

    void GBJoypad::pressButton(JoypadButton button)
    {
        uint8_t old_state = button_state_;
        button_state_ &= ~static_cast<uint8_t>(button); // Clear bit (active low)

        // Log button press
        std::cout << "[JOYPAD] Button pressed: ";
        switch (button)
        {
        case JoypadButton::Start:
            std::cout << "START";
            break;
        case JoypadButton::Select:
            std::cout << "SELECT";
            break;
        case JoypadButton::A:
            std::cout << "A";
            break;
        case JoypadButton::B:
            std::cout << "B";
            break;
        case JoypadButton::Up:
            std::cout << "UP";
            break;
        case JoypadButton::Down:
            std::cout << "DOWN";
            break;
        case JoypadButton::Left:
            std::cout << "LEFT";
            break;
        case JoypadButton::Right:
            std::cout << "RIGHT";
            break;
        }
        std::cout << " | State: 0x" << std::hex << std::setw(2) << std::setfill('0')
                  << (int)button_state_ << std::dec << std::endl;

        // Request interrupt if any button transitioned from unpressed to pressed
        if ((old_state & static_cast<uint8_t>(button)) != 0 &&
            (button_state_ & static_cast<uint8_t>(button)) == 0)
        {
            interrupt_pending_ = true;
            std::cout << "[JOYPAD] Interrupt requested" << std::endl;
        }

        updateP1();
    }

    void GBJoypad::releaseButton(JoypadButton button)
    {
        button_state_ |= static_cast<uint8_t>(button); // Set bit (active low)

        // Log button release
        std::cout << "[JOYPAD] Button released: ";
        switch (button)
        {
        case JoypadButton::Start:
            std::cout << "START";
            break;
        case JoypadButton::Select:
            std::cout << "SELECT";
            break;
        case JoypadButton::A:
            std::cout << "A";
            break;
        case JoypadButton::B:
            std::cout << "B";
            break;
        case JoypadButton::Up:
            std::cout << "UP";
            break;
        case JoypadButton::Down:
            std::cout << "DOWN";
            break;
        case JoypadButton::Left:
            std::cout << "LEFT";
            break;
        case JoypadButton::Right:
            std::cout << "RIGHT";
            break;
        }
        std::cout << " | State: 0x" << std::hex << std::setw(2) << std::setfill('0')
                  << (int)button_state_ << std::dec << std::endl;

        updateP1();
    }

    bool GBJoypad::isButtonPressed(JoypadButton button) const
    {
        return (button_state_ & static_cast<uint8_t>(button)) == 0; // Active low
    }

    void GBJoypad::updateP1()
    {
        // Start with all bits set (nothing pressed)
        uint8_t p1_lower = 0x0F;

        // If button keys are selected (bit 5 = 0)
        if (select_buttons_)
        {
            // Map button states to lower 4 bits
            // Bit 0: A button
            // Bit 1: B button
            // Bit 2: Select button
            // Bit 3: Start button
            if (isButtonPressed(JoypadButton::A))
            {
                p1_lower &= ~0x01;
            }
            if (isButtonPressed(JoypadButton::B))
            {
                p1_lower &= ~0x02;
            }
            if (isButtonPressed(JoypadButton::Select))
            {
                p1_lower &= ~0x04;
            }
            if (isButtonPressed(JoypadButton::Start))
            {
                p1_lower &= ~0x08;
            }
        }

        // If direction keys are selected (bit 4 = 0)
        if (select_directions_)
        {
            // Map direction states to lower 4 bits
            // Bit 0: Right
            // Bit 1: Left
            // Bit 2: Up
            // Bit 3: Down
            if (isButtonPressed(JoypadButton::Right))
            {
                p1_lower &= ~0x01;
            }
            if (isButtonPressed(JoypadButton::Left))
            {
                p1_lower &= ~0x02;
            }
            if (isButtonPressed(JoypadButton::Up))
            {
                p1_lower &= ~0x04;
            }
            if (isButtonPressed(JoypadButton::Down))
            {
                p1_lower &= ~0x08;
            }
        }

        // Construct P1 register:
        // Bit 7-6: Always 1 (unused)
        // Bit 5: Select button keys (0 = select)
        // Bit 4: Select direction keys (0 = select)
        // Bit 3-0: Input lines (0 = pressed, 1 = not pressed)
        p1_ = 0xC0; // Bits 7-6 always set
        p1_ |= (select_buttons_ ? 0 : 0x20);
        p1_ |= (select_directions_ ? 0 : 0x10);
        p1_ |= p1_lower;
    }

} // namespace GBZ80
