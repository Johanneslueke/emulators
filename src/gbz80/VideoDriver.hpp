#pragma once

#include <cstdint>
#include <string>
#include <array>
#include <vector>

// The VideoDriver renders frames to terminal or network output.
// Network I/O is managed by NetworkManager which is shared with other modules.

namespace GBZ80
{
    // Forward declarations
    class GBPPU;
    class NetworkManager;

    // Terminal video output driver for Game Boy display
    // Renders 160x144 pixel framebuffer to terminal using ANSI escape codes
    class VideoDriver
    {
    public:
        /// @brief Create video driver with optional network manager
        /// @param net_mgr Shared network manager (optional, for UDP output)
        explicit VideoDriver(NetworkManager *net_mgr = nullptr);
        ~VideoDriver();

        // Network support
        bool isNetworkEnabled() const;
        NetworkManager *getNetworkManager() const { return net_mgr_; }

        // Render frame from PPU to terminal
        // Returns the rendered frame as a string (for potential logging or buffering)
        std::string renderFrame(const GBPPU &ppu);

        // Compress frame data to MJPEG format
        // Takes grayscale framebuffer (160x144) and returns JPEG-compressed data
        // Returns empty vector if compression fails
        template <int w, int h>
        std::vector<uint8_t> compressToMJPEG(const std::array<uint8_t, w * h> &framebuffer, int quality = 85);

        // Clear terminal screen
        static void clearScreen();

        // Move cursor to home position
        static void cursorHome();

        // Enable raw terminal mode (for better rendering)
        static void enableRawMode();

        // Disable raw terminal mode
        static void disableRawMode();

    private:
        // Render modes using different character sets
        enum class RenderMode
        {
            Blocks,  // Use Unicode block characters (full, half, quarter blocks)
            Braille, // Use Braille characters for finer detail
            Ascii,   // Use ASCII characters (simpler, wider compatibility)
            Colored, // Use ANSI color codes with spaces
            Raw,     // Full 1:1 pixel mapping using background colors only (no borders)
            Udp      // Stream framebuffer over UDP, no terminal output
        };

        // Get character and color for pixel shade (0-3)
        std::string getPixelChar(uint8_t shade);

        // Get ANSI color code for shade
        std::string getColorCode(uint8_t shade);

        // Render using block characters (2x2 pixels per character)
        std::string renderBlocks(const std::array<uint8_t, 160 * 144> &framebuffer);

        // Render using colored spaces
        std::string renderColored(const std::array<uint8_t, 160 * 144> &framebuffer);

        // Render using ASCII characters
        std::string renderAscii(const std::array<uint8_t, 160 * 144> &framebuffer);

        // Render using direct background colors per pixel (no borders, full control)
        std::string renderRaw(const std::array<uint8_t, 160 * 144> &framebuffer);

        // Render by streaming raw shades over UDP (returns empty string)
        std::string renderUdp(const std::array<uint8_t, 160 * 144> &framebuffer);

        // Scale factor for raw mode (1=full size, 2=half width/height, etc.)
        int scale_ = 1;

        // Compress RGB buffer (w x h, 3 bytes per pixel) into JPEG
        std::vector<uint8_t> compressToJPEGRGB(int w, int h, const std::vector<uint8_t> &rgbBuffer, int quality = 85);

        // Current render mode
        RenderMode mode_;

        // Cache for previous frame (to detect changes)
        std::array<uint8_t, 160 * 144> previous_frame_;
        bool is_dirty_;
        bool screen_initialized_;

        // Network manager reference (optional, shared across modules)
        NetworkManager *net_mgr_;
        uint32_t udp_frame_id_ = 0;

        // UDP options
        bool udp_upscale_ = true; // Upscale to 640x480 before MJPEG; can be disabled via env
    };

} // namespace GBZ80
