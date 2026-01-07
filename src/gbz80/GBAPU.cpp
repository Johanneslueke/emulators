#include "GBAPU.hpp"
#include <cmath>
#include <iostream>
#include <chrono>

namespace GBZ80
{

    GBAPU::GBAPU()
        : channel1_{},
          channel2_{},
          channel3_{},
          channel4_{},
          nr50_(0x77),
          nr51_(0xF3),
          nr52_(0xF1),
          apu_enabled_(true),
          frame_sequencer_counter_(0),
          frame_sequencer_step_(0),
          sample_rate_(44100),
          cycles_per_sample_(4194304.0 / 44100.0),
          sample_accumulator_(0.0)
    {
        reset();
    }

    void GBAPU::reset()
    {
        // Reset Channel 1
        channel1_ = {};
        channel1_.nr10 = 0x80;
        channel1_.nr11 = 0xBF;
        channel1_.nr12 = 0xF3;
        channel1_.nr14 = 0xBF;
        channel1_.phase = 0.0;

        // Reset Channel 2
        channel2_ = {};
        channel2_.nr21 = 0x3F;
        channel2_.nr22 = 0x00;
        channel2_.nr24 = 0xBF;
        channel2_.phase = 0.0;

        // Reset Channel 3
        channel3_ = {};
        channel3_.nr30 = 0x7F;
        channel3_.nr31 = 0xFF;
        channel3_.nr32 = 0x9F;
        channel3_.nr34 = 0xBF;
        std::memset(channel3_.wave_ram, 0x00, 16);

        // Reset Channel 4
        channel4_ = {};
        channel4_.nr41 = 0xFF;
        channel4_.nr42 = 0x00;
        channel4_.nr43 = 0x00;
        channel4_.nr44 = 0xBF;
        channel4_.lfsr = 0x7FFF;

        // Reset master control
        nr50_ = 0x77;
        nr51_ = 0xF3;
        nr52_ = 0xF1;

        apu_enabled_ = true;
        frame_sequencer_counter_ = 0;
        frame_sequencer_step_ = 0;

        sample_buffer_.clear();
        sample_accumulator_ = 0.0;
    }

    void GBAPU::step(uint32_t cycles)
    {
        if (!apu_enabled_)
        {
            return;
        }

        // Update frame sequencer (runs at 512 Hz)
        updateFrameSequencer(cycles);

        // Generate PCM samples at target rate (very simplified mix)
        sample_accumulator_ += static_cast<double>(cycles);
        while (sample_accumulator_ >= cycles_per_sample_)
        {
            sample_accumulator_ -= cycles_per_sample_;
            sample_buffer_.push_back(mixSample());
        }
    }

    void GBAPU::setSampleRate(uint32_t sample_rate_hz)
    {
        if (sample_rate_hz == 0)
            return;
        sample_rate_ = sample_rate_hz;
        cycles_per_sample_ = 4194304.0 / static_cast<double>(sample_rate_);
        std::cerr << "[GBAPU] Sample rate set to " << sample_rate_hz << " Hz, cycles_per_sample="
                  << cycles_per_sample_ << std::endl;
        sample_buffer_.clear();
        sample_accumulator_ = 0.0;
    }

    void GBAPU::collectSamples(std::vector<int16_t> &out)
    {
        if (sample_buffer_.empty())
            return;

        // Simply collect all available samples - let audio driver handle rate limiting
        static uint64_t total_collected = 0;
        static auto last_log = std::chrono::high_resolution_clock::now();

        total_collected += sample_buffer_.size();
        auto now = std::chrono::high_resolution_clock::now();
        auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_log).count();

        if (elapsed_ms >= 1000)
        {
            double rate = (total_collected * 1000.0) / elapsed_ms;
            std::cerr << "[GBAPU] Generated " << total_collected << " samples in " << elapsed_ms
                      << " ms = " << rate << " Hz (target: " << sample_rate_ << " Hz)" << std::endl;
            total_collected = 0;
            last_log = now;
        }

        out.insert(out.end(), sample_buffer_.begin(), sample_buffer_.end());
        sample_buffer_.clear();
    }

    int16_t GBAPU::mixSample()
    {
        if (!apu_enabled_ || (nr52_ & 0x80) == 0)
            return 0;

        // Channel 1 square
        auto ch1_freq_raw = static_cast<uint16_t>(((channel1_.nr14 & 0x07) << 8) | channel1_.nr13);
        double ch1_freq = (ch1_freq_raw >= 2048) ? 0.0 : 131072.0 / (2048.0 - ch1_freq_raw);
        uint8_t ch1_vol = (channel1_.nr12 >> 4) & 0x0F;
        uint8_t ch1_duty = (channel1_.nr11 >> 6) & 0x03; // 12.5,25,50,75

        // Channel 2 square
        auto ch2_freq_raw = static_cast<uint16_t>(((channel2_.nr24 & 0x07) << 8) | channel2_.nr23);
        double ch2_freq = (ch2_freq_raw >= 2048) ? 0.0 : 131072.0 / (2048.0 - ch2_freq_raw);
        uint8_t ch2_vol = (channel2_.nr22 >> 4) & 0x0F;
        uint8_t ch2_duty = (channel2_.nr21 >> 6) & 0x03;

        static uint64_t sample_count = 0;
        sample_count++;
        if (sample_count % 44100 == 0)
        {
            std::cerr << "[GBAPU] Sample " << sample_count << ": ch1_vol=" << (int)ch1_vol
                      << " ch1_freq_raw=" << ch1_freq_raw << " ch2_vol=" << (int)ch2_vol
                      << " ch2_freq_raw=" << ch2_freq_raw << " nr52=0x" << std::hex << (int)nr52_
                      << std::dec << std::endl;
        }

        auto duty_to_ratio = [](uint8_t duty)
        {
            switch (duty & 0x03)
            {
            case 0:
                return 0.125; // 12.5%
            case 1:
                return 0.25; // 25%
            case 2:
                return 0.5; // 50%
            case 3:
                return 0.75; // 75%
            }
            return 0.5;
        };

        double s1 = 0.0;
        if (ch1_vol && ch1_freq > 0.0)
        {
            channel1_.phase += ch1_freq / static_cast<double>(sample_rate_);
            if (channel1_.phase >= 1.0)
                channel1_.phase -= 1.0;
            double duty_ratio = duty_to_ratio(ch1_duty);
            s1 = (channel1_.phase < duty_ratio ? 1.0 : -1.0) * (ch1_vol / 15.0);
        }

        double s2 = 0.0;
        if (ch2_vol && ch2_freq > 0.0)
        {
            channel2_.phase += ch2_freq / static_cast<double>(sample_rate_);
            if (channel2_.phase >= 1.0)
                channel2_.phase -= 1.0;
            double duty_ratio = duty_to_ratio(ch2_duty);
            s2 = (channel2_.phase < duty_ratio ? 1.0 : -1.0) * (ch2_vol / 15.0);
        }

        double mix = (s1 + s2) * 0.5;                                 // simple average
        int16_t pcm = static_cast<int16_t>(std::round(mix * 3000.0)); // modest amplitude

        static uint64_t output_count = 0;
        output_count++;
        if (output_count % 4410 == 0) // Log every 0.1 seconds at 44.1kHz
        {
            std::cerr << "[GBAPU] Sample " << output_count << ": pcm=" << pcm
                      << " mix=" << mix << " ch1_vol=" << (int)ch1_vol
                      << " ch1_freq=" << ch1_freq << " ch2_vol=" << (int)ch2_vol
                      << " ch2_freq=" << ch2_freq << std::endl;
        }

        return pcm;
    }

    void GBAPU::updateFrameSequencer(uint32_t cycles)
    {
        frame_sequencer_counter_ += cycles;

        // Frame sequencer runs at 512 Hz (every 8192 machine cycles)
        while (frame_sequencer_counter_ >= 8192)
        {
            frame_sequencer_counter_ -= 8192;
            frame_sequencer_step_ = (frame_sequencer_step_ + 1) % 8;

            // Step 0, 2, 4, 6: Clock length counters
            if (frame_sequencer_step_ % 2 == 0)
            {
                // Length counter logic (simplified)
            }

            // Step 2, 6: Clock sweep
            if (frame_sequencer_step_ == 2 || frame_sequencer_step_ == 6)
            {
                // Sweep logic (simplified)
            }

            // Step 7: Clock volume envelope
            if (frame_sequencer_step_ == 7)
            {
                // Envelope logic (simplified)
            }
        }
    }

    uint8_t GBAPU::readRegister(uint16_t address) const
    {
        // Channel 1 registers (0xFF10-0xFF14)
        if (address == 0xFF10)
            return channel1_.nr10 | 0x80;
        if (address == 0xFF11)
            return channel1_.nr11 | 0x3F;
        if (address == 0xFF12)
            return channel1_.nr12;
        if (address == 0xFF13)
            return 0xFF; // Write-only
        if (address == 0xFF14)
            return channel1_.nr14 | 0xBF;

        // Channel 2 registers (0xFF16-0xFF19)
        if (address == 0xFF16)
            return channel2_.nr21 | 0x3F;
        if (address == 0xFF17)
            return channel2_.nr22;
        if (address == 0xFF18)
            return 0xFF; // Write-only
        if (address == 0xFF19)
            return channel2_.nr24 | 0xBF;

        // Channel 3 registers (0xFF1A-0xFF1E)
        if (address == 0xFF1A)
            return channel3_.nr30 | 0x7F;
        if (address == 0xFF1B)
            return 0xFF; // Write-only
        if (address == 0xFF1C)
            return channel3_.nr32 | 0x9F;
        if (address == 0xFF1D)
            return 0xFF; // Write-only
        if (address == 0xFF1E)
            return channel3_.nr34 | 0xBF;

        // Channel 4 registers (0xFF20-0xFF23)
        if (address == 0xFF20)
            return 0xFF; // Write-only
        if (address == 0xFF21)
            return channel4_.nr42;
        if (address == 0xFF22)
            return channel4_.nr43;
        if (address == 0xFF23)
            return channel4_.nr44 | 0xBF;

        // Master control registers
        if (address == 0xFF24)
            return nr50_;
        if (address == 0xFF25)
            return nr51_;
        if (address == 0xFF26)
            return nr52_ | 0x70;

        // Wave RAM (0xFF30-0xFF3F)
        if (address >= 0xFF30 && address <= 0xFF3F)
        {
            return channel3_.wave_ram[address - 0xFF30];
        }

        // Unused registers
        if (address == 0xFF15)
            return 0xFF;
        if (address == 0xFF1F)
            return 0xFF;
        if (address >= 0xFF27 && address <= 0xFF2F)
            return 0xFF;

        return 0xFF;
    }

    void GBAPU::writeRegister(uint16_t address, uint8_t value)
    {
        // When APU is disabled, only NR52 can be written
        if (!apu_enabled_ && address != 0xFF26)
        {
            static uint64_t dropped_write_count = 0;
            dropped_write_count++;
            if (dropped_write_count == 1)
                std::cerr << "[GBAPU] WARNING: APU is disabled - dropping register writes! apu_enabled_="
                          << apu_enabled_ << " nr52_=0x" << std::hex << (int)nr52_ << std::dec << std::endl;
            return;
        }

        // Channel 1 registers (0xFF10-0xFF14)
        if (address == 0xFF10)
        {
            channel1_.nr10 = value & 0x7F;
            return;
        }
        if (address == 0xFF11)
        {
            channel1_.nr11 = value;
            channel1_.length_counter = 64 - (value & 0x3F);
            return;
        }
        if (address == 0xFF12)
        {
            channel1_.nr12 = value;
            if ((value & 0xF8) == 0)
            {
                channel1_.enabled = false;
                updateNR52();
            }
            return;
        }
        if (address == 0xFF13)
        {
            channel1_.nr13 = value;
            return;
        }
        if (address == 0xFF14)
        {
            channel1_.nr14 = value & 0xC7;
            if (value & 0x80)
            {
                triggerChannel1();
            }
            return;
        }

        // Channel 2 registers (0xFF16-0xFF19)
        if (address == 0xFF16)
        {
            channel2_.nr21 = value;
            channel2_.length_counter = 64 - (value & 0x3F);
            return;
        }
        if (address == 0xFF17)
        {
            channel2_.nr22 = value;
            if ((value & 0xF8) == 0)
            {
                channel2_.enabled = false;
                updateNR52();
            }
            return;
        }
        if (address == 0xFF18)
        {
            channel2_.nr23 = value;
            return;
        }
        if (address == 0xFF19)
        {
            channel2_.nr24 = value & 0xC7;
            if (value & 0x80)
            {
                triggerChannel2();
            }
            return;
        }

        // Channel 3 registers (0xFF1A-0xFF1E)
        if (address == 0xFF1A)
        {
            channel3_.nr30 = value & 0x80;
            if (!(value & 0x80))
            {
                channel3_.enabled = false;
                updateNR52();
            }
            return;
        }
        if (address == 0xFF1B)
        {
            channel3_.nr31 = value;
            channel3_.length_counter = 256 - value;
            return;
        }
        if (address == 0xFF1C)
        {
            channel3_.nr32 = value & 0x60;
            return;
        }
        if (address == 0xFF1D)
        {
            channel3_.nr33 = value;
            return;
        }
        if (address == 0xFF1E)
        {
            channel3_.nr34 = value & 0xC7;
            if (value & 0x80)
            {
                triggerChannel3();
            }
            return;
        }

        // Channel 4 registers (0xFF20-0xFF23)
        if (address == 0xFF20)
        {
            channel4_.nr41 = value & 0x3F;
            channel4_.length_counter = 64 - (value & 0x3F);
            return;
        }
        if (address == 0xFF21)
        {
            channel4_.nr42 = value;
            if ((value & 0xF8) == 0)
            {
                channel4_.enabled = false;
                updateNR52();
            }
            return;
        }
        if (address == 0xFF22)
        {
            channel4_.nr43 = value;
            return;
        }
        if (address == 0xFF23)
        {
            channel4_.nr44 = value & 0xC0;
            if (value & 0x80)
            {
                triggerChannel4();
            }
            return;
        }

        // Master control registers
        if (address == 0xFF24)
        {
            nr50_ = value;
            return;
        }
        if (address == 0xFF25)
        {
            nr51_ = value;
            return;
        }
        if (address == 0xFF26)
        {
            bool new_enabled = (value & 0x80) != 0;
            std::cerr << "[GBAPU] NR52 write: 0x" << std::hex << (int)value << " (enable=" << new_enabled
                      << ") apu_enabled_=" << apu_enabled_ << std::dec << std::endl;
            if (apu_enabled_ && !new_enabled)
            {
                // APU disabled - reset all registers to power-on state
                channel1_.nr10 = 0x80;
                channel1_.nr11 = 0xBF;
                channel1_.nr12 = 0xF3;
                channel1_.nr13 = 0x00;
                channel1_.nr14 = 0xBF;
                channel1_.enabled = false;

                channel2_.nr21 = 0x3F;
                channel2_.nr22 = 0x00;
                channel2_.nr23 = 0x00;
                channel2_.nr24 = 0xBF;
                channel2_.enabled = false;

                channel3_.nr30 = 0x7F;
                channel3_.nr31 = 0xFF;
                channel3_.nr32 = 0x9F;
                channel3_.nr33 = 0x00;
                channel3_.nr34 = 0xBF;
                channel3_.enabled = false;

                channel4_.nr41 = 0xFF;
                channel4_.nr42 = 0x00;
                channel4_.nr43 = 0x00;
                channel4_.nr44 = 0xBF;
                channel4_.enabled = false;

                nr50_ = 0x77;
                nr51_ = 0xF3;
            }
            apu_enabled_ = new_enabled;
            updateNR52();
            return;
        }

        // Wave RAM (0xFF30-0xFF3F)
        if (address >= 0xFF30 && address <= 0xFF3F)
        {
            channel3_.wave_ram[address - 0xFF30] = value;
            return;
        }
    }

    void GBAPU::triggerChannel1()
    {
        channel1_.enabled = true;
        if (channel1_.length_counter == 0)
        {
            channel1_.length_counter = 64;
        }
        channel1_.frequency_timer = (2048 - ((channel1_.nr14 & 0x07) << 8 | channel1_.nr13)) * 4;
        channel1_.envelope_counter = channel1_.nr12 & 0x07;
        channel1_.volume = (channel1_.nr12 >> 4) & 0x0F;
        updateNR52();
    }

    void GBAPU::triggerChannel2()
    {
        channel2_.enabled = true;
        if (channel2_.length_counter == 0)
        {
            channel2_.length_counter = 64;
        }
        channel2_.frequency_timer = (2048 - ((channel2_.nr24 & 0x07) << 8 | channel2_.nr23)) * 4;
        channel2_.envelope_counter = channel2_.nr22 & 0x07;
        channel2_.volume = (channel2_.nr22 >> 4) & 0x0F;
        updateNR52();
    }

    void GBAPU::triggerChannel3()
    {
        channel3_.enabled = (channel3_.nr30 & 0x80) != 0;
        if (channel3_.length_counter == 0)
        {
            channel3_.length_counter = 256;
        }
        channel3_.frequency_timer = (2048 - ((channel3_.nr34 & 0x07) << 8 | channel3_.nr33)) * 2;
        channel3_.wave_position = 0;
        updateNR52();
    }

    void GBAPU::triggerChannel4()
    {
        channel4_.enabled = true;
        if (channel4_.length_counter == 0)
        {
            channel4_.length_counter = 64;
        }
        channel4_.envelope_counter = channel4_.nr42 & 0x07;
        channel4_.volume = (channel4_.nr42 >> 4) & 0x0F;
        channel4_.lfsr = 0x7FFF;
        updateNR52();
    }

    void GBAPU::updateNR52()
    {
        nr52_ = (apu_enabled_ ? 0x80 : 0x00) | 0x70 |
                (channel1_.enabled ? 0x01 : 0x00) |
                (channel2_.enabled ? 0x02 : 0x00) |
                (channel3_.enabled ? 0x04 : 0x00) |
                (channel4_.enabled ? 0x08 : 0x00);
    }

} // namespace GBZ80
