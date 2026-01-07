#include "RTC.hpp"

namespace GBZ80
{
    RTC::RTC()
        : seconds_(0),
          minutes_(0),
          hours_(0),
          day_low_(0),
          day_high_(0),
          latched_seconds_(0),
          latched_minutes_(0),
          latched_hours_(0),
          latched_day_low_(0),
          latched_day_high_(0),
          cycle_counter_(0)
    {
    }

    void RTC::updateByCycles(uint32_t cycles)
    {
        // If RTC is halted, don't increment
        if (isHalted())
            return;

        cycle_counter_ += cycles;

        // Check if a second has passed
        while (cycle_counter_ >= CYCLES_PER_SECOND)
        {
            cycle_counter_ -= CYCLES_PER_SECOND;

            // Increment seconds
            seconds_++;

            if (seconds_ >= 60)
            {
                seconds_ = 0;
                minutes_++;

                if (minutes_ >= 60)
                {
                    minutes_ = 0;
                    hours_++;

                    if (hours_ >= 24)
                    {
                        hours_ = 0;
                        incrementDay();
                    }
                }
            }
        }
    }

    void RTC::latch()
    {
        // Latch current values so they can be read consistently
        latched_seconds_ = seconds_;
        latched_minutes_ = minutes_;
        latched_hours_ = hours_;
        latched_day_low_ = day_low_;
        latched_day_high_ = day_high_;
    }

    void RTC::step()
    {
        // This is called when latching - update latched values
        latch();
    }

} // namespace GBZ80
