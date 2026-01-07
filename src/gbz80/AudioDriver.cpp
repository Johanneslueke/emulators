#include "AudioDriver.hpp"
#include "NetworkManager.hpp"
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <iostream>

namespace GBZ80
{
    namespace
    {
        // Clamp helper
        inline int16_t clamp16(int32_t v)
        {
            if (v > 32767)
                return 32767;
            if (v < -32768)
                return -32768;
            return static_cast<int16_t>(v);
        }
    }

    AudioDriver::AudioDriver(NetworkManager *net_mgr)
        : net_mgr_(net_mgr), config_(loadFromEnvironment())
    {
        // Align audio destination host with video/UDP host when available
        if (net_mgr_ && net_mgr_->isEnabled())
        {
            config_.host = net_mgr_->getHost();
            config_.port = net_mgr_->getPort();
            // Keep audio port separate - only align host
        }
    }

    AudioDriver::~AudioDriver()
    {
        stop();
    }

    void AudioDriver::start()
    {
        if (!config_.enabled)
        {
            return;
        }
        if (!net_mgr_ || !net_mgr_->isEnabled())
        {
            std::cerr << "[AudioDriver] Network manager not available or disabled" << std::endl;
            return;
        }
        if (running_)
        {
            return;
        }
        running_ = true;
        worker_ = std::thread(&AudioDriver::workerLoop, this);
        std::cerr << "[AudioDriver] UDP audio enabled -> " << config_.host << ":" << config_.port
                  << " sr=" << config_.sample_rate << " chunk=" << config_.chunk_samples << " samples" << std::endl;
    }

    void AudioDriver::stop()
    {
        if (running_)
        {
            running_ = false;
            cv_.notify_all();
            if (worker_.joinable())
                worker_.join();
        }
    }

    void AudioDriver::enqueueSamples(const int16_t *samples, size_t count)
    {
        if (!config_.enabled || count == 0)
            return;
        
        std::lock_guard<std::mutex> lock(mutex_);
        
        // Simple decimation: take every 2nd sample to convert ~96kHz to ~48kHz
        // Then the AudioDriver's internal timing handles the final rate to 44.1kHz
        std::vector<int16_t> decimated;
        for (size_t i = 0; i < count; i++)
        {
            // Use phase accumulator for proper sample selection
            phase_ += 1.0;
            if (phase_ >= 2.0)  // Take every other sample (2.18:1 ratio, so roughly every 2nd)
            {
                phase_ -= 2.0;
                decimated.push_back(samples[i]);
            }
        }
        
        // Enqueue decimated samples
        queue_.insert(queue_.end(), decimated.begin(), decimated.end());
        
        static uint64_t output_count = 0;
        output_count += decimated.size();
        if (output_count % 44100 == 0)
        {
            std::cerr << "[AudioDriver] Enqueued " << decimated.size() << " samples, "
                      << "queue_size: " << queue_.size() << std::endl;
        }
        
        cv_.notify_all();
    }

    AudioDriver::Config AudioDriver::loadFromEnvironment()
    {
        Config cfg;
        const char *driver = std::getenv("GBEMU_AUDIO_DRIVER");
        if (driver && std::string(driver) == "udp")
        {
            cfg.enabled = true;
        }

        if (const char *h = std::getenv("GBEMU_AUDIO_HOST"))
            cfg.host = h;
        if (const char *p = std::getenv("GBEMU_AUDIO_PORT"))
            cfg.port = static_cast<uint16_t>(std::atoi(p));
        if (const char *sr = std::getenv("GBEMU_AUDIO_SR"))
            cfg.sample_rate = static_cast<uint32_t>(std::atoi(sr));
        if (const char *cs = std::getenv("GBEMU_AUDIO_CHUNK"))
        {
            int v = std::atoi(cs);
            if (v > 32 && v < 4096)
                cfg.chunk_samples = static_cast<uint16_t>(v);
        }

        // Parse encoding format: raw, mulaw, alaw (default: mulaw)
        if (const char *enc = std::getenv("GBEMU_AUDIO_ENCODING"))
        {
            std::string encoding(enc);
            if (encoding == "raw" || encoding == "pcm")
                cfg.encoding = Encoding::RAW_PCM;
            else if (encoding == "alaw")
                cfg.encoding = Encoding::ALAW;
            else if (encoding == "mulaw")
                cfg.encoding = Encoding::MULAW;
        }

        return cfg;
    }

    uint8_t AudioDriver::encodeMuLaw(int16_t sample) const
    {
        // G.711 mu-law encoding (ITU-T G.711)
        const uint16_t MULAW_MAX = 0x1FFF; // 8191
        const uint16_t MULAW_BIAS = 0x84;  // 132

        // Get absolute value and sign
        uint16_t absSample = (sample < 0) ? static_cast<uint16_t>(-sample) : static_cast<uint16_t>(sample);
        uint8_t sign = (sample < 0) ? 0x80 : 0x00;

        // Add bias
        absSample = (absSample + MULAW_BIAS > MULAW_MAX) ? MULAW_MAX : (absSample + MULAW_BIAS);

        // Find exponent (leading zero count in range [0-7])
        uint8_t exponent = 0;
        uint16_t mask = 0x0100; // Start from bit 8
        while (exponent < 7 && (absSample & mask) == 0)
        {
            mask >>= 1;
            exponent++;
        }

        // Extract mantissa
        uint8_t mantissa = (absSample >> ((exponent == 0) ? 4 : (exponent + 3))) & 0x0F;

        // Assemble mu-law byte (complement all bits)
        uint8_t ulaw = ~(sign | (exponent << 4) | mantissa);
        return ulaw;
    }

    uint8_t AudioDriver::encodeALaw(int16_t sample) const
    {
        // G.711 A-law encoding (ITU-T G.711)
        const uint16_t ALAW_MAX = 0x0FFF; // 4095

        // Get absolute value and sign
        uint16_t absSample = (sample < 0) ? static_cast<uint16_t>(-sample) : static_cast<uint16_t>(sample);
        uint8_t sign = (sample < 0) ? 0x00 : 0x80;

        // Clamp to max
        if (absSample > ALAW_MAX)
            absSample = ALAW_MAX;

        // Find exponent
        uint8_t exponent = 0;
        if (absSample >= 256)
        {
            for (uint16_t mask = 0x0800; exponent < 7; exponent++, mask >>= 1)
            {
                if (absSample & mask)
                    break;
            }
        }

        // Extract mantissa
        uint8_t mantissa = (absSample >> ((exponent == 0) ? 4 : (exponent + 3))) & 0x0F;

        // Assemble A-law byte (XOR with 0x55 for compatibility)
        uint8_t alaw = sign | (exponent << 4) | mantissa;
        return alaw ^ 0x55;
    }

    void AudioDriver::workerLoop()
    {
        using clock = std::chrono::high_resolution_clock;
        auto nextSend = clock::now();

        const size_t maxPacketSamples = config_.chunk_samples;
        std::vector<uint8_t> packet;
        packet.reserve(sizeof(PacketHeader) + maxPacketSamples);

        while (running_)
        {
            std::vector<int16_t> batch;
            {
                std::unique_lock<std::mutex> lock(mutex_);
                cv_.wait_for(lock, std::chrono::milliseconds(5), [&]()
                             { return !running_ || queue_.size() >= maxPacketSamples; });
                if (!running_)
                    break;
                if (queue_.empty())
                {
                    // Generate silence if nothing queued
                    batch.assign(maxPacketSamples, 0);
                }
                else
                {
                    size_t take = std::min(queue_.size(), maxPacketSamples);
                    batch.insert(batch.end(), queue_.begin(), queue_.begin() + take);
                    queue_.erase(queue_.begin(), queue_.begin() + take);
                    if (batch.size() < maxPacketSamples)
                        batch.resize(maxPacketSamples, 0);
                }
            }

            // Build packet
            packet.clear();
            PacketHeader hdr{};
            hdr.format = kFormatAudio;
            hdr.encoding = static_cast<uint8_t>(config_.encoding);
            hdr.seq = seq_++;
            auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(clock::now().time_since_epoch()).count();
            hdr.timestamp_ms = static_cast<uint64_t>(now_ms);
            hdr.sample_rate = static_cast<uint32_t>(config_.sample_rate);
            hdr.samples = static_cast<uint16_t>(batch.size());

            packet.insert(packet.end(), reinterpret_cast<uint8_t *>(&hdr), reinterpret_cast<uint8_t *>(&hdr) + sizeof(PacketHeader));

            static uint32_t sample_log_count = 0;
            for (size_t i = 0; i < batch.size(); i++)
            {
                int16_t raw = batch[i];

                // Encode based on selected format
                if (config_.encoding == Encoding::RAW_PCM)
                {
                    // Raw 16-bit PCM
                    if (config_.little_endian)
                    {
                        // Little-endian (LSB first)
                        packet.push_back(raw & 0xFF);
                        packet.push_back((raw >> 8) & 0xFF);
                    }
                    else
                    {
                        // Big-endian (MSB first)
                        packet.push_back((raw >> 8) & 0xFF);
                        packet.push_back(raw & 0xFF);
                    }
                }
                else if (config_.encoding == Encoding::MULAW)
                {
                    packet.push_back(encodeMuLaw(clamp16(raw)));
                }
                else if (config_.encoding == Encoding::ALAW)
                {
                    packet.push_back(encodeALaw(clamp16(raw)));
                }

                // Log first few samples from first packet
                if (sample_log_count < 10)
                {
                    std::cerr << "[AudioDriver] Sample " << sample_log_count << ": raw=" << raw << std::endl;
                    sample_log_count++;
                }
            }

            if (net_mgr_ && net_mgr_->isEnabled())
            {
                static uint32_t packets_sent = 0;
                ssize_t sent = net_mgr_->sendTo(packet.data(), packet.size(), config_.host, config_.port);
                packets_sent++;
                // if (packets_sent % 10 == 0)
                // {
                //     std::cerr << "[AudioDriver] Sent " << packets_sent << " packets (" << packet.size()
                //               << " bytes, last send: " << sent << " bytes) to "
                //               << config_.host << ":" << config_.port << std::endl;
                // }
            }
            else
            {
                static bool logged = false;
                if (!logged)
                {
                    std::cerr << "[AudioDriver] ERROR: Cannot send - net_mgr_=" << (void *)net_mgr_
                              << " enabled=" << (net_mgr_ ? net_mgr_->isEnabled() : false) << std::endl;
                    logged = true;
                }
            }

            auto delta = std::chrono::duration<double>(static_cast<double>(batch.size()) / config_.sample_rate);
            nextSend += std::chrono::duration_cast<clock::duration>(delta);
            std::this_thread::sleep_until(nextSend);
        }
    }

} // namespace GBZ80
