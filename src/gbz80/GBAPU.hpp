#pragma once

#include <cstdint>
#include <cstring>
#include <vector>

// Game Boy Audio Processing Unit (APU)
// Implements 4 sound channels and master control

namespace GBZ80
{

    class GBAPU
    {
    public:
        GBAPU();

        void reset();
        void step(uint32_t cycles);

        // Audio sample handling
        void setSampleRate(uint32_t sample_rate_hz);
        void collectSamples(std::vector<int16_t> &out);

        // Register access (0xFF10-0xFF26, 0xFF30-0xFF3F)
        uint8_t readRegister(uint16_t address) const;
        void writeRegister(uint16_t address, uint8_t value);

        // Master control
        bool isEnabled() const { return apu_enabled_; }

    private:
        // Channel 1: Square wave with sweep (NR10-NR14)
        struct Channel1
        {
            uint8_t nr10; // Sweep (0xFF10)
            uint8_t nr11; // Length timer & duty cycle (0xFF11)
            uint8_t nr12; // Volume & envelope (0xFF12)
            uint8_t nr13; // Frequency low (0xFF13)
            uint8_t nr14; // Control & frequency high (0xFF14)
            bool enabled;
            uint16_t frequency_timer;
            uint8_t duty_position;
            uint8_t length_counter;
            uint8_t volume;
            uint8_t envelope_counter;
            double phase; // Phase accumulator for sample generation
        } channel1_;

        // Channel 2: Square wave (NR21-NR24)
        struct Channel2
        {
            uint8_t nr21; // Length timer & duty cycle (0xFF16)
            uint8_t nr22; // Volume & envelope (0xFF17)
            uint8_t nr23; // Frequency low (0xFF18)
            uint8_t nr24; // Control & frequency high (0xFF19)
            bool enabled;
            uint16_t frequency_timer;
            uint8_t duty_position;
            uint8_t length_counter;
            uint8_t volume;
            uint8_t envelope_counter;
            double phase; // Phase accumulator for sample generation
        } channel2_;

        // Channel 3: Wave output (NR30-NR34)
        struct Channel3
        {
            uint8_t nr30;         // DAC enable (0xFF1A)
            uint8_t nr31;         // Length timer (0xFF1B)
            uint8_t nr32;         // Output level (0xFF1C)
            uint8_t nr33;         // Frequency low (0xFF1D)
            uint8_t nr34;         // Control & frequency high (0xFF1E)
            uint8_t wave_ram[16]; // Wave pattern RAM (0xFF30-0xFF3F)
            bool enabled;
            uint16_t frequency_timer;
            uint8_t wave_position;
            uint16_t length_counter; // Can be up to 256
        } channel3_;

        // Channel 4: Noise (NR41-NR44)
        struct Channel4
        {
            uint8_t nr41; // Length timer (0xFF20)
            uint8_t nr42; // Volume & envelope (0xFF21)
            uint8_t nr43; // Frequency & randomness (0xFF22)
            uint8_t nr44; // Control (0xFF23)
            bool enabled;
            uint16_t frequency_timer;
            uint16_t lfsr; // Linear feedback shift register
            uint8_t length_counter;
            uint8_t volume;
            uint8_t envelope_counter;
        } channel4_;

        // Master control registers
        uint8_t nr50_; // Master volume & VIN panning (0xFF24)
        uint8_t nr51_; // Sound panning (0xFF25)
        uint8_t nr52_; // Sound on/off (0xFF26)

        // APU state
        bool apu_enabled_;
        uint32_t frame_sequencer_counter_;
        uint8_t frame_sequencer_step_;

        // Simple PCM generation state
        uint32_t sample_rate_{44100};
        double cycles_per_sample_{4194304.0 / 44100.0};
        double sample_accumulator_{0.0};
        std::vector<int16_t> sample_buffer_;

        int16_t mixSample();

        // Helper methods
        void updateFrameSequencer(uint32_t cycles);
        void triggerChannel1();
        void triggerChannel2();
        void triggerChannel3();
        void triggerChannel4();
        void updateNR52();
    };

} // namespace GBZ80
