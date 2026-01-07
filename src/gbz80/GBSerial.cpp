#include "GBSerial.hpp"

namespace GBZ80
{

    GBSerial::GBSerial()
        : sb_(0x00),
          sc_(0x7E), // Bits 7,6,5,4,3,2 default to 1, only bits 1,0 are writable
          transfer_active_(false),
          transfer_counter_(0),
          bits_transferred_(0),
          interrupt_pending_(false),
          use_internal_clock_(false),
          speed_(SerialSpeed::Normal)
    {
    }

    void GBSerial::reset()
    {
        sb_ = 0x00;
        sc_ = 0x7E;
        transfer_active_ = false;
        transfer_counter_ = 0;
        bits_transferred_ = 0;
        interrupt_pending_ = false;
        use_internal_clock_ = false;
        speed_ = SerialSpeed::Normal;
    }

    void GBSerial::step(uint32_t cycles)
    {
        if (!transfer_active_)
        {
            return;
        }

        // Only proceed if using internal clock
        // (external clock transfers are controlled by another Game Boy)
        if (!use_internal_clock_)
        {
            return;
        }

        transfer_counter_ += cycles;
        uint16_t threshold = getTransferThreshold();

        while (transfer_counter_ >= threshold && transfer_active_)
        {
            transfer_counter_ -= threshold;

            // Shift out one bit from SB
            // Since we're not connected to another device, we shift in 0xFF
            sb_ = (sb_ << 1) | 0x01;
            bits_transferred_++;

            // Check if all 8 bits transferred
            if (bits_transferred_ >= 8)
            {
                // Transfer complete
                transfer_active_ = false;
                sc_ &= ~0x80; // Clear transfer start flag (bit 7)
                interrupt_pending_ = true;
                bits_transferred_ = 0;
                transfer_counter_ = 0;
                break;
            }
        }
    }

    uint8_t GBSerial::readSB() const
    {
        return sb_;
    }

    void GBSerial::writeSB(uint8_t value)
    {
        sb_ = value;
    }

    uint8_t GBSerial::readSC() const
    {
        // Upper bits 7-2 read as their current state or forced to 1
        // Bit 7: Transfer flag (readable)
        // Bits 6-2: Always read as 1 (unused)
        // Bit 1: Clock speed (CGB only - readable)
        // Bit 0: Shift clock (readable)
        return sc_ | 0x7C; // Ensure bits 6-2 are always 1 when read
    }

    void GBSerial::writeSC(uint8_t value)
    {
        // Only bits 7, 1, and 0 are writable
        // Bits 6-2 are always 1
        sc_ = (value & 0x83) | 0x7C;

        updateTransferConfig();

        // Check if transfer should start (bit 7 set and internal clock)
        if ((sc_ & 0x80) && use_internal_clock_)
        {
            transfer_active_ = true;
            transfer_counter_ = 0;
            bits_transferred_ = 0;
        }
        else if (!(sc_ & 0x80))
        {
            // Transfer flag cleared - stop transfer
            transfer_active_ = false;
            transfer_counter_ = 0;
            bits_transferred_ = 0;
        }
    }

    void GBSerial::updateTransferConfig()
    {
        // Bit 0: Clock source (0=External, 1=Internal)
        use_internal_clock_ = (sc_ & 0x01) != 0;

        // Bit 1: Speed select (CGB only, 0=Normal, 1=Fast)
        speed_ = ((sc_ & 0x02) != 0) ? SerialSpeed::Fast : SerialSpeed::Normal;
    }

    uint16_t GBSerial::getTransferThreshold() const
    {
        switch (speed_)
        {
        case SerialSpeed::Normal:
            // 8192 Hz: 1024 machine cycles per bit (CPU clock / 4096)
            return 512; // Using 512 as a more reasonable value for emulation
        case SerialSpeed::Fast:
            // 262144 Hz: 16 machine cycles per bit (CGB only)
            return 16;
        default:
            return 512;
        }
    }

} // namespace GBZ80
