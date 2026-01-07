#ifndef GB_RTC_HPP
#define GB_RTC_HPP

#include <cstdint>
#include <ctime>

namespace GBZ80
{
    // Real-Time Clock for MBC3
    class RTC
    {
    public:
        RTC();

        // Update RTC by cycles (Game Boy runs at ~4.194304 MHz)
        void updateByCycles(uint32_t cycles);

        // Step the RTC by 1 second (called when latching to update latched values)
        void step();

        // Latch current RTC values (freezes the readable values)
        void latch();

        // Get current register values (latched)
        uint8_t getSeconds() const { return latched_seconds_; }
        uint8_t getMinutes() const { return latched_minutes_; }
        uint8_t getHours() const { return latched_hours_; }
        uint8_t getDayLow() const { return latched_day_low_; }
        uint8_t getDayHigh() const { return latched_day_high_; }

        // Set register values (writes to actual RTC)
        void setSeconds(uint8_t value)
        {
            seconds_ = value & 0x3F;
            latched_seconds_ = seconds_;
        }
        void setMinutes(uint8_t value)
        {
            minutes_ = value & 0x3F;
            latched_minutes_ = minutes_;
        }
        void setHours(uint8_t value)
        {
            hours_ = value & 0x1F;
            latched_hours_ = hours_;
        }
        void setDayLow(uint8_t value)
        {
            day_low_ = value;
            latched_day_low_ = day_low_;
        }
        void setDayHigh(uint8_t value)
        {
            day_high_ = value;
            latched_day_high_ = day_high_;
            // Bit 7: day counter overflow flag
            // Bit 6: halt flag
            // Bit 0: day counter high bit
        }

        // Check halt flag (bit 6 of day high)
        bool isHalted() const { return (day_high_ & 0x40) != 0; }
        void setHalt(bool halted)
        {
            if (halted)
                day_high_ |= 0x40;
            else
                day_high_ &= ~0x40;
            latched_day_high_ = day_high_;
        }

        // Check overflow flag (bit 7 of day high)
        bool hasOverflowed() const { return (day_high_ & 0x80) != 0; }
        void clearOverflow()
        {
            day_high_ &= ~0x80;
            latched_day_high_ = day_high_;
        }

        // Get day counter (bits 0 of day_high + day_low = 9-bit counter, 0-511 days)
        uint16_t getDayCounter() const
        {
            return (((day_high_ & 0x01) << 8) | day_low_);
        }

        // Increment day counter when overflow
        void incrementDay()
        {
            uint16_t days = getDayCounter();
            days++;
            if (days > 511)
            {
                days = 0;
                day_high_ |= 0x80; // Set overflow flag
            }
            day_low_ = days & 0xFF;
            day_high_ = (day_high_ & 0xFE) | ((days >> 8) & 0x01);
        }

    private:
        // Actual RTC values
        uint8_t seconds_;  // 0-59 (6 bits)
        uint8_t minutes_;  // 0-59 (6 bits)
        uint8_t hours_;    // 0-23 (5 bits)
        uint8_t day_low_;  // Low 8 bits of day counter
        uint8_t day_high_; // Bit 7: overflow, Bit 6: halt, Bit 0: high bit of day counter

        // Latched values (what the game reads)
        uint8_t latched_seconds_;
        uint8_t latched_minutes_;
        uint8_t latched_hours_;
        uint8_t latched_day_low_;
        uint8_t latched_day_high_;

        uint64_t cycle_counter_; // Internal cycle counter for sub-second precision (needs to be 64-bit)

        // Game Boy CPU frequency: ~4.194304 MHz
        static constexpr uint64_t CYCLES_PER_SECOND = 4194304;
    };

} // namespace GBZ80

#endif // GB_RTC_HPP
