#include "GBTimer.hpp"

namespace GBZ80
{

    // CPU frequency: 4194304 Hz (4.194304 MHz)
    // Machine cycle = 4 T-states, so machine cycle frequency = 1048576 Hz

    // Timer frequency thresholds (in machine cycles):
    // - 4096 Hz:   1048576 / 4096   = 256 cycles
    // - 262144 Hz: 1048576 / 262144 = 4 cycles
    // - 65536 Hz:  1048576 / 65536  = 16 cycles
    // - 16384 Hz:  1048576 / 16384  = 64 cycles

    GBTimer::GBTimer()
        : div_counter_(0),
          tima_counter_(0),
          div_(0),
          tima_(0),
          tma_(0),
          tac_(0),
          timer_enabled_(false),
          frequency_(TimerFrequency::Hz_4096),
          interrupt_pending_(false)
    {
    }

    void GBTimer::reset()
    {
        div_counter_ = 0;
        tima_counter_ = 0;
        div_ = 0;
        tima_ = 0;
        tma_ = 0;
        tac_ = 0;
        timer_enabled_ = false;
        frequency_ = TimerFrequency::Hz_4096;
        interrupt_pending_ = false;
    }

    void GBTimer::step(uint32_t cycles)
    {
        // Update DIV register (always increments)
        // DIV increments at 16384 Hz (every 64 machine cycles)
        div_counter_ += cycles;
        while (div_counter_ >= 64)
        {
            div_counter_ -= 64;
            div_++;
        }

        // Update TIMA if timer is enabled
        if (timer_enabled_)
        {
            tima_counter_ += cycles;
            uint16_t threshold = getTimerThreshold();

            while (tima_counter_ >= threshold)
            {
                tima_counter_ -= threshold;
                tima_++;

                // Check for overflow
                if (tima_ == 0)
                {
                    // Overflow occurred, reload from TMA and request interrupt
                    tima_ = tma_;
                    interrupt_pending_ = true;
                }
            }
        }
    }

    uint16_t GBTimer::getTimerThreshold() const
    {
        switch (frequency_)
        {
        case TimerFrequency::Hz_4096:
            return 256; // 4096 Hz
        case TimerFrequency::Hz_262144:
            return 4; // 262144 Hz
        case TimerFrequency::Hz_65536:
            return 16; // 65536 Hz
        case TimerFrequency::Hz_16384:
            return 64; // 16384 Hz
        default:
            return 256;
        }
    }

    void GBTimer::updateTimerState()
    {
        timer_enabled_ = (tac_ & 0x04) != 0;
        frequency_ = static_cast<TimerFrequency>(tac_ & 0x03);
    }

    // Register access
    uint8_t GBTimer::readDIV() const
    {
        return div_;
    }

    void GBTimer::writeDIV(uint8_t value)
    {
        (void)value; // Writing any value resets DIV
        div_ = 0;
        div_counter_ = 0;
    }

    uint8_t GBTimer::readTIMA() const
    {
        return tima_;
    }

    void GBTimer::writeTIMA(uint8_t value)
    {
        tima_ = value;
    }

    uint8_t GBTimer::readTMA() const
    {
        return tma_;
    }

    void GBTimer::writeTMA(uint8_t value)
    {
        tma_ = value;
    }

    uint8_t GBTimer::readTAC() const
    {
        return tac_ | 0xF8; // Upper 5 bits always read as 1
    }

    void GBTimer::writeTAC(uint8_t value)
    {
        tac_ = value & 0x07; // Only lower 3 bits are writable
        updateTimerState();

        // If timer was just disabled, reset TIMA counter
        if (!timer_enabled_)
        {
            tima_counter_ = 0;
        }
    }

} // namespace GBZ80
