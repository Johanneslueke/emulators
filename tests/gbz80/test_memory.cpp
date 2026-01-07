#include "../catch2/catch_amalgamated.hpp"
#include "../../src/gbz80/Memory.hpp"
#include <vector>

TEST_CASE("GBMemory - Basic Read/Write", "[gbmemory]")
{
    GBMemory memory;

    SECTION("WRAM Bank 0 read/write")
    {
        memory.write(0xC000, 0x42);
        REQUIRE(memory.read(0xC000) == 0x42);

        memory.write(0xCFFF, 0xAB);
        REQUIRE(memory.read(0xCFFF) == 0xAB);
    }

    SECTION("WRAM Bank 1 read/write")
    {
        memory.write(0xD000, 0x12);
        REQUIRE(memory.read(0xD000) == 0x12);

        memory.write(0xDFFF, 0x34);
        REQUIRE(memory.read(0xDFFF) == 0x34);
    }

    SECTION("HRAM read/write")
    {
        memory.write(0xFF80, 0x55);
        REQUIRE(memory.read(0xFF80) == 0x55);

        memory.write(0xFFFE, 0x66);
        REQUIRE(memory.read(0xFFFE) == 0x66);
    }

    SECTION("IE register")
    {
        memory.write(0xFFFF, 0x1F);
        REQUIRE(memory.read(0xFFFF) == 0x1F);
    }
}

TEST_CASE("GBMemory - 16-bit Read/Write", "[gbmemory]")
{
    GBMemory memory;

    SECTION("Little-endian 16-bit write/read")
    {
        memory.write16(0xC000, 0x1234);
        REQUIRE(memory.read(0xC000) == 0x34); // Low byte
        REQUIRE(memory.read(0xC001) == 0x12); // High byte
        REQUIRE(memory.read16(0xC000) == 0x1234);
    }

    SECTION("16-bit across memory regions")
    {
        memory.write16(0xCFFF, 0xABCD);
        REQUIRE(memory.read(0xCFFF) == 0xCD);
        REQUIRE(memory.read(0xD000) == 0xAB); // Crosses into WRAM Bank 1
        REQUIRE(memory.read16(0xCFFF) == 0xABCD);
    }
}

TEST_CASE("GBMemory - Echo RAM", "[gbmemory]")
{
    GBMemory memory;

    SECTION("Echo RAM mirrors WRAM")
    {
        memory.write(0xC100, 0x42);
        REQUIRE(memory.read(0xE100) == 0x42);

        memory.write(0xE200, 0x55);
        REQUIRE(memory.read(0xC200) == 0x55);
    }

    SECTION("Echo RAM boundaries")
    {
        memory.write(0xC000, 0x11);
        REQUIRE(memory.read(0xE000) == 0x11);

        memory.write(0xDDFF, 0x22);
        REQUIRE(memory.read(0xFDFF) == 0x22);
    }
}

TEST_CASE("GBMemory - OAM", "[gbmemory]")
{
    GBMemory memory;

    SECTION("OAM read/write")
    {
        memory.write(0xFE00, 0x10);
        REQUIRE(memory.read(0xFE00) == 0x10);

        memory.write(0xFE9F, 0x20);
        REQUIRE(memory.read(0xFE9F) == 0x20);
    }

    SECTION("OAM direct access")
    {
        uint8_t *oam = memory.getOAM();
        oam[0] = 0x42;
        REQUIRE(memory.read(0xFE00) == 0x42);
    }
}

TEST_CASE("GBMemory - ROM Loading", "[gbmemory]")
{
    GBMemory memory;

    SECTION("Basic ROM load and read")
    {
        std::vector<uint8_t> rom(32 * 1024, 0);
        rom[0] = 0x00;      // NOP
        rom[0x100] = 0xC3;  // JP
        rom[0x0147] = 0x00; // No MBC
        rom[0x0149] = 0x00; // No RAM

        memory.loadROM(rom);

        REQUIRE(memory.read(0x0000) == 0x00);
        REQUIRE(memory.read(0x0100) == 0xC3);
        REQUIRE(memory.getROMSize() == 32 * 1024);
        REQUIRE(memory.getMBCType() == MBCType::NONE);
    }

    SECTION("ROM bank reading")
    {
        std::vector<uint8_t> rom(64 * 1024, 0);
        rom[0] = 0x11;      // Bank 0
        rom[0x4000] = 0x22; // Bank 1
        rom[0x0147] = 0x01; // MBC1
        rom[0x0149] = 0x00;

        memory.loadROM(rom);
        memory.setBootROMEnabled(false); // Disable boot ROM to read actual ROM

        REQUIRE(memory.read(0x0000) == 0x11);
        REQUIRE(memory.read(0x4000) == 0x22);
        REQUIRE(memory.getMBCType() == MBCType::MBC1);
    }
}

TEST_CASE("GBMemory - ROM Banking", "[gbmemory]")
{
    GBMemory memory;
    std::vector<uint8_t> rom(128 * 1024, 0);

    // Fill each 16KB bank with its bank number
    for (size_t bank = 0; bank < 8; ++bank)
    {
        for (size_t i = 0; i < 16 * 1024; ++i)
        {
            rom[bank * 16 * 1024 + i] = static_cast<uint8_t>(bank);
        }
    }

    rom[0x0147] = 0x01; // MBC1
    rom[0x0149] = 0x00;

    memory.loadROM(rom);

    SECTION("Bank 0 always accessible")
    {
        REQUIRE(memory.read(0x0000) == 0);
        REQUIRE(memory.read(0x3FFF) == 0);
    }

    SECTION("Bank switching")
    {
        memory.setROMBank(1);
        REQUIRE(memory.read(0x4000) == 1);
        REQUIRE(memory.getCurrentROMBank() == 1);

        memory.setROMBank(2);
        REQUIRE(memory.read(0x4000) == 2);
        REQUIRE(memory.getCurrentROMBank() == 2);

        memory.setROMBank(7);
        REQUIRE(memory.read(0x4000) == 7);
        REQUIRE(memory.getCurrentROMBank() == 7);
    }

    SECTION("Bank switching via write to 0x2000-0x3FFF")
    {
        memory.write(0x2000, 0x03);
        REQUIRE(memory.getCurrentROMBank() == 3);
        REQUIRE(memory.read(0x4000) == 3);

        memory.write(0x2000, 0x05);
        REQUIRE(memory.getCurrentROMBank() == 5);
        REQUIRE(memory.read(0x4000) == 5);
    }
}

TEST_CASE("GBMemory - External RAM", "[gbmemory]")
{
    GBMemory memory;
    std::vector<uint8_t> rom(32 * 1024, 0);
    rom[0x0147] = 0x01; // MBC1
    rom[0x0149] = 0x03; // 32KB RAM

    memory.loadROM(rom);

    SECTION("RAM disabled by default")
    {
        memory.write(0xA000, 0x42);
        REQUIRE(memory.read(0xA000) == 0xFF); // Returns FF when disabled
    }

    SECTION("RAM enable via write to 0x0000-0x1FFF")
    {
        memory.write(0x0000, 0x0A); // Enable RAM
        REQUIRE(memory.isRAMEnabled() == true);

        memory.write(0xA000, 0x42);
        REQUIRE(memory.read(0xA000) == 0x42);

        memory.write(0x0000, 0x00); // Disable RAM
        REQUIRE(memory.isRAMEnabled() == false);
        REQUIRE(memory.read(0xA000) == 0xFF);
    }

    SECTION("RAM banking")
    {
        memory.setRAMEnabled(true);

        memory.write(0xA000, 0x11);
        REQUIRE(memory.read(0xA000) == 0x11);

        memory.setRAMBank(1);
        memory.write(0xA000, 0x22);
        REQUIRE(memory.read(0xA000) == 0x22);

        memory.setRAMBank(0);
        REQUIRE(memory.read(0xA000) == 0x11);
    }
}

TEST_CASE("GBMemory - VRAM", "[gbmemory]")
{
    GBMemory memory;

    SECTION("VRAM Bank 0")
    {
        memory.write(0x8000, 0x12);
        REQUIRE(memory.read(0x8000) == 0x12);

        memory.write(0x9FFF, 0x34);
        REQUIRE(memory.read(0x9FFF) == 0x34);
    }

    SECTION("VRAM Banking (GBC)")
    {
        memory.setVRAMBank(0);
        memory.write(0x8000, 0xAA);

        memory.setVRAMBank(1);
        memory.write(0x8000, 0xBB);

        REQUIRE(memory.getCurrentVRAMBank() == 1);
        REQUIRE(memory.read(0x8000) == 0xBB);

        memory.setVRAMBank(0);
        REQUIRE(memory.read(0x8000) == 0xAA);
    }

    SECTION("VRAM direct access")
    {
        uint8_t *vram = memory.getVRAM();
        vram[0] = 0x55;
        REQUIRE(memory.read(0x8000) == 0x55);
    }
}

TEST_CASE("GBMemory - WRAM Banking (GBC)", "[gbmemory]")
{
    GBMemory memory;

    SECTION("WRAM Bank 0 always accessible")
    {
        memory.write(0xC000, 0x11);
        REQUIRE(memory.read(0xC000) == 0x11);
    }

    SECTION("WRAM Bank switching (1-7)")
    {
        // Bank 1 (default)
        memory.write(0xD000, 0x01);
        REQUIRE(memory.read(0xD000) == 0x01);

        // Switch to bank 2
        memory.setWRAMBank(2);
        memory.write(0xD000, 0x02);
        REQUIRE(memory.read(0xD000) == 0x02);
        REQUIRE(memory.getCurrentWRAMBank() == 2);

        // Switch back to bank 1
        memory.setWRAMBank(1);
        REQUIRE(memory.read(0xD000) == 0x01);

        // Bank 7
        memory.setWRAMBank(7);
        memory.write(0xD000, 0x07);
        REQUIRE(memory.read(0xD000) == 0x07);
        REQUIRE(memory.getCurrentWRAMBank() == 7);
    }
}

TEST_CASE("GBMemory - OAM DMA", "[gbmemory]")
{
    GBMemory memory;

    SECTION("DMA transfer from WRAM to OAM")
    {
        // Fill source with test data
        for (uint16_t i = 0; i < 160; ++i)
        {
            memory.write(0xC000 + i, static_cast<uint8_t>(i));
        }

        // Trigger DMA from 0xC000
        memory.performOAMDMA(0xC0);

        // Verify OAM contains the data
        for (uint16_t i = 0; i < 160; ++i)
        {
            REQUIRE(memory.read(0xFE00 + i) == static_cast<uint8_t>(i));
        }
    }

    SECTION("DMA via register write")
    {
        for (uint16_t i = 0; i < 160; ++i)
        {
            memory.write(0xD000 + i, static_cast<uint8_t>(i + 100));
        }

        // Write to DMA register (0xFF46)
        memory.write(0xFF46, 0xD0);

        for (uint16_t i = 0; i < 160; ++i)
        {
            REQUIRE(memory.read(0xFE00 + i) == static_cast<uint8_t>(i + 100));
        }
    }
}

TEST_CASE("GBMemory - Boot ROM", "[gbmemory]")
{
    GBMemory memory;

    SECTION("Boot ROM disabled via register write")
    {
        std::vector<uint8_t> rom(32 * 1024, 0);
        rom[0x0000] = 0x42;
        rom[0x0147] = 0x00;
        rom[0x0149] = 0x00;

        memory.loadROM(rom);

        REQUIRE(memory.isBootROMEnabled() == true);

        // Boot ROM active - reads 0x00 by default
        REQUIRE(memory.read(0x0000) == 0x00);

        // Disable boot ROM via 0xFF50
        memory.write(0xFF50, 0x01);

        REQUIRE(memory.isBootROMEnabled() == false);
        REQUIRE(memory.read(0x0000) == 0x42);
    }
}

TEST_CASE("GBMemory - Copy Operations", "[gbmemory]")
{
    GBMemory memory1;
    memory1.write(0xC000, 0x42);
    memory1.write(0xD000, 0x55);
    memory1.setROMBank(3);

    SECTION("Copy constructor")
    {
        GBMemory memory2(memory1);
        REQUIRE(memory2.read(0xC000) == 0x42);
        REQUIRE(memory2.read(0xD000) == 0x55);
        REQUIRE(memory2.getCurrentROMBank() == 3);
    }

    SECTION("Copy assignment")
    {
        GBMemory memory2;
        memory2 = memory1;
        REQUIRE(memory2.read(0xC000) == 0x42);
        REQUIRE(memory2.read(0xD000) == 0x55);
        REQUIRE(memory2.getCurrentROMBank() == 3);
    }
}
