#include "GBPPU.hpp"
#include <algorithm>
#include <cstring>
#include <iostream>
#include <cstdlib>
#include <string>

namespace GBZ80
{

    // Debug flag for verbose PPU logging
    static bool ppu_debug_enabled = []()
    {
        const char *env = std::getenv("GBEMU_PPU_DEBUG");
        return env && (std::string(env) == "1" || std::string(env) == "true");
    }();

    // PPU timing constants (in dots)
    constexpr uint32_t DOTS_PER_SCANLINE = 456;
    constexpr uint32_t DOTS_OAM_SEARCH = 80;
    constexpr uint32_t DOTS_PIXEL_TRANSFER = 172;
    constexpr uint32_t DOTS_HBLANK = 204;
    constexpr uint32_t SCANLINES_VISIBLE = 144;
    constexpr uint32_t SCANLINES_VBLANK = 10;
    constexpr uint32_t SCANLINES_TOTAL = 154;

    GBPPU::GBPPU()
        : registers_(),
          mode_(LCDMode::OAMSearch),
          mode_dots_(0),
          frame_ready_(false),
          vram_(),
          oam_(),
          frame_buffer_(),
          scanline_buffer_(),
          scanline_priority_()
    {
        reset();
    }

    void GBPPU::reset()
    {
        registers_ = PPURegisters();
        mode_ = LCDMode::OAMSearch;
        mode_dots_ = 0;
        frame_ready_ = false;

        vram_.fill(0);

        for (auto &sprite : oam_)
        {
            sprite = Sprite();
        }

        frame_buffer_.fill(0);
        scanline_buffer_.fill(0);
        scanline_priority_.fill(false);
    }

    void GBPPU::step(uint32_t cycles)
    {
        if (!isLCDEnabled())
        {
            // LCD is disabled, stay in mode 0 with LY=0
            registers_.ly = 0;
            mode_ = LCDMode::HBlank;
            return;
        }

        mode_dots_ += cycles;

        // Handle mode transitions (loop to process all accumulated dots)
        while (mode_dots_ > 0)
        {
            if (!updateMode())
            {
                break; // No transition occurred, wait for more dots
            }
        }
    }

    bool GBPPU::updateMode()
    {
        bool transitioned = false;

        switch (mode_)
        {
        case LCDMode::OAMSearch:
            if (mode_dots_ >= DOTS_OAM_SEARCH)
            {
                mode_dots_ -= DOTS_OAM_SEARCH;
                mode_ = LCDMode::PixelTransfer;
                // Update STAT mode bits
                registers_.stat = (registers_.stat & 0xFC) | 0x03;
                transitioned = true;
            }
            break;

        case LCDMode::PixelTransfer:
            if (mode_dots_ >= DOTS_PIXEL_TRANSFER)
            {
                mode_dots_ -= DOTS_PIXEL_TRANSFER;
                mode_ = LCDMode::HBlank;
                // Update STAT mode bits
                registers_.stat = (registers_.stat & 0xFC) | 0x00;

                // Render the current scanline
                renderScanline();

                // Check for Mode 0 (HBlank) interrupt
                if (registers_.stat & 0x08)
                {
                    // TODO: Request interrupt
                }
                transitioned = true;
            }
            break;

        case LCDMode::HBlank:
            if (mode_dots_ >= DOTS_HBLANK)
            {
                mode_dots_ -= DOTS_HBLANK;
                incrementScanline();

                if (registers_.ly >= SCANLINES_VISIBLE)
                {
                    // Enter VBlank
                    mode_ = LCDMode::VBlank;
                    registers_.stat = (registers_.stat & 0xFC) | 0x01;
                    // Don't set frame_ready_ here; wait until frame completes (LY wraps to 0)

                    // Request VBlank interrupt (bit 0 of IF register)
                    if (interrupt_callback_)
                    {
                        interrupt_callback_(0x01); // VBlank interrupt
                    }

                    // Check for Mode 1 (VBlank) STAT interrupt
                    if (registers_.stat & 0x10)
                    {
                        if (interrupt_callback_)
                        {
                            interrupt_callback_(0x02); // STAT interrupt
                        }
                    }
                }
                else
                {
                    // Next scanline, start OAM search
                    mode_ = LCDMode::OAMSearch;
                    registers_.stat = (registers_.stat & 0xFC) | 0x02;

                    // Check for Mode 2 (OAM) interrupt
                    if (registers_.stat & 0x20)
                    {
                        // TODO: Request interrupt
                    }
                }

                checkLYCInterrupt();
                transitioned = true;
            }
            break;

        case LCDMode::VBlank:
            if (mode_dots_ >= DOTS_PER_SCANLINE)
            {
                mode_dots_ -= DOTS_PER_SCANLINE;
                incrementScanline();

                if (registers_.ly == 0)
                {
                    // Start new frame (wrapped from 153 to 0)
                    // Frame is now complete, mark it as ready
                    frame_ready_ = true;

                    mode_ = LCDMode::OAMSearch;
                    registers_.stat = (registers_.stat & 0xFC) | 0x02;

                    // Check for Mode 2 (OAM) interrupt
                    if (registers_.stat & 0x20)
                    {
                        // TODO: Request interrupt
                    }
                }

                checkLYCInterrupt();
                transitioned = true;
            }
            break;
        }

        return transitioned;
    }

    void GBPPU::incrementScanline()
    {
        registers_.ly++;
        if (registers_.ly >= SCANLINES_TOTAL)
        {
            registers_.ly = 0;
        }
    }

    void GBPPU::checkLYCInterrupt()
    {
        // Check if LY == LYC
        if (registers_.ly == registers_.lyc)
        {
            registers_.stat |= 0x04; // Set coincidence flag

            // Check for LYC=LY interrupt
            if (registers_.stat & 0x40)
            {
                // TODO: Request interrupt
            }
        }
        else
        {
            registers_.stat &= ~0x04; // Clear coincidence flag
        }
    }

    void GBPPU::renderScanline()
    {
        uint8_t ly = registers_.ly;

        if (ly >= SCANLINES_VISIBLE)
        {
            return; // Don't render during VBlank
        }

        // Clear scanline buffers
        scanline_buffer_.fill(0);
        scanline_priority_.fill(false);

        // Render layers in order
        if (isBgWindowEnabled())
        {
            renderBackground(ly);
            if (isWindowEnabled())
            {
                renderWindow(ly);
            }
        }

        if (isObjEnabled())
        {
            renderSprites(ly);
        }

        // Copy scanline to frame buffer
        std::memcpy(&frame_buffer_[ly * 160], scanline_buffer_.data(), 160);
    }

    void GBPPU::renderBackground(uint8_t ly)
    {
        uint16_t tile_map_base = getBgTileMapBase();
        uint16_t tile_data_base = getTileDataBase();
        bool signed_mode = usesSignedTileNumbers();

        // Calculate Y position with scrolling
        uint8_t scroll_y = (ly + registers_.scy) & 0xFF;
        uint8_t tile_y = scroll_y / 8;
        uint8_t pixel_y = scroll_y % 8;

        for (uint8_t x = 0; x < 160; x++)
        {
            // Calculate X position with scrolling
            uint8_t scroll_x = (x + registers_.scx) & 0xFF;
            uint8_t tile_x = scroll_x / 8;
            uint8_t pixel_x = scroll_x % 8;

            // Get tile number from tile map
            uint16_t tile_map_addr = tile_map_base + (tile_y * 32) + tile_x;
            uint8_t tile_num = vram_[tile_map_addr - 0x8000];

            // Calculate tile data address
            uint16_t tile_addr;
            if (signed_mode)
            {
                int8_t signed_tile = static_cast<int8_t>(tile_num);
                tile_addr = tile_data_base + ((signed_tile + 128) * 16);
            }
            else
            {
                tile_addr = tile_data_base + (tile_num * 16);
            }

            // Get pixel color (2 bits per pixel)
            uint8_t color = getTilePixel(tile_addr, pixel_x, pixel_y);

            // Apply background palette
            uint8_t shade = applyPalette(color, registers_.bgp);

            scanline_buffer_[x] = shade;
            scanline_priority_[x] = (color != 0); // Non-zero BG colors have priority
        }
    }

    void GBPPU::renderWindow(uint8_t ly)
    {
        // Check if window is visible on this scanline
        if (registers_.wy > ly)
        {
            return; // Window starts below current scanline
        }

        if (registers_.wx >= 167)
        {
            return; // Window is off-screen
        }

        uint16_t tile_map_base = getWindowTileMapBase();
        uint16_t tile_data_base = getTileDataBase();
        bool signed_mode = usesSignedTileNumbers();

        // Calculate Y position relative to window
        uint8_t window_y = ly - registers_.wy;
        uint8_t tile_y = window_y / 8;
        uint8_t pixel_y = window_y % 8;

        // Window X starts at WX-7
        int16_t window_x_start = registers_.wx - 7;

        for (int16_t x = std::max(static_cast<int16_t>(0), window_x_start); x < 160; x++)
        {
            // Calculate X position relative to window
            uint8_t window_x = x - window_x_start;
            uint8_t tile_x = window_x / 8;
            uint8_t pixel_x = window_x % 8;

            // Get tile number from tile map
            uint16_t tile_map_addr = tile_map_base + (tile_y * 32) + tile_x;
            uint8_t tile_num = vram_[tile_map_addr - 0x8000];

            // Calculate tile data address
            uint16_t tile_addr;
            if (signed_mode)
            {
                int8_t signed_tile = static_cast<int8_t>(tile_num);
                tile_addr = tile_data_base + ((signed_tile + 128) * 16);
            }
            else
            {
                tile_addr = tile_data_base + (tile_num * 16);
            }

            // Get pixel color
            uint8_t color = getTilePixel(tile_addr, pixel_x, pixel_y);

            // Apply background palette
            uint8_t shade = applyPalette(color, registers_.bgp);

            scanline_buffer_[x] = shade;
            scanline_priority_[x] = (color != 0);
        }
    }

    void GBPPU::renderSprites(uint8_t ly)
    {
        uint8_t sprite_height = getSpriteHeight();

        // Find up to 10 sprites on this scanline
        std::array<const Sprite *, 10> visible_sprites;
        uint8_t sprite_count = 0;

        for (const auto &sprite : oam_)
        {
            // Check if sprite is on this scanline
            int16_t sprite_y = sprite.y - 16;
            if (ly < sprite_y || ly >= sprite_y + sprite_height)
            {
                continue;
            }

            visible_sprites[sprite_count++] = &sprite;
            if (sprite_count >= 10)
            {
                break; // Max 10 sprites per scanline
            }
        }

        // Render sprites in reverse order (lower X has priority)
        for (int i = sprite_count - 1; i >= 0; i--)
        {
            const Sprite *sprite = visible_sprites[i];
            int16_t sprite_x = sprite->x - 8;
            int16_t sprite_y = sprite->y - 16;

            // Calculate Y position within sprite
            uint8_t sprite_pixel_y = ly - sprite_y;

            // Check for Y flip
            if (sprite->flags & 0x40)
            {
                sprite_pixel_y = (sprite_height - 1) - sprite_pixel_y;
            }

            // Get tile number (for 8x16 sprites, ignore bit 0)
            uint8_t tile_num = (sprite_height == 16) ? (sprite->tile & 0xFE) : sprite->tile;

            // Calculate tile address (sprites always use 0x8000 addressing)
            uint16_t tile_addr = 0x8000 + (tile_num * 16);

            // Render sprite pixels
            for (uint8_t x = 0; x < 8; x++)
            {
                int16_t screen_x = sprite_x + x;

                // Check if pixel is on screen
                if (screen_x < 0 || screen_x >= 160)
                {
                    continue;
                }

                // Check for X flip
                uint8_t sprite_pixel_x = (sprite->flags & 0x20) ? (7 - x) : x;

                // Get pixel color
                uint8_t color = getTilePixel(tile_addr, sprite_pixel_x, sprite_pixel_y);

                // Color 0 is transparent
                if (color == 0)
                {
                    continue;
                }

                // Check priority (bit 7: 0=sprite above BG, 1=sprite behind BG colors 1-3)
                bool bg_priority = (sprite->flags & 0x80) != 0;
                if (bg_priority && scanline_priority_[screen_x])
                {
                    continue; // BG has priority
                }

                // Apply object palette
                uint8_t palette = (sprite->flags & 0x10) ? registers_.obp1 : registers_.obp0;
                uint8_t shade = applyPalette(color, palette);

                scanline_buffer_[screen_x] = shade;
            }
        }
    }

    uint8_t GBPPU::applyPalette(uint8_t color, uint8_t palette) const
    {
        // Extract 2-bit shade from palette based on color (0-3)
        return (palette >> (color * 2)) & 0x03;
    }

    uint8_t GBPPU::getTilePixel(uint16_t tile_address, uint8_t x, uint8_t y) const
    {
        // Each tile is 8x8 pixels, 2 bytes per row (16 bytes total)
        // Each pixel is 2 bits: low bit in byte 0, high bit in byte 1
        uint16_t row_addr = tile_address + (y * 2);
        uint8_t byte0 = vram_[row_addr - 0x8000];
        uint8_t byte1 = vram_[row_addr - 0x8000 + 1];

        // Extract bit for this pixel (bit 7 = pixel 0, bit 0 = pixel 7)
        uint8_t bit_mask = 1 << (7 - x);
        uint8_t low_bit = (byte0 & bit_mask) ? 1 : 0;
        uint8_t high_bit = (byte1 & bit_mask) ? 2 : 0;

        return high_bit | low_bit;
    }

    uint8_t GBPPU::readRegister(uint16_t address) const
    {
        switch (address)
        {
        case 0xFF40:
            return registers_.lcdc;
        case 0xFF41:
            return registers_.stat | 0x80; // Bit 7 always set
        case 0xFF42:
            return registers_.scy;
        case 0xFF43:
            return registers_.scx;
        case 0xFF44:
            return registers_.ly;
        case 0xFF45:
            return registers_.lyc;
        case 0xFF46:
            return registers_.dma;
        case 0xFF47:
            return registers_.bgp;
        case 0xFF48:
            return registers_.obp0;
        case 0xFF49:
            return registers_.obp1;
        case 0xFF4A:
            return registers_.wy;
        case 0xFF4B:
            return registers_.wx;
        default:
            return 0xFF;
        }
    }

    void GBPPU::writeRegister(uint16_t address, uint8_t value)
    {
        switch (address)
        {
        case 0xFF40:
        {
            uint8_t oldLCDC = registers_.lcdc;
            registers_.lcdc = value;

            // Check if LCD enable bit changed
            bool wasEnabled = (oldLCDC & 0x80) != 0;
            bool isNowEnabled = (value & 0x80) != 0;

            if (!isNowEnabled)
            {
                // LCD disabled, reset state
                registers_.ly = 0;
                mode_ = LCDMode::HBlank;
                mode_dots_ = 0;
            }
            else if (!wasEnabled && isNowEnabled)
            {
                // LCD just enabled - start from OAM search mode
                mode_ = LCDMode::OAMSearch;
                registers_.ly = 0;
                mode_dots_ = 0;
            }
        }
        break;
        case 0xFF41:
            // Only bits 6-3 are writable, bits 2-0 are read-only
            registers_.stat = (registers_.stat & 0x07) | (value & 0x78);
            break;
        case 0xFF42:
            registers_.scy = value;
            break;
        case 0xFF43:
            registers_.scx = value;
            break;
        case 0xFF44:
            break; // LY is read-only
        case 0xFF45:
            registers_.lyc = value;
            checkLYCInterrupt();
            break;
        case 0xFF46:
            registers_.dma = value;
            // TODO: Implement OAM DMA transfer
            break;
        case 0xFF47:
            std::cerr << "[GBPPU] BGP palette written: 0x" << std::hex << (int)value << std::dec << std::endl;
            registers_.bgp = value;
            break;
        case 0xFF48:
            registers_.obp0 = value;
            break;
        case 0xFF49:
            registers_.obp1 = value;
            break;
        case 0xFF4A:
            registers_.wy = value;
            break;
        case 0xFF4B:
            registers_.wx = value;
            break;
        }
    }

    uint8_t GBPPU::readVRAM(uint16_t address) const
    {
        if (address < 0x8000 || address > 0x9FFF)
        {
            return 0xFF; // Out of range
        }

        // VRAM is inaccessible during pixel transfer (mode 3)
        if (mode_ == LCDMode::PixelTransfer && isLCDEnabled())
        {
            return 0xFF;
        }

        return vram_[address - 0x8000];
    }

    void GBPPU::writeVRAM(uint16_t address, uint8_t value)
    {
        if (address < 0x8000 || address > 0x9FFF)
        {
            return; // Out of range
        }

        // VRAM is inaccessible during pixel transfer (mode 3)
        // However, tile maps (0x9800-0x9FFF) can be written during mode 3
        // Only block tile data (0x8000-0x97FF) during pixel transfer
        bool is_tile_data = (address >= 0x8000 && address < 0x9800);

        if (is_tile_data && mode_ == LCDMode::PixelTransfer && isLCDEnabled())
        {
            // Log when writes are blocked (debug only)
            static int blocked_writes = 0;
            blocked_writes++;
            if (blocked_writes <= 5 || blocked_writes % 100 == 0)
            {
                std::cerr << "[GBPPU] Warning: Tile data write blocked (#" << blocked_writes
                          << ") addr=0x" << std::hex << address << std::dec << std::endl;
            }
            return;
        }

        vram_[address - 0x8000] = value;

        // Debug: Log VRAM writes when verbose debugging enabled
        if (ppu_debug_enabled)
        {
            static int vram_write_count = 0;
            vram_write_count++;
            if (vram_write_count <= 20 || vram_write_count % 100 == 0)
            {
                std::cout << "[VRAM] Write #" << vram_write_count << " addr=0x" << std::hex
                          << address << " val=0x" << (int)value << std::dec << std::endl;
            }
        }
    }

    uint8_t GBPPU::readOAM(uint16_t address) const
    {
        if (address < 0xFE00 || address > 0xFE9F)
        {
            return 0xFF; // Out of range
        }

        // OAM is inaccessible during OAM search and pixel transfer (modes 2-3)
        if ((mode_ == LCDMode::OAMSearch || mode_ == LCDMode::PixelTransfer) && isLCDEnabled())
        {
            return 0xFF;
        }

        uint16_t offset = address - 0xFE00;
        uint8_t sprite_index = offset / 4;
        uint8_t sprite_byte = offset % 4;

        const Sprite &sprite = oam_[sprite_index];
        switch (sprite_byte)
        {
        case 0:
            return sprite.y;
        case 1:
            return sprite.x;
        case 2:
            return sprite.tile;
        case 3:
            return sprite.flags;
        default:
            return 0xFF;
        }
    }

    void GBPPU::writeOAM(uint16_t address, uint8_t value)
    {
        if (address < 0xFE00 || address > 0xFE9F)
        {
            return; // Out of range
        }

        // OAM is inaccessible during OAM search and pixel transfer (modes 2-3)
        if ((mode_ == LCDMode::OAMSearch || mode_ == LCDMode::PixelTransfer) && isLCDEnabled())
        {
            return;
        }

        uint16_t offset = address - 0xFE00;
        uint8_t sprite_index = offset / 4;
        uint8_t sprite_byte = offset % 4;

        Sprite &sprite = oam_[sprite_index];
        switch (sprite_byte)
        {
        case 0:
            sprite.y = value;
            break;
        case 1:
            sprite.x = value;
            break;
        case 2:
            sprite.tile = value;
            break;
        case 3:
            sprite.flags = value;
            break;
        }
    }

} // namespace GBZ80
