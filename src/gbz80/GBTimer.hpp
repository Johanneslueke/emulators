#pragma once

#include <cstdint>

// Game Boy Timer System
// Implements DIV, TIMA, TMA, and TAC registers

namespace GBZ80
{

    // Timer frequencies (in Hz)
    enum class TimerFrequency : uint8_t
    {
        Hz_4096 = 0,   // 4096 Hz   (CPU clock / 1024)
        Hz_262144 = 1, // 262144 Hz (CPU clock / 16)
        Hz_65536 = 2,  // 65536 Hz  (CPU clock / 64)
        Hz_16384 = 3   // 16384 Hz  (CPU clock / 256)
    };

    class GBTimer
    {
    public:
        GBTimer();
        ~GBTimer() = default;

        // Step timer by given number of CPU cycles (machine cycles, not T-states)
        void step(uint32_t cycles);

        // Reset timer to initial state
        void reset();

        // Register access
        uint8_t readDIV() const;      // 0xFF04 - Divider Register
        void writeDIV(uint8_t value); // Writing any value resets DIV to 0

        uint8_t readTIMA() const; // 0xFF05 - Timer Counter
        void writeTIMA(uint8_t value);

        uint8_t readTMA() const; // 0xFF06 - Timer Modulo
        void writeTMA(uint8_t value);

        uint8_t readTAC() const; // 0xFF07 - Timer Control
        void writeTAC(uint8_t value);

        // Check if timer interrupt is pending
        bool isInterruptPending() const { return interrupt_pending_; }
        void clearInterruptPending() { interrupt_pending_ = false; }

    private:
        // Internal counters (16-bit for higher precision)
        uint16_t div_counter_;  // Internal divider counter
        uint16_t tima_counter_; // Internal TIMA counter

        // Registers
        uint8_t div_;  // DIV register (upper 8 bits of div_counter_)
        uint8_t tima_; // TIMA register
        uint8_t tma_;  // TMA register
        uint8_t tac_;  // TAC register (bits 2-0: frequency select, bit 2: enable)

        // State
        bool timer_enabled_;
        TimerFrequency frequency_;
        bool interrupt_pending_;

        // Cycle thresholds for different frequencies
        uint16_t getTimerThreshold() const;

        // Update timer enable state from TAC
        void updateTimerState();
    };

} // namespace GBZ80
