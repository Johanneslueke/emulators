#pragma once

#include <cstdint>
#include <array>
#include <functional>

// Game Boy Picture Processing Unit
// Handles LCD display, background, window, and sprite rendering

namespace GBZ80
{

    // LCD modes for state machine
    enum class LCDMode : uint8_t
    {
        HBlank = 0,       // Mode 0: Horizontal blank (204 dots)
        VBlank = 1,       // Mode 1: Vertical blank (4560 dots per line, 10 lines)
        OAMSearch = 2,    // Mode 2: Searching OAM for sprites (80 dots)
        PixelTransfer = 3 // Mode 3: Transferring data to LCD (172 dots)
    };

    // PPU registers (memory-mapped I/O)
    struct PPURegisters
    {
        // LCD Control (0xFF40)
        uint8_t lcdc; // Bit 7: LCD enable, 6: Window tile map, 5: Window enable,
                      // 4: BG/Window tile data, 3: BG tile map, 2: Obj size,
                      // 1: Obj enable, 0: BG/Window enable

        // LCD Status (0xFF41)
        uint8_t stat; // Bit 6: LYC=LY interrupt, 5: Mode 2 interrupt, 4: Mode 1 interrupt,
                      // 3: Mode 0 interrupt, 2: LYC=LY flag, 1-0: Mode flag

        // Scrolling (0xFF42-0xFF43)
        uint8_t scy; // Scroll Y
        uint8_t scx; // Scroll X

        // LY/LYC (0xFF44-0xFF45)
        uint8_t ly;  // LCD Y coordinate (0-153, 144-153 = VBlank)
        uint8_t lyc; // LY compare (triggers interrupt if LY == LYC)

        // DMA (0xFF46)
        uint8_t dma; // OAM DMA transfer source address (high byte)

        // Palettes (0xFF47-0xFF49)
        uint8_t bgp;  // Background palette (2 bits per color, 4 colors)
        uint8_t obp0; // Object palette 0
        uint8_t obp1; // Object palette 1

        // Window position (0xFF4A-0xFF4B)
        uint8_t wy; // Window Y position
        uint8_t wx; // Window X position (offset by 7)

        PPURegisters() : lcdc(0x91), stat(0x00), scy(0), scx(0),
                         ly(0), lyc(0), dma(0),
                         bgp(0xFC), obp0(0xFF), obp1(0xFF),
                         wy(0), wx(0) {}
    };

    // Sprite attributes (OAM entry)
    struct Sprite
    {
        uint8_t y;     // Y position (offset by 16)
        uint8_t x;     // X position (offset by 8)
        uint8_t tile;  // Tile number
        uint8_t flags; // Bit 7: Priority, 6: Y flip, 5: X flip, 4: Palette number

        Sprite() : y(0), x(0), tile(0), flags(0) {}
    };

    class GBPPU
    {
    public:
        GBPPU();
        ~GBPPU() = default;

        // Set interrupt request callback
        using InterruptCallback = std::function<void(uint8_t interrupt_bit)>;
        void setInterruptCallback(InterruptCallback callback) { interrupt_callback_ = callback; }

        // Step PPU by given number of CPU cycles
        void step(uint32_t cycles);

        // Reset PPU to initial state
        void reset();

        // Register access
        uint8_t readRegister(uint16_t address) const;
        void writeRegister(uint16_t address, uint8_t value);

        // VRAM access (0x8000-0x9FFF)
        uint8_t readVRAM(uint16_t address) const;
        void writeVRAM(uint16_t address, uint8_t value);

        // Direct VRAM peek (bypasses LCD mode restrictions for debugging)
        uint8_t peekVRAM(uint16_t address) const
        {
            if (address >= 0x8000 && address <= 0x9FFF)
            {
                return vram_[address - 0x8000];
            }
            return 0xFF;
        }

        // OAM access (0xFE00-0xFE9F)
        uint8_t readOAM(uint16_t address) const;
        void writeOAM(uint16_t address, uint8_t value);

        // Get current LCD mode
        LCDMode getMode() const { return mode_; }

        // Get current scanline
        uint8_t getScanline() const { return registers_.ly; }

        // Check if frame is ready
        bool isFrameReady() const { return frame_ready_; }
        void clearFrameReady() { frame_ready_ = false; }

        // Get frame buffer (160x144 pixels, 4 shades: 0=white, 3=black)
        const std::array<uint8_t, 160 * 144> &getFrameBuffer() const { return frame_buffer_; }

        // LCDC bit helpers
        bool isLCDEnabled() const { return (registers_.lcdc & 0x80) != 0; }
        bool isWindowEnabled() const { return (registers_.lcdc & 0x20) != 0; }
        bool isObjEnabled() const { return (registers_.lcdc & 0x02) != 0; }
        bool isBgWindowEnabled() const { return (registers_.lcdc & 0x01) != 0; }

        // Get tile map base address
        uint16_t getWindowTileMapBase() const { return (registers_.lcdc & 0x40) ? 0x9C00 : 0x9800; }
        uint16_t getBgTileMapBase() const { return (registers_.lcdc & 0x08) ? 0x9C00 : 0x9800; }

        // Get tile data base address (and addressing mode)
        uint16_t getTileDataBase() const { return (registers_.lcdc & 0x10) ? 0x8000 : 0x8800; }
        bool usesSignedTileNumbers() const { return (registers_.lcdc & 0x10) == 0; }

        // Get sprite size
        uint8_t getSpriteHeight() const { return (registers_.lcdc & 0x04) ? 16 : 8; }

    private:
        // Mode transition and timing
        bool updateMode();
        void incrementScanline();
        void checkLYCInterrupt();

        // Rendering functions
        void renderScanline();
        void renderBackground(uint8_t ly);
        void renderWindow(uint8_t ly);
        void renderSprites(uint8_t ly);

        // Palette conversion (2-bit color to 0-3 shade)
        uint8_t applyPalette(uint8_t color, uint8_t palette) const;

        // Get pixel from tile
        uint8_t getTilePixel(uint16_t tile_address, uint8_t x, uint8_t y) const;

        // State
        PPURegisters registers_;
        LCDMode mode_;
        uint32_t mode_dots_; // Dots elapsed in current mode
        bool frame_ready_;

        // VRAM (8KB: 0x8000-0x9FFF)
        std::array<uint8_t, 0x2000> vram_;

        // OAM (Object Attribute Memory, 160 bytes: 40 sprites * 4 bytes)
        std::array<Sprite, 40> oam_;

        // Frame buffer (160x144 pixels, 4 shades)
        std::array<uint8_t, 160 * 144> frame_buffer_;

        // Scanline buffer for sprite priority
        std::array<uint8_t, 160> scanline_buffer_;
        std::array<bool, 160> scanline_priority_; // True if BG has priority

        // Interrupt callback
        InterruptCallback interrupt_callback_;
    };

} // namespace GBZ80
