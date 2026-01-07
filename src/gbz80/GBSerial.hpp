#pragma once

#include <cstdint>

// Game Boy Serial Port
// Implements SB (Serial Data) and SC (Serial Control) registers

namespace GBZ80
{

    // Serial transfer speed (in Hz)
    enum class SerialSpeed : uint8_t
    {
        Normal = 0, // 8192 Hz (1024 machine cycles per bit)
        Fast = 1    // 262144 Hz (32 machine cycles per bit) - CGB only
    };

    class GBSerial
    {
    public:
        GBSerial();

        void reset();
        void step(uint32_t cycles);

        // Register access
        uint8_t readSB() const;
        void writeSB(uint8_t value);

        uint8_t readSC() const;
        void writeSC(uint8_t value);

        // Interrupt handling
        bool isInterruptPending() const { return interrupt_pending_; }
        void clearInterruptPending() { interrupt_pending_ = false; }

    private:
        // SB register: Serial transfer data (0xFF01)
        uint8_t sb_;

        // SC register: Serial transfer control (0xFF02)
        // Bit 7: Transfer start flag (0=No transfer, 1=Start transfer)
        // Bit 1: Clock speed (CGB only - 0=Normal, 1=Fast)
        // Bit 0: Shift clock (0=External, 1=Internal)
        uint8_t sc_;

        // Transfer state
        bool transfer_active_;
        uint16_t transfer_counter_;
        uint8_t bits_transferred_;

        // Interrupt flag
        bool interrupt_pending_;

        // Transfer configuration
        bool use_internal_clock_;
        SerialSpeed speed_;

        // Helper methods
        void updateTransferConfig();
        uint16_t getTransferThreshold() const;
    };

} // namespace GBZ80
