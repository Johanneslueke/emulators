#include "../catch2/catch_amalgamated.hpp"
#include "../../src/gbz80/GBPPU.hpp"
#include <cstring>

using namespace GBZ80;

TEST_CASE("PPU - Initialization and Reset", "[gbz80][ppu]")
{
    GBPPU ppu;

    SECTION("Initial state")
    {
        REQUIRE(ppu.getScanline() == 0);
        REQUIRE(ppu.getMode() == LCDMode::OAMSearch);
        REQUIRE(!ppu.isFrameReady());
    }

    SECTION("Reset state")
    {
        ppu.step(1000);
        ppu.reset();
        REQUIRE(ppu.getScanline() == 0);
        REQUIRE(ppu.getMode() == LCDMode::OAMSearch);
    }
}

TEST_CASE("PPU - Register Access", "[gbz80][ppu]")
{
    GBPPU ppu;

    SECTION("LCDC register (0xFF40)")
    {
        ppu.writeRegister(0xFF40, 0x91);
        REQUIRE(ppu.readRegister(0xFF40) == 0x91);
        REQUIRE(ppu.isLCDEnabled());
    }

    SECTION("STAT register (0xFF41)")
    {
        ppu.writeRegister(0xFF41, 0x78);
        uint8_t stat = ppu.readRegister(0xFF41);
        REQUIRE((stat & 0x78) == 0x78); // Bits 6-3 writable
        REQUIRE((stat & 0x80) != 0);    // Bit 7 always set
    }

    SECTION("Scroll registers")
    {
        ppu.writeRegister(0xFF42, 0x12); // SCY
        ppu.writeRegister(0xFF43, 0x34); // SCX
        REQUIRE(ppu.readRegister(0xFF42) == 0x12);
        REQUIRE(ppu.readRegister(0xFF43) == 0x34);
    }

    SECTION("LY register is read-only")
    {
        ppu.writeRegister(0xFF44, 0xFF);
        REQUIRE(ppu.readRegister(0xFF44) == 0); // Still 0, writes ignored
    }

    SECTION("LYC register")
    {
        ppu.writeRegister(0xFF45, 0x42);
        REQUIRE(ppu.readRegister(0xFF45) == 0x42);
    }

    SECTION("Palette registers")
    {
        ppu.writeRegister(0xFF47, 0xE4); // BGP
        ppu.writeRegister(0xFF48, 0xD2); // OBP0
        ppu.writeRegister(0xFF49, 0xC1); // OBP1
        REQUIRE(ppu.readRegister(0xFF47) == 0xE4);
        REQUIRE(ppu.readRegister(0xFF48) == 0xD2);
        REQUIRE(ppu.readRegister(0xFF49) == 0xC1);
    }

    SECTION("Window position registers")
    {
        ppu.writeRegister(0xFF4A, 0x50); // WY
        ppu.writeRegister(0xFF4B, 0x60); // WX
        REQUIRE(ppu.readRegister(0xFF4A) == 0x50);
        REQUIRE(ppu.readRegister(0xFF4B) == 0x60);
    }
}

TEST_CASE("PPU - LCD Mode Transitions", "[gbz80][ppu]")
{
    GBPPU ppu;

    SECTION("Mode 2 (OAM Search) to Mode 3 (Pixel Transfer)")
    {
        REQUIRE(ppu.getMode() == LCDMode::OAMSearch);
        ppu.step(80); // OAM search takes 80 dots
        REQUIRE(ppu.getMode() == LCDMode::PixelTransfer);
    }

    SECTION("Mode 3 (Pixel Transfer) to Mode 0 (HBlank)")
    {
        ppu.step(80); // OAM search
        REQUIRE(ppu.getMode() == LCDMode::PixelTransfer);
        ppu.step(172); // Pixel transfer takes 172 dots
        REQUIRE(ppu.getMode() == LCDMode::HBlank);
    }

    SECTION("Complete scanline cycle")
    {
        REQUIRE(ppu.getScanline() == 0);
        ppu.step(456); // Full scanline: 80 + 172 + 204 = 456 dots
        REQUIRE(ppu.getScanline() == 1);
        REQUIRE(ppu.getMode() == LCDMode::OAMSearch);
    }

    SECTION("Transition to VBlank after line 143")
    {
        // Fast-forward to line 143
        for (int i = 0; i < 144; i++)
        {
            ppu.step(456);
        }
        REQUIRE(ppu.getScanline() == 144);
        REQUIRE(ppu.getMode() == LCDMode::VBlank);
        REQUIRE(ppu.isFrameReady());
    }

    SECTION("VBlank duration")
    {
        // Get to VBlank
        ppu.step(456 * 144);
        REQUIRE(ppu.getMode() == LCDMode::VBlank);

        // VBlank lasts 10 scanlines (144-153)
        for (int i = 0; i < 10; i++)
        {
            REQUIRE(ppu.getMode() == LCDMode::VBlank);
            ppu.step(456);
        }

        // After line 153, back to line 0 and mode 2
        REQUIRE(ppu.getScanline() == 0);
        REQUIRE(ppu.getMode() == LCDMode::OAMSearch);
    }
}

TEST_CASE("PPU - VRAM Access", "[gbz80][ppu]")
{
    GBPPU ppu;

    SECTION("VRAM read/write during HBlank")
    {
        ppu.step(252); // Get to HBlank (80 + 172 = 252)
        REQUIRE(ppu.getMode() == LCDMode::HBlank);

        ppu.writeVRAM(0x8000, 0xAB);
        REQUIRE(ppu.readVRAM(0x8000) == 0xAB);

        ppu.writeVRAM(0x9FFF, 0xCD);
        REQUIRE(ppu.readVRAM(0x9FFF) == 0xCD);
    }

    SECTION("VRAM inaccessible during pixel transfer")
    {
        ppu.step(80); // Get to pixel transfer
        REQUIRE(ppu.getMode() == LCDMode::PixelTransfer);

        ppu.writeVRAM(0x8000, 0xAB);
        REQUIRE(ppu.readVRAM(0x8000) == 0xFF); // Returns 0xFF when blocked
    }

    SECTION("VRAM accessible during OAM search")
    {
        REQUIRE(ppu.getMode() == LCDMode::OAMSearch);
        ppu.writeVRAM(0x8000, 0x12);
        REQUIRE(ppu.readVRAM(0x8000) == 0x12);
    }

    SECTION("VRAM accessible during VBlank")
    {
        ppu.step(456 * 144); // Get to VBlank
        REQUIRE(ppu.getMode() == LCDMode::VBlank);

        ppu.writeVRAM(0x8500, 0x99);
        REQUIRE(ppu.readVRAM(0x8500) == 0x99);
    }
}

TEST_CASE("PPU - OAM Access", "[gbz80][ppu]")
{
    GBPPU ppu;

    SECTION("OAM read/write during HBlank")
    {
        ppu.step(252); // Get to HBlank
        REQUIRE(ppu.getMode() == LCDMode::HBlank);

        ppu.writeOAM(0xFE00, 0x10); // Sprite 0, Y position
        ppu.writeOAM(0xFE01, 0x20); // Sprite 0, X position
        ppu.writeOAM(0xFE02, 0x30); // Sprite 0, Tile number
        ppu.writeOAM(0xFE03, 0x40); // Sprite 0, Flags

        REQUIRE(ppu.readOAM(0xFE00) == 0x10);
        REQUIRE(ppu.readOAM(0xFE01) == 0x20);
        REQUIRE(ppu.readOAM(0xFE02) == 0x30);
        REQUIRE(ppu.readOAM(0xFE03) == 0x40);
    }

    SECTION("OAM inaccessible during OAM search")
    {
        REQUIRE(ppu.getMode() == LCDMode::OAMSearch);
        ppu.writeOAM(0xFE00, 0xAB);
        REQUIRE(ppu.readOAM(0xFE00) == 0xFF); // Blocked
    }

    SECTION("OAM inaccessible during pixel transfer")
    {
        ppu.step(80); // Get to pixel transfer
        REQUIRE(ppu.getMode() == LCDMode::PixelTransfer);
        ppu.writeOAM(0xFE00, 0xAB);
        REQUIRE(ppu.readOAM(0xFE00) == 0xFF); // Blocked
    }

    SECTION("OAM accessible during VBlank")
    {
        ppu.step(456 * 144); // Get to VBlank
        REQUIRE(ppu.getMode() == LCDMode::VBlank);

        ppu.writeOAM(0xFE10, 0x77);
        REQUIRE(ppu.readOAM(0xFE10) == 0x77);
    }
}

TEST_CASE("PPU - LCDC Bit Helpers", "[gbz80][ppu]")
{
    GBPPU ppu;

    SECTION("LCD enable")
    {
        ppu.writeRegister(0xFF40, 0x80);
        REQUIRE(ppu.isLCDEnabled());

        ppu.writeRegister(0xFF40, 0x00);
        REQUIRE(!ppu.isLCDEnabled());
    }

    SECTION("Window enable")
    {
        ppu.writeRegister(0xFF40, 0x20);
        REQUIRE(ppu.isWindowEnabled());
    }

    SECTION("Sprite enable")
    {
        ppu.writeRegister(0xFF40, 0x02);
        REQUIRE(ppu.isObjEnabled());
    }

    SECTION("BG/Window enable")
    {
        ppu.writeRegister(0xFF40, 0x01);
        REQUIRE(ppu.isBgWindowEnabled());
    }

    SECTION("Tile map base addresses")
    {
        ppu.writeRegister(0xFF40, 0x00);
        REQUIRE(ppu.getBgTileMapBase() == 0x9800);
        REQUIRE(ppu.getWindowTileMapBase() == 0x9800);

        ppu.writeRegister(0xFF40, 0x08); // Bit 3 = BG tile map
        REQUIRE(ppu.getBgTileMapBase() == 0x9C00);

        ppu.writeRegister(0xFF40, 0x40); // Bit 6 = Window tile map
        REQUIRE(ppu.getWindowTileMapBase() == 0x9C00);
    }

    SECTION("Tile data base address")
    {
        ppu.writeRegister(0xFF40, 0x00);
        REQUIRE(ppu.getTileDataBase() == 0x8800);
        REQUIRE(ppu.usesSignedTileNumbers());

        ppu.writeRegister(0xFF40, 0x10); // Bit 4 = Tile data
        REQUIRE(ppu.getTileDataBase() == 0x8000);
        REQUIRE(!ppu.usesSignedTileNumbers());
    }

    SECTION("Sprite height")
    {
        ppu.writeRegister(0xFF40, 0x00);
        REQUIRE(ppu.getSpriteHeight() == 8);

        ppu.writeRegister(0xFF40, 0x04); // Bit 2 = Sprite size
        REQUIRE(ppu.getSpriteHeight() == 16);
    }
}

TEST_CASE("PPU - Frame Rendering", "[gbz80][ppu]")
{
    GBPPU ppu;

    SECTION("Frame ready flag")
    {
        REQUIRE(!ppu.isFrameReady());

        // Render full frame (144 visible lines)
        ppu.step(456 * 144);
        REQUIRE(ppu.isFrameReady());

        ppu.clearFrameReady();
        REQUIRE(!ppu.isFrameReady());
    }

    SECTION("Frame buffer dimensions")
    {
        const auto &fb = ppu.getFrameBuffer();
        REQUIRE(fb.size() == 160 * 144);
    }

    SECTION("Background rendering with tile data")
    {
        // Enable LCD and BG
        ppu.writeRegister(0xFF40, 0x91); // LCD on, BG on, 0x8000 addressing

        // Create a simple tile pattern (all white - color 0)
        for (uint16_t i = 0; i < 16; i++)
        {
            ppu.writeVRAM(0x8000 + i, 0x00);
        }

        // Fill tile map with tile 0
        for (uint16_t i = 0x9800; i < 0x9800 + 32 * 32; i++)
        {
            ppu.writeVRAM(i, 0x00);
        }

        // Set palette (default 0xFC = 11 11 11 00)
        ppu.writeRegister(0xFF47, 0xE4); // 11 10 01 00 (standard palette)

        // Render first line
        ppu.step(456);

        const auto &fb = ppu.getFrameBuffer();
        // First line should be rendered (all pixels with color based on tile)
        REQUIRE(fb[0] <= 3); // Valid shade (0-3)
    }
}

TEST_CASE("PPU - LCD Disable Behavior", "[gbz80][ppu]")
{
    GBPPU ppu;

    SECTION("Disabling LCD resets state")
    {
        ppu.step(1000); // Advance PPU state

        ppu.writeRegister(0xFF40, 0x00); // Disable LCD
        REQUIRE(!ppu.isLCDEnabled());
        REQUIRE(ppu.getScanline() == 0);
        REQUIRE(ppu.getMode() == LCDMode::HBlank);
    }

    SECTION("PPU does not advance when LCD disabled")
    {
        ppu.writeRegister(0xFF40, 0x00); // Disable LCD
        ppu.step(10000);
        REQUIRE(ppu.getScanline() == 0);
        REQUIRE(ppu.getMode() == LCDMode::HBlank);
    }
}

TEST_CASE("PPU - LYC Coincidence", "[gbz80][ppu]")
{
    GBPPU ppu;

    SECTION("LYC=LY sets coincidence flag")
    {
        ppu.writeRegister(0xFF45, 0); // LYC = 0
        ppu.step(456);                // Complete line 0

        // At start of line 1, check if flag was set during line 0
        uint8_t stat = ppu.readRegister(0xFF41);
        // Note: Flag should be clear now since LY=1 and LYC=0

        ppu.writeRegister(0xFF45, 1); // LYC = 1
        uint8_t stat2 = ppu.readRegister(0xFF41);
        REQUIRE((stat2 & 0x04) != 0); // Coincidence flag set
    }

    SECTION("LYC!=LY clears coincidence flag")
    {
        ppu.writeRegister(0xFF45, 100); // LYC = 100
        uint8_t stat = ppu.readRegister(0xFF41);
        REQUIRE((stat & 0x04) == 0); // Coincidence flag clear
    }
}

TEST_CASE("PPU - Timing Accuracy", "[gbz80][ppu]")
{
    GBPPU ppu;

    SECTION("Full frame timing")
    {
        // One frame = 154 scanlines * 456 dots = 70224 dots
        ppu.step(70224);
        REQUIRE(ppu.getScanline() == 0);
        REQUIRE(ppu.getMode() == LCDMode::OAMSearch);
    }

    SECTION("OAM Search duration")
    {
        REQUIRE(ppu.getMode() == LCDMode::OAMSearch);
        ppu.step(79);
        REQUIRE(ppu.getMode() == LCDMode::OAMSearch);
        ppu.step(1);
        REQUIRE(ppu.getMode() == LCDMode::PixelTransfer);
    }

    SECTION("Pixel Transfer duration")
    {
        ppu.step(80);
        REQUIRE(ppu.getMode() == LCDMode::PixelTransfer);
        ppu.step(171);
        REQUIRE(ppu.getMode() == LCDMode::PixelTransfer);
        ppu.step(1);
        REQUIRE(ppu.getMode() == LCDMode::HBlank);
    }

    SECTION("HBlank duration")
    {
        ppu.step(252); // OAM + Pixel Transfer
        REQUIRE(ppu.getMode() == LCDMode::HBlank);
        ppu.step(203);
        REQUIRE(ppu.getMode() == LCDMode::HBlank);
        REQUIRE(ppu.getScanline() == 0);
        ppu.step(1);
        REQUIRE(ppu.getScanline() == 1);
        REQUIRE(ppu.getMode() == LCDMode::OAMSearch);
    }
}
