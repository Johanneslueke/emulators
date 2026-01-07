#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>

namespace GBZ80
{
    class NetworkManager;

    /**
     * @brief Simple audio driver that compresses PCM using mu-law and sends via UDP.
     *
     * This driver is intentionally lightweight: it accepts 16-bit mono PCM samples
     * (enqueueSamples) and ships them in small UDP packets to a remote client. Each
     * packet carries a tiny header with sequence, sample rate, and frame length.
     */
    class AudioDriver
    {
    public:
        enum class Encoding
        {
            RAW_PCM, // Uncompressed 16-bit PCM (2 bytes per sample)
            MULAW,   // G.711 mu-law (1 byte per sample)
            ALAW     // G.711 A-law (1 byte per sample)
        };

        struct Config
        {
            std::string host{"localhost"};
            uint16_t port{6001};
            uint32_t sample_rate{44100};
            uint16_t chunk_samples{512}; // samples per UDP packet
            Encoding encoding{Encoding::MULAW};
            bool little_endian{true}; // byte order for raw PCM
            bool enabled{false};
        };

        explicit AudioDriver(NetworkManager *net_mgr);
        ~AudioDriver();

        AudioDriver(const AudioDriver &) = delete;
        AudioDriver &operator=(const AudioDriver &) = delete;

        void start();
        void stop();

        // Enqueue raw 16-bit mono PCM samples
        void enqueueSamples(const int16_t *samples, size_t count);

        static Config loadFromEnvironment();
        const Config &config() const { return config_; }

    private:
        static constexpr uint8_t kFormatAudio = 0x02; // distinguish from video packets

        struct PacketHeader
        {
            uint8_t format;        // packet type identifier (0x02 = audio)
            uint8_t encoding;      // encoding type: 0=raw PCM, 1=mu-law, 2=A-law
            uint32_t seq;          // incremental sequence id
            uint64_t timestamp_ms; // coarse timestamp (8 bytes)
            uint32_t sample_rate;  // in Hz (4 bytes)
            uint16_t samples;      // number of samples (not bytes)
        } __attribute__((packed));

        uint8_t encodeMuLaw(int16_t sample) const;
        uint8_t encodeALaw(int16_t sample) const;
        void workerLoop();

        NetworkManager *net_mgr_;
        Config config_;
        std::thread worker_;
        std::mutex mutex_;
        std::condition_variable cv_;
        std::vector<int16_t> queue_;
        std::atomic<bool> running_{false};
        uint32_t seq_{0};

        // Decimation state for downsampling fast input
        double phase_{0.0}; // phase accumulator for sample selection
    };

} // namespace GBZ80
