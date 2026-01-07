#include "VideoDriver.hpp"
#include "GBPPU.hpp"
#include "NetworkManager.hpp"
#include <iostream>
#include <sstream>
#include <cstring>
#include <unistd.h>
#include <termios.h>
#include <cstdlib>
#include <algorithm>
#include <vector>
#include <jpeglib.h>

namespace GBZ80
{
    VideoDriver::VideoDriver(NetworkManager *net_mgr)
        : net_mgr_(net_mgr), mode_(RenderMode::Colored), is_dirty_(true), screen_initialized_(false),
          udp_frame_id_(0)
    {
        const char *driver = std::getenv("GBEMU_VIDEO_DRIVER");
        const char *term = std::getenv("TERM");
        const char *scaleEnv = std::getenv("GBEMU_SCALE");
        const char *udpUpscaleEnv = std::getenv("GBEMU_UDP_UPSCALE");

        // Parse scale factor for raw mode (default 1). Clamp between 1 and 4.
        if (scaleEnv)
        {
            int parsed = std::atoi(scaleEnv);
            if (parsed >= 1 && parsed <= 4)
            {
                scale_ = parsed;
            }
        }

        if (driver && std::string(driver) == "raw")
        {
            mode_ = RenderMode::Raw;
        }
        else if (driver && std::string(driver) == "udp")
        {
            if (net_mgr_ && net_mgr_->isEnabled())
            {
                mode_ = RenderMode::Udp;
                std::cerr << "[VideoDriver] UDP mode enabled, target: " << net_mgr_->getHost()
                          << ":" << net_mgr_->getPort() << ", chunk_size=" << net_mgr_->getChunkSize() << std::endl;
            }
            else
            {
                std::cerr << "[VideoDriver] UDP driver requested but NetworkManager not available or disabled" << std::endl;
            }
        }
        else if (term && std::string(term).find("xterm-kitty") != std::string::npos)
        {
            // Terminals with strong graphics support default to raw for pixel control
            mode_ = RenderMode::Raw;
        }

        // Allow disabling UDP upscale (default on). Any value "0" disables.
        if (udpUpscaleEnv && std::string(udpUpscaleEnv) == "0")
        {
            udp_upscale_ = false;
        }

        previous_frame_.fill(0xFF);
    }

    bool VideoDriver::isNetworkEnabled() const
    {
        return net_mgr_ && net_mgr_->isEnabled() && mode_ == RenderMode::Udp;
    }

    std::string VideoDriver::renderFrame(const GBPPU &ppu)
    {
        const auto &framebuffer = ppu.getFrameBuffer();

        is_dirty_ = false;
        for (size_t i = 0; i < framebuffer.size(); ++i)
        {
            if (previous_frame_[i] != framebuffer[i])
            {
                is_dirty_ = true;
                break;
            }
        }

        previous_frame_ = framebuffer;

        switch (mode_)
        {
        case RenderMode::Blocks:
            return renderBlocks(framebuffer);
        case RenderMode::Colored:
            return renderColored(framebuffer);
        case RenderMode::Ascii:
            return renderAscii(framebuffer);
        case RenderMode::Raw:
            return renderRaw(framebuffer);
        case RenderMode::Udp:
            return renderUdp(framebuffer);
        default:
            return renderColored(framebuffer);
        }
    }

    std::string VideoDriver::renderBlocks(const std::array<uint8_t, 160 * 144> &framebuffer)
    {
        std::ostringstream output;

        // Only initialize screen once
        if (!screen_initialized_)
        {
            output << "\033[?1049h"; // Switch to alternate screen buffer
            output << "\033[2J";     // Clear screen
            output << "\033[?25l";   // Hide cursor

            // Draw borders once
            output << "\033[1;1H"; // Top border
            output << "┌" << std::string(80, '-') << "┐";
            output << "\033[74;1H"; // Bottom border
            output << "└" << std::string(80, '-') << "┘";

            screen_initialized_ = true;
        }

        // Render frame content only (not borders)
        for (int y = 0; y < 144; y += 2)
        {
            output << "\033[" << ((y / 2) + 2) << ";1H"; // Position at correct row
            output << "│";

            for (int x = 0; x < 160; x += 2)
            {
                if (x + 1 < 160 && y + 1 < 144)
                {
                    uint8_t tl = framebuffer[y * 160 + x];
                    uint8_t tr = framebuffer[y * 160 + (x + 1)];
                    uint8_t bl = framebuffer[(y + 1) * 160 + x];
                    uint8_t br = framebuffer[(y + 1) * 160 + (x + 1)];

                    int fill_pattern = (tl >> 1) | ((tr >> 1) << 1) | ((bl >> 1) << 2) | ((br >> 1) << 3);

                    const char *blocks[] = {
                        " ", "▗", "▖", "▄", "▝", "▐", "▞", "▟",
                        "▘", "▚", "▌", "▙", "▀", "▜", "▛", "█"};

                    output << blocks[fill_pattern];
                }
                else
                {
                    output << " ";
                }
            }

            output << "│";
        }

        output << std::flush;

        return output.str();
    }

    std::string VideoDriver::renderColored(const std::array<uint8_t, 160 * 144> &framebuffer)
    {
        std::ostringstream output;

        // Only initialize screen once
        if (!screen_initialized_)
        {
            output << "\033[?1049h"; // Switch to alternate screen buffer
            output << "\033[2J";     // Clear screen
            output << "\033[?25l";   // Hide cursor

            // Draw borders once (full vertical resolution: 144 rows)
            output << "\033[1;1H"; // Top border
            output << "┌" << std::string(160, '-') << "┐";
            output << "\033[146;1H"; // Bottom border (row 146: 1 top + 144 content + 1 bottom)
            output << "└" << std::string(160, '-') << "┘";

            screen_initialized_ = true;
        }

        // Render frame content at FULL resolution (160x144)
        for (int y = 0; y < 144; ++y)
        {
            output << "\033[" << (y + 2) << ";1H"; // Position at row y+2, col 1
            output << "│";

            for (int x = 0; x < 160; ++x) // Full horizontal resolution
            {
                uint8_t pixel = framebuffer[y * 160 + x];

                // Map Game Boy shades (0=lightest, 3=darkest) to ANSI colors
                output << "\033[";
                switch (pixel & 0x03)
                {
                case 0:
                    output << "40m"; // Black (inverted from white)
                    break;
                case 1:
                    output << "100m"; // Dark gray (inverted from light gray)
                    break;
                case 2:
                    output << "47m"; // Light gray (inverted from dark gray)
                    break;
                case 3:
                    output << "107m"; // Bright white (inverted from black)
                    break;
                }

                output << " \033[0m"; // Single space per pixel for full resolution
            }

            output << "│";
        }

        output << std::flush;

        return output.str();
    }

    std::string VideoDriver::renderAscii(const std::array<uint8_t, 160 * 144> &framebuffer)
    {
        std::ostringstream output;
        output << "\033[H";
        output << "\033[?25l";
        output << "┌" << std::string(80, '-') << "┐\n";

        const char *shades[] = {" ", "░", "▒", "█"};

        for (int y = 0; y < 144; y += 2)
        {
            output << "│";

            for (int x = 0; x < 160; x += 2)
            {
                if (x + 1 < 160 && y + 1 < 144)
                {
                    uint8_t tl = framebuffer[y * 160 + x];
                    uint8_t tr = framebuffer[y * 160 + (x + 1)];
                    uint8_t bl = framebuffer[(y + 1) * 160 + x];
                    uint8_t br = framebuffer[(y + 1) * 160 + (x + 1)];

                    uint8_t avg = (tl + tr + bl + br) / 4;
                    output << shades[avg];
                }
                else
                {
                    output << " ";
                }
            }

            output << "│\n";
        }

        output << "└" << std::string(80, '-') << "┘\n";
        output << "\033[?25h";

        return output.str();
    }

    void VideoDriver::clearScreen()
    {
        std::cout << "\033[2J"; // Clear entire screen
        std::cout << "\033[H";  // Move cursor to home
        std::cout.flush();
    }

    void VideoDriver::cursorHome()
    {
        std::cout << "\033[H";
        std::cout.flush();
    }

    void VideoDriver::enableRawMode()
    {
        struct termios tty;
        tcgetattr(STDIN_FILENO, &tty);
        tty.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &tty);
    }

    void VideoDriver::disableRawMode()
    {
        struct termios tty;
        tcgetattr(STDIN_FILENO, &tty);
        tty.c_lflag |= (ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &tty);
    }

    std::string VideoDriver::renderUdp(const std::array<uint8_t, 160 * 144> &framebuffer)
    {
        if (!net_mgr_ || !net_mgr_->isEnabled())
        {
            static bool logged = false;
            if (!logged)
            {
                std::cerr << "[VideoDriver] renderUdp called but net_mgr is "
                          << (net_mgr_ ? "disabled" : "null") << std::endl;
                logged = true;
            }
            return {};
        }

        std::vector<uint8_t> jpegData;

        // DMG greenish palette (RGB)
        const uint8_t palette[4][3] = {
            {155, 188, 15}, // Lightest
            {139, 172, 15}, // Light
            {48, 98, 48},   // Dark
            {15, 56, 15}    // Darkest
        };

        if (udp_upscale_)
        {
            // Upscale framebuffer from 160x144 to 640x480, fill RGB buffer
            const int targetWidth = 640;
            const int targetHeight = 480;
            std::vector<uint8_t> rgb(targetWidth * targetHeight * 3);

            for (int y = 0; y < targetHeight; ++y)
            {
                int srcY = (y * 144) / targetHeight;
                for (int x = 0; x < targetWidth; ++x)
                {
                    int srcX = (x * 160) / targetWidth;
                    uint8_t shade = framebuffer[srcY * 160 + srcX] & 0x03;
                    size_t idx = (y * targetWidth + x) * 3;
                    rgb[idx + 0] = palette[shade][0];
                    rgb[idx + 1] = palette[shade][1];
                    rgb[idx + 2] = palette[shade][2];
                }
            }

            jpegData = compressToJPEGRGB(targetWidth, targetHeight, rgb, 85);
        }
        else
        {
            // No upscaling: native 160x144, still send RGB with DMG palette
            const int targetWidth = 160;
            const int targetHeight = 144;
            std::vector<uint8_t> rgb(targetWidth * targetHeight * 3);

            for (int y = 0; y < targetHeight; ++y)
            {
                for (int x = 0; x < targetWidth; ++x)
                {
                    uint8_t shade = framebuffer[y * 160 + x] & 0x03;
                    size_t idx = (y * targetWidth + x) * 3;
                    rgb[idx + 0] = palette[shade][0];
                    rgb[idx + 1] = palette[shade][1];
                    rgb[idx + 2] = palette[shade][2];
                }
            }

            jpegData = compressToJPEGRGB(targetWidth, targetHeight, rgb, 85);
        }

        if (jpegData.empty())
        {
            static bool logged = false;
            if (!logged)
            {
                std::cerr << "[VideoDriver] MJPEG compression failed" << std::endl;
                logged = true;
            }
            return {};
        }

        // Send MJPEG-compressed frame over UDP with chunking support
        // Packet format: [format:1][frame_id:4][total_size:4][total_chunks:2][chunk_index:2][payload:variable]
        // format: 0x01 = MJPEG (Motion JPEG)
        const uint8_t formatType = 0x01; // MJPEG format identifier
        const size_t headerSize = 13;    // 1 + 4 + 4 + 2 + 2
        const size_t totalDataSize = jpegData.size();
        const size_t payloadPerChunk = net_mgr_->getChunkSize();
        const uint16_t totalChunks = (totalDataSize + payloadPerChunk - 1) / payloadPerChunk;

        uint32_t frameId = udp_frame_id_++;

        // Log compression statistics on first frame
        static bool loggedStats = false;
        if (!loggedStats && totalChunks > 0)
        {
            std::cerr << "[VideoDriver] MJPEG compression: " << totalDataSize << " bytes "
                      << "(upscaled 640x480, compression ratio: " << (100.0 * (1.0 - (double)totalDataSize / (640 * 480))) << "%)" << std::endl;
            loggedStats = true;
        }

        // Send each chunk
        for (uint16_t chunkIdx = 0; chunkIdx < totalChunks; ++chunkIdx)
        {
            size_t offset = chunkIdx * payloadPerChunk;
            size_t chunkPayloadSize = std::min(payloadPerChunk, totalDataSize - offset);

            // Build packet: header + payload
            std::vector<uint8_t> packet(headerSize + chunkPayloadSize);

            // Header (network byte order)
            uint32_t frameIdNet = htonl(frameId);
            uint32_t totalSizeNet = htonl(static_cast<uint32_t>(totalDataSize));
            uint16_t totalChunksNet = htons(totalChunks);
            uint16_t chunkIdxNet = htons(chunkIdx);

            packet[0] = formatType;
            std::memcpy(packet.data() + 1, &frameIdNet, 4);
            std::memcpy(packet.data() + 5, &totalSizeNet, 4);
            std::memcpy(packet.data() + 9, &totalChunksNet, 2);
            std::memcpy(packet.data() + 11, &chunkIdxNet, 2);
            std::memcpy(packet.data() + headerSize, jpegData.data() + offset, chunkPayloadSize);

            // Send chunk via NetworkManager
            ssize_t bytes_sent = net_mgr_->sendTo(packet.data(), packet.size(),
                                                  net_mgr_->getHost(), net_mgr_->getPort());

            // Log errors periodically
            if (bytes_sent < 0)
            {
                static int error_count = 0;
                if (++error_count % 300 == 0) // Log every ~5 seconds at 59.73 Hz
                {
                    std::cerr << "[VideoDriver] Warning: Failed to send UDP frame chunk (errno="
                              << errno << ", target=" << net_mgr_->getHost() << ":" << net_mgr_->getPort() << ")" << std::endl;
                }
                break; // Stop sending remaining chunks on error
            }
        }

        // No terminal output in UDP mode
        return {};
    }

    template <int w, int h>
    std::vector<uint8_t> VideoDriver::compressToMJPEG(const std::array<uint8_t, w * h> &framebuffer, int quality)
    {
        // Output buffer for compressed data
        std::vector<uint8_t> compressedData;
        unsigned long compressedSize = 0;
        unsigned char *compressedBuffer = nullptr;

        // JPEG compression using libjpeg
        struct jpeg_compress_struct cinfo;
        struct jpeg_error_mgr jerr;

        // Initialize JPEG compression object
        cinfo.err = jpeg_std_error(&jerr);
        jpeg_create_compress(&cinfo);

        // Set up custom destination manager for memory buffer
        jpeg_mem_dest(&cinfo, &compressedBuffer, &compressedSize);

        // Set image parameters using template dimensions
        cinfo.image_width = w;      // Width (from template parameter)
        cinfo.image_height = h;     // Height (from template parameter)
        cinfo.input_components = 1; // Grayscale (1 component)
        cinfo.in_color_space = JCS_GRAYSCALE;

        // Set default compression parameters
        jpeg_set_defaults(&cinfo);

        // Set quality level (0-100)
        quality = std::min(100, std::max(0, quality));
        jpeg_set_quality(&cinfo, quality, TRUE);

        // Start compression
        jpeg_start_compress(&cinfo, TRUE);

        // Buffer data is already in correct format (0-255 grayscale)
        // Write scanlines directly from the input buffer
        JSAMPROW rowPointer[1];
        for (int y = 0; y < h; ++y)
        {
            // Get pointer to scanline in the input buffer
            rowPointer[0] = const_cast<JSAMPLE *>(framebuffer.data() + y * w);
            jpeg_write_scanlines(&cinfo, rowPointer, 1);
        }

        // Finish compression
        jpeg_finish_compress(&cinfo);

        // Copy compressed data to output vector
        if (compressedBuffer && compressedSize > 0)
        {
            compressedData.assign(compressedBuffer, compressedBuffer + compressedSize);
        }

        // Clean up
        jpeg_destroy_compress(&cinfo);
        if (compressedBuffer)
        {
            free(compressedBuffer);
        }

        return compressedData;
    }

    std::vector<uint8_t> VideoDriver::compressToJPEGRGB(int w, int h, const std::vector<uint8_t> &rgbBuffer, int quality)
    {
        std::vector<uint8_t> compressedData;
        if (rgbBuffer.size() != static_cast<size_t>(w * h * 3))
        {
            std::cerr << "[VideoDriver] compressToJPEGRGB: size mismatch (" << rgbBuffer.size() << " != " << w * h * 3 << ")" << std::endl;
            return compressedData;
        }

        unsigned long compressedSize = 0;
        unsigned char *compressedBuffer = nullptr;

        struct jpeg_compress_struct cinfo;
        struct jpeg_error_mgr jerr;

        cinfo.err = jpeg_std_error(&jerr);
        jpeg_create_compress(&cinfo);

        jpeg_mem_dest(&cinfo, &compressedBuffer, &compressedSize);

        cinfo.image_width = w;
        cinfo.image_height = h;
        cinfo.input_components = 3; // RGB
        cinfo.in_color_space = JCS_RGB;

        jpeg_set_defaults(&cinfo);
        quality = std::min(100, std::max(0, quality));
        jpeg_set_quality(&cinfo, quality, TRUE);

        jpeg_start_compress(&cinfo, TRUE);

        JSAMPROW rowPointer[1];
        const uint8_t *data = rgbBuffer.data();
        const int stride = w * 3;
        while (cinfo.next_scanline < cinfo.image_height)
        {
            rowPointer[0] = const_cast<JSAMPLE *>(data + cinfo.next_scanline * stride);
            jpeg_write_scanlines(&cinfo, rowPointer, 1);
        }

        jpeg_finish_compress(&cinfo);

        if (compressedBuffer && compressedSize > 0)
        {
            compressedData.assign(compressedBuffer, compressedBuffer + compressedSize);
        }

        jpeg_destroy_compress(&cinfo);
        if (compressedBuffer)
        {
            free(compressedBuffer);
        }

        return compressedData;
    }

    std::string VideoDriver::renderRaw(const std::array<uint8_t, 160 * 144> &framebuffer)
    {
        std::ostringstream output;

        if (!screen_initialized_)
        {
            output << "\033[?1049h"; // Switch to alternate screen buffer
            output << "\033[2J";     // Clear screen
            output << "\033[?25l";   // Hide cursor
            screen_initialized_ = true;
        }

        // DMG palette mapped to simple grayscale (lighter first)
        const char *bgColors[] = {
            "\033[48;2;224;248;208m", // Lightest
            "\033[48;2;136;192;112m", // Light
            "\033[48;2;52;104;86m",   // Dark
            "\033[48;2;8;24;32m"      // Darkest
        };

        // Draw scaled frame starting at top-left (no borders)
        const int scaledWidth = 160 / scale_;
        const int scaledHeight = 144 / scale_;

        for (int y = 0; y < scaledHeight; ++y)
        {
            output << "\033[" << (y + 1) << ";1H"; // Move cursor to row

            uint8_t lastShade = 0xFF;
            for (int x = 0; x < scaledWidth; ++x)
            {
                // Sample a block of size scale_ x scale_ and pick the average shade
                int accum = 0;
                for (int yy = 0; yy < scale_; ++yy)
                {
                    for (int xx = 0; xx < scale_; ++xx)
                    {
                        int srcY = y * scale_ + yy;
                        int srcX = x * scale_ + xx;
                        accum += framebuffer[srcY * 160 + srcX] & 0x03;
                    }
                }
                uint8_t shade = static_cast<uint8_t>(accum / (scale_ * scale_)) & 0x03;

                if (shade != lastShade)
                {
                    output << bgColors[shade];
                    lastShade = shade;
                }
                output << ' ';
            }
            output << "\033[0m"; // Reset after each line
        }

        output << std::flush;
        return output.str();
    }

    VideoDriver::~VideoDriver()
    {
        // Network manager is owned and cleaned up elsewhere
    }

    std::string VideoDriver::getPixelChar(uint8_t shade)
    {
        switch (shade & 0x03)
        {
        case 0:
            return " "; // White
        case 1:
            return "░"; // Light gray
        case 2:
            return "▒"; // Dark gray
        case 3:
            return "█"; // Black
        default:
            return " ";
        }
    }

    std::string VideoDriver::getColorCode(uint8_t shade)
    {
        switch (shade & 0x03)
        {
        case 0:
            return "\033[107m"; // Bright white background
        case 1:
            return "\033[47m"; // Light gray background
        case 2:
            return "\033[100m"; // Dark gray background
        case 3:
            return "\033[40m"; // Black background
        default:
            return "\033[107m";
        }
    }

} // namespace GBZ80
