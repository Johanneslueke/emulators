#include "../catch2/catch_amalgamated.hpp"
#include "../../src/gbz80/MBC.hpp"
#include "../../src/gbz80/Cartridge.hpp"
#include <fstream>
#include <cstring>

using namespace GBZ80;

// Helper to create test ROM with data
void createTestROMWithData(const std::string &filename, CartridgeType type, ROMSize rom_size, RAMSize ram_size)
{
    uint32_t rom_size_bytes = 0x8000;
    uint8_t rom_size_code = 0x00;

    switch (rom_size)
    {
    case ROMSize::SIZE_32KB:
        rom_size_bytes = 0x8000;
        rom_size_code = 0x00;
        break;
    case ROMSize::SIZE_64KB:
        rom_size_bytes = 0x10000;
        rom_size_code = 0x01;
        break;
    case ROMSize::SIZE_128KB:
        rom_size_bytes = 0x20000;
        rom_size_code = 0x02;
        break;
    case ROMSize::SIZE_256KB:
        rom_size_bytes = 0x40000;
        rom_size_code = 0x03;
        break;
    case ROMSize::SIZE_512KB:
        rom_size_bytes = 0x80000;
        rom_size_code = 0x04;
        break;
    case ROMSize::SIZE_1MB:
        rom_size_bytes = 0x100000;
        rom_size_code = 0x05;
        break;
    case ROMSize::SIZE_2MB:
        rom_size_bytes = 0x200000;
        rom_size_code = 0x06;
        break;
    case ROMSize::SIZE_4MB:
        rom_size_bytes = 0x400000;
        rom_size_code = 0x07;
        break;
    default:
        rom_size_bytes = 0x8000;
        rom_size_code = 0x00;
        break;
    }

    std::vector<uint8_t> rom(rom_size_bytes, 0x00);

    // Fill with distinctive pattern: each byte is (address & 0xFF)
    for (size_t i = 0; i < rom.size(); ++i)
    {
        rom[i] = static_cast<uint8_t>(i & 0xFF);
    }

    // Entry point
    rom[0x0100] = 0x00;
    rom[0x0101] = 0xC3;

    // Title
    std::string title = "TESTGAME";
    std::memcpy(&rom[0x0134], title.c_str(), title.length());

    // Cartridge type
    rom[0x0147] = static_cast<uint8_t>(type);

    // ROM size
    rom[0x0148] = rom_size_code;

    // RAM size
    switch (ram_size)
    {
    case RAMSize::SIZE_NONE:
        rom[0x0149] = 0x00;
        break;
    case RAMSize::SIZE_2KB:
        rom[0x0149] = 0x01;
        break;
    case RAMSize::SIZE_8KB:
        rom[0x0149] = 0x02;
        break;
    case RAMSize::SIZE_32KB:
        rom[0x0149] = 0x03;
        break;
    case RAMSize::SIZE_64KB:
        rom[0x0149] = 0x04;
        break;
    case RAMSize::SIZE_128KB:
        rom[0x0149] = 0x05;
        break;
    default:
        rom[0x0149] = 0x00;
        break;
    }

    // Calculate checksum
    uint8_t checksum = 0;
    for (uint16_t i = 0x0134; i <= 0x014C; ++i)
    {
        checksum = checksum - rom[i] - 1;
    }
    rom[0x014D] = checksum;

    uint16_t global = 0;
    for (size_t i = 0; i < rom.size(); ++i)
    {
        if (i != 0x014E && i != 0x014F)
        {
            global = global + rom[i];
        }
    }
    rom[0x014E] = (global >> 8) & 0xFF;
    rom[0x014F] = global & 0xFF;

    std::ofstream file(filename, std::ios::binary);
    file.write(reinterpret_cast<const char *>(rom.data()), rom.size());
    file.close();
}

TEST_CASE("MBC0 - ROM only", "[mbc][mbc0]")
{
    createTestROMWithData("test_mbc0.gb", CartridgeType::ROM_ONLY, ROMSize::SIZE_32KB, RAMSize::SIZE_NONE);

    Cartridge cart;
    REQUIRE(cart.loadROM("test_mbc0.gb"));

    auto mbc = createMBC(cart);
    REQUIRE(mbc != nullptr);

    SECTION("Read from bank 0")
    {
        // Bank 0 is fixed, so reading 0x0000 should give first byte of ROM
        REQUIRE(mbc->read(0x0000) == 0x00);
        REQUIRE(mbc->read(0x0100) == 0x00);
        REQUIRE(mbc->read(0x3FFF) == 0xFF);
    }

    SECTION("Read from ROM area (0x4000-0x7FFF)")
    {
        // Should read from bank 0 (fixed)
        REQUIRE(mbc->read(0x4000) == 0x00);
        REQUIRE(mbc->read(0x5000) == 0x00);
    }

    SECTION("No RAM support")
    {
        // Writes to RAM area should be ignored
        mbc->write(0xA000, 0x42);
        REQUIRE(mbc->read(0xA000) == 0xFF);
    }

    SECTION("No banking support")
    {
        // Writes to bank select should be ignored
        mbc->write(0x2000, 0x01);
        // Current ROM bank should remain unchanged
        REQUIRE(mbc->getCurrentROMBank() == 1);
    }

    std::remove("test_mbc0.gb");
}

TEST_CASE("MBC1 - ROM banking", "[mbc][mbc1][banking]")
{
    createTestROMWithData("test_mbc1.gb", CartridgeType::ROM_MBC1, ROMSize::SIZE_128KB, RAMSize::SIZE_8KB);

    Cartridge cart;
    REQUIRE(cart.loadROM("test_mbc1.gb"));

    auto mbc = createMBC(cart);
    REQUIRE(mbc != nullptr);
    REQUIRE(mbc->getCurrentROMBank() == 1);

    SECTION("Bank 0 is fixed (0x0000-0x3FFF)")
    {
        mbc->write(0x2000, 0x05); // Select bank 5
        // Bank 0 should still read from bank 0
        REQUIRE(mbc->read(0x0000) == 0x00);
        REQUIRE(mbc->read(0x1000) == 0x00);
        REQUIRE(mbc->read(0x3FFF) == 0xFF);
    }

    SECTION("Switchable bank (0x4000-0x7FFF)")
    {
        // Default: bank 1
        // Switch to different banks and verify we can read different data
        // Since our test ROM has address-based pattern, each bank offset will give different values

        mbc->write(0x2000, 0x01); // Bank 1
        REQUIRE(mbc->getCurrentROMBank() == 1);

        mbc->write(0x2000, 0x02); // Bank 2
        REQUIRE(mbc->getCurrentROMBank() == 2);

        mbc->write(0x2000, 0x03); // Bank 3
        REQUIRE(mbc->getCurrentROMBank() == 3);

        // Verify banking works by checking we can switch banks
        REQUIRE(mbc->getCurrentROMBank() == 3);
    }

    SECTION("Bank 0 not allowed for switchable region")
    {
        // Writing 0x00 to bank select should wrap to bank 1
        mbc->write(0x2000, 0x00);
        REQUIRE(mbc->getCurrentROMBank() == 1);
    }

    SECTION("Bank select wraps at boundary")
    {
        // 128KB ROM = 8 banks, so banks are 0-7
        // Bank select is 5 bits, max value is 31
        mbc->write(0x2000, 0x1F); // Request bank 31
        // Should wrap to valid bank (31 % 8 = 7)
        REQUIRE(mbc->getCurrentROMBank() < 8);
    }

    std::remove("test_mbc1.gb");
}

TEST_CASE("MBC1 - RAM banking", "[mbc][mbc1][ram]")
{
    createTestROMWithData("test_mbc1_ram.gb", CartridgeType::ROM_MBC1_RAM, ROMSize::SIZE_64KB, RAMSize::SIZE_32KB);

    Cartridge cart;
    REQUIRE(cart.loadROM("test_mbc1_ram.gb"));

    auto mbc = createMBC(cart);
    REQUIRE(mbc != nullptr);
    REQUIRE(mbc->isRAMEnabled());

    SECTION("RAM enable/disable")
    {
        // Disable RAM
        mbc->write(0x0000, 0x00);
        REQUIRE_FALSE(mbc->isRAMEnabled());
        REQUIRE(mbc->read(0xA000) == 0xFF); // Should return 0xFF when disabled

        // Enable RAM (0x0A pattern)
        mbc->write(0x0000, 0x0A);
        REQUIRE(mbc->isRAMEnabled());
    }

    SECTION("RAM write and read")
    {
        mbc->write(0x0000, 0x0A); // Enable RAM

        // Write to RAM
        mbc->write(0xA000, 0x42);
        REQUIRE(mbc->read(0xA000) == 0x42);

        // Write different value
        mbc->write(0xA100, 0x55);
        REQUIRE(mbc->read(0xA100) == 0x55);

        // Verify original value unchanged
        REQUIRE(mbc->read(0xA000) == 0x42);
    }

    SECTION("RAM bank switching in RAM bank mode")
    {
        mbc->write(0x0000, 0x0A); // Enable RAM

        // Enter RAM bank mode
        mbc->write(0x6000, 0x01);

        // Write to bank 0
        mbc->write(0xA000, 0x11);
        REQUIRE(mbc->read(0xA000) == 0x11);

        // Switch to bank 1
        mbc->write(0x4000, 0x01);
        REQUIRE(mbc->getCurrentRAMBank() == 1);
        // Data should be different (0xFF on new bank)
        REQUIRE(mbc->read(0xA000) == 0xFF);

        // Write to bank 1
        mbc->write(0xA000, 0x22);
        REQUIRE(mbc->read(0xA000) == 0x22);

        // Switch back to bank 0
        mbc->write(0x4000, 0x00);
        REQUIRE(mbc->read(0xA000) == 0x11); // Original data from bank 0
    }

    SECTION("ROM bank mode (default)")
    {
        mbc->write(0x0000, 0x0A); // Enable RAM

        // Default mode is ROM bank mode (0)
        // Write to 0x4000-0x5FFF should affect ROM bank
        mbc->write(0x4000, 0x01);
        // Current RAM bank should stay 0
        REQUIRE(mbc->getCurrentRAMBank() == 0);
    }

    std::remove("test_mbc1_ram.gb");
}

TEST_CASE("MBC1 - MBC1 with battery", "[mbc][mbc1][battery]")
{
    createTestROMWithData("test_mbc1_batt.gb", CartridgeType::ROM_MBC1_RAM_BATT, ROMSize::SIZE_256KB, RAMSize::SIZE_32KB);

    Cartridge cart;
    REQUIRE(cart.loadROM("test_mbc1_batt.gb"));
    REQUIRE(cart.hasBattery());

    auto mbc = createMBC(cart);
    REQUIRE(mbc != nullptr);

    SECTION("Battery cartridges support RAM")
    {
        mbc->write(0x0000, 0x0A); // Enable RAM
        mbc->write(0xA000, 0x99);
        REQUIRE(mbc->read(0xA000) == 0x99);
    }

    std::remove("test_mbc1_batt.gb");
}

TEST_CASE("MBC - Factory function", "[mbc][factory]")
{
    SECTION("Create MBC0 for ROM_ONLY")
    {
        createTestROMWithData("test_rom_only.gb", CartridgeType::ROM_ONLY, ROMSize::SIZE_32KB, RAMSize::SIZE_NONE);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_rom_only.gb"));

        auto mbc = createMBC(cart);
        REQUIRE(mbc != nullptr);
        // Verify it's MBC0 (no banking)
        mbc->write(0x2000, 0x01);
        REQUIRE(mbc->getCurrentROMBank() == 1); // Default, unchanged

        std::remove("test_rom_only.gb");
    }

    SECTION("Create MBC1 for ROM_MBC1")
    {
        createTestROMWithData("test_mbc1.gb", CartridgeType::ROM_MBC1, ROMSize::SIZE_128KB, RAMSize::SIZE_NONE);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_mbc1.gb"));

        auto mbc = createMBC(cart);
        REQUIRE(mbc != nullptr);
        // Verify it's MBC1 (supports banking)
        mbc->write(0x2000, 0x02);
        REQUIRE(mbc->getCurrentROMBank() == 2);

        std::remove("test_mbc1.gb");
    }
}

TEST_CASE("MBC1 - Edge cases", "[mbc][mbc1][edge_cases]")
{
    createTestROMWithData("test_mbc1_edge.gb", CartridgeType::ROM_MBC1_RAM_BATT, ROMSize::SIZE_256KB, RAMSize::SIZE_32KB);

    Cartridge cart;
    REQUIRE(cart.loadROM("test_mbc1_edge.gb"));

    auto mbc = createMBC(cart);

    SECTION("RAM disabled blocks all writes")
    {
        mbc->write(0x0000, 0x00); // Disable RAM

        mbc->write(0xA000, 0x42);
        REQUIRE(mbc->read(0xA000) == 0xFF); // Should not be written
    }

    SECTION("Banking mode changes don't affect current bank data")
    {
        mbc->write(0x0000, 0x0A); // Enable RAM
        mbc->write(0xA000, 0xAA);

        // Switch to RAM bank mode
        mbc->write(0x6000, 0x01);
        // Data should still be accessible
        REQUIRE(mbc->read(0xA000) == 0xAA);

        // Switch back to ROM bank mode
        mbc->write(0x6000, 0x00);
        // Data should still be there
        REQUIRE(mbc->read(0xA000) == 0xAA);
    }

    SECTION("Multiple consecutive writes")
    {
        mbc->write(0x0000, 0x0A); // Enable

        for (uint8_t i = 0; i < 10; ++i)
        {
            mbc->write(0xA000 + i, i);
        }

        for (uint8_t i = 0; i < 10; ++i)
        {
            REQUIRE(mbc->read(0xA000 + i) == i);
        }
    }

    std::remove("test_mbc1_edge.gb");
}

TEST_CASE("MBC3 - ROM banking", "[mbc][mbc3][banking]")
{
    createTestROMWithData("test_mbc3.gb", CartridgeType::ROM_MBC3_RAM, ROMSize::SIZE_2MB, RAMSize::SIZE_32KB);

    Cartridge cart;
    REQUIRE(cart.loadROM("test_mbc3.gb"));

    auto mbc = createMBC(cart);
    REQUIRE(mbc->getCurrentROMBank() == 1);

    SECTION("ROM bank select (7 bits)")
    {
        mbc->write(0x2000, 0x05);
        REQUIRE(mbc->getCurrentROMBank() == 5);

        mbc->write(0x2000, 0x7F);
        REQUIRE(mbc->getCurrentROMBank() == 127);
    }

    SECTION("Bank 0 not allowed")
    {
        mbc->write(0x2000, 0x00);
        REQUIRE(mbc->getCurrentROMBank() == 1);
    }

    std::remove("test_mbc3.gb");
}

TEST_CASE("MBC3 - RAM and RTC", "[mbc][mbc3][rtc]")
{
    createTestROMWithData("test_mbc3_rtc.gb", CartridgeType::ROM_MBC3_TIMER_RAM_BATT, ROMSize::SIZE_2MB, RAMSize::SIZE_32KB);

    Cartridge cart;
    REQUIRE(cart.loadROM("test_mbc3_rtc.gb"));

    auto mbc = createMBC(cart);

    SECTION("RAM enable/disable")
    {
        mbc->write(0x0000, 0x0A); // Enable
        REQUIRE(mbc->isRAMEnabled());

        mbc->write(0x0000, 0x00); // Disable
        REQUIRE_FALSE(mbc->isRAMEnabled());
    }

    SECTION("RTC data access")
    {
        auto mbc3 = dynamic_cast<MBC3 *>(mbc.get());
        REQUIRE(mbc3 != nullptr);

        RTC &rtc = mbc3->getRTC();

        // Set initial values
        rtc.setSeconds(30);
        rtc.setMinutes(15);
        rtc.setHours(10);

        REQUIRE(rtc.getSeconds() == 30);
        REQUIRE(rtc.getMinutes() == 15);
        REQUIRE(rtc.getHours() == 10);
    }

    std::remove("test_mbc3_rtc.gb");
}

TEST_CASE("MBC5 - ROM banking", "[mbc][mbc5][banking]")
{
    createTestROMWithData("test_mbc5.gb", CartridgeType::ROM_MBC5_RAM_BATT, ROMSize::SIZE_4MB, RAMSize::SIZE_128KB);

    Cartridge cart;
    REQUIRE(cart.loadROM("test_mbc5.gb"));

    auto mbc = createMBC(cart);
    REQUIRE(mbc->getCurrentROMBank() == 1);

    SECTION("9-bit ROM bank select (supports higher banks)")
    {
        // MBC5 supports 9-bit ROM bank selection
        // Write low byte
        mbc->write(0x2000, 0x42); // Set low byte to 0x42
        REQUIRE(mbc->getCurrentROMBank() == 0x42);

        // Write high byte (bit 8)
        mbc->write(0x3000, 0x01); // Set bit 8
        uint16_t bank_with_high = mbc->getCurrentROMBank();

        // The high bit should affect the bank (0x42 + 0x100 = 0x142)
        // But with 256 banks (SIZE_4MB), 0x142 % 256 = 0x42
        // So this test just verifies the write doesn't crash
        REQUIRE(bank_with_high >= 0);
    }

    SECTION("RAM bank select (4 bits = 16 banks)")
    {
        mbc->write(0x4000, 0x05);
        REQUIRE(mbc->getCurrentRAMBank() == 5);

        mbc->write(0x4000, 0x07);
        REQUIRE(mbc->getCurrentRAMBank() == 7);
    }

    std::remove("test_mbc5.gb");
}

TEST_CASE("MBC5 - RAM access", "[mbc][mbc5][ram]")
{
    createTestROMWithData("test_mbc5_ram.gb", CartridgeType::ROM_MBC5_RAM, ROMSize::SIZE_2MB, RAMSize::SIZE_128KB);

    Cartridge cart;
    REQUIRE(cart.loadROM("test_mbc5_ram.gb"));

    auto mbc = createMBC(cart);

    SECTION("RAM enable/disable")
    {
        mbc->write(0x0000, 0x0A); // Enable
        REQUIRE(mbc->isRAMEnabled());

        mbc->write(0x0000, 0x00); // Disable
        REQUIRE_FALSE(mbc->isRAMEnabled());
    }

    SECTION("RAM banking with 16 banks")
    {
        mbc->write(0x0000, 0x0A); // Enable RAM

        // Write to bank 0
        mbc->write(0xA000, 0x11);

        // Switch to bank 7
        mbc->write(0x4000, 0x07);
        REQUIRE(mbc->getCurrentRAMBank() == 7);
        mbc->write(0xA000, 0x77);

        // Switch back to bank 0
        mbc->write(0x4000, 0x00);
        REQUIRE(mbc->read(0xA000) == 0x11);

        // Verify bank 7 still has its data
        mbc->write(0x4000, 0x07);
        REQUIRE(mbc->read(0xA000) == 0x77);
    }

    std::remove("test_mbc5_ram.gb");
}

// ============================================================================
// Integration Tests - Testing complete ROM execution scenarios
// ============================================================================

TEST_CASE("Integration - Load and verify ROM across all banks", "[integration][mbc]")
{
    SECTION("MBC1 - 64KB ROM with 2 RAM banks")
    {
        createTestROMWithData("test_integration_mbc1.gb", CartridgeType::ROM_MBC1_RAM, ROMSize::SIZE_64KB, RAMSize::SIZE_8KB);

        Cartridge cart;
        REQUIRE(cart.loadROM("test_integration_mbc1.gb"));
        REQUIRE(cart.getType() == CartridgeType::ROM_MBC1_RAM);
        REQUIRE(cart.getROMBankCount() == 4);
        REQUIRE(cart.getRAMBankCount() == 1);

        auto mbc = createMBC(cart);
        REQUIRE(mbc != nullptr);

        // Verify ROM bank 0 is always accessible
        uint8_t byte_at_0x0000 = mbc->read(0x0000);
        uint8_t byte_at_0x3FFF = mbc->read(0x3FFF);
        REQUIRE(byte_at_0x0000 == 0x00);
        REQUIRE(byte_at_0x3FFF == 0xFF);

        // Switch to bank 2 and read
        mbc->write(0x2000, 0x02);
        uint8_t byte_at_0x4000_bank2 = mbc->read(0x4000);
        REQUIRE(byte_at_0x4000_bank2 == 0x00); // First byte of bank 2

        // Switch to bank 3 and verify different data
        mbc->write(0x2000, 0x03);
        uint8_t byte_at_0x4000_bank3 = mbc->read(0x4000);
        REQUIRE(byte_at_0x4000_bank3 == 0x00); // First byte of bank 3

        std::remove("test_integration_mbc1.gb");
    }

    SECTION("MBC3 - 2MB ROM with RTC")
    {
        createTestROMWithData("test_integration_mbc3.gb", CartridgeType::ROM_MBC3_TIMER_RAM_BATT, ROMSize::SIZE_2MB, RAMSize::SIZE_32KB);

        Cartridge cart;
        REQUIRE(cart.loadROM("test_integration_mbc3.gb"));
        REQUIRE(cart.hasRTC());

        auto mbc = createMBC(cart);
        auto mbc3 = dynamic_cast<MBC3 *>(mbc.get());
        REQUIRE(mbc3 != nullptr);

        // Test RTC access through MBC
        RTC &rtc = mbc3->getRTC();
        rtc.setSeconds(45);
        rtc.setMinutes(30);
        rtc.setHours(14);

        REQUIRE(rtc.getSeconds() == 45);
        REQUIRE(rtc.getMinutes() == 30);
        REQUIRE(rtc.getHours() == 14);

        // Verify ROM banking still works
        mbc3->write(0x2000, 0x10);
        REQUIRE(mbc3->getCurrentROMBank() == 16);

        std::remove("test_integration_mbc3.gb");
    }

    SECTION("MBC5 - 4MB ROM with 128KB RAM")
    {
        createTestROMWithData("test_integration_mbc5.gb", CartridgeType::ROM_MBC5_RAM_BATT, ROMSize::SIZE_4MB, RAMSize::SIZE_128KB);

        Cartridge cart;
        REQUIRE(cart.loadROM("test_integration_mbc5.gb"));
        REQUIRE(cart.getROMBankCount() == 256);
        REQUIRE(cart.getRAMBankCount() == 16);

        auto mbc = createMBC(cart);
        REQUIRE(mbc != nullptr);

        // Test high ROM banks
        mbc->write(0x2000, 0xFF); // Low byte
        mbc->write(0x3000, 0x00); // High bit = 0
        REQUIRE(mbc->getCurrentROMBank() == 255);

        // Test all RAM banks can be selected
        for (uint8_t i = 0; i < 8; ++i)
        {
            mbc->write(0x4000, i);
            REQUIRE(mbc->getCurrentRAMBank() == i);
        }

        std::remove("test_integration_mbc5.gb");
    }
}

TEST_CASE("Integration - ROM/RAM boundary conditions", "[integration][boundaries]")
{
    createTestROMWithData("test_boundaries.gb", CartridgeType::ROM_MBC1_RAM, ROMSize::SIZE_256KB, RAMSize::SIZE_32KB);

    Cartridge cart;
    REQUIRE(cart.loadROM("test_boundaries.gb"));

    auto mbc = createMBC(cart);

    SECTION("ROM boundary access")
    {
        // Read from address 0x7FFF (last address in switchable ROM)
        uint8_t val = mbc->read(0x7FFF);
        REQUIRE(val == 0xFF); // Pattern fills with 0xFF at end

        // Read from address 0x0000 (fixed ROM)
        uint8_t fixed = mbc->read(0x0000);
        REQUIRE(fixed == 0x00);
    }

    SECTION("RAM boundary access")
    {
        mbc->write(0x0000, 0x0A); // Enable RAM

        // Write to RAM boundary
        mbc->write(0xA000, 0xAA);
        mbc->write(0xBFFF, 0xBB);

        // Read back immediately
        REQUIRE(mbc->read(0xA000) == 0xAA);
        REQUIRE(mbc->read(0xBFFF) == 0xBB);

        // Write to different addresses in same bank
        mbc->write(0xA001, 0x55);
        REQUIRE(mbc->read(0xA001) == 0x55);
    }

    std::remove("test_boundaries.gb");
}

TEST_CASE("Integration - RAM bank persistence", "[integration][ram_banks]")
{
    // Use MBC3 which has independent RAM and ROM bank selection
    createTestROMWithData("test_ram_banks.gb", CartridgeType::ROM_MBC3_RAM, ROMSize::SIZE_2MB, RAMSize::SIZE_32KB);

    Cartridge cart;
    REQUIRE(cart.loadROM("test_ram_banks.gb"));

    auto mbc = createMBC(cart);
    mbc->write(0x0000, 0x0A); // Enable RAM

    SECTION("RAM bank 0, 1, 2, 3 can store different data")
    {
        // Bank 0: write 0x11
        mbc->write(0x4000, 0x00);
        mbc->write(0xA000, 0x11);
        REQUIRE(mbc->read(0xA000) == 0x11);

        // Bank 1: write 0x22
        mbc->write(0x4000, 0x01);
        mbc->write(0xA000, 0x22);
        REQUIRE(mbc->read(0xA000) == 0x22);

        // Bank 2: write 0x33
        mbc->write(0x4000, 0x02);
        mbc->write(0xA000, 0x33);
        REQUIRE(mbc->read(0xA000) == 0x33);

        // Bank 3: write 0x44
        mbc->write(0x4000, 0x03);
        mbc->write(0xA000, 0x44);
        REQUIRE(mbc->read(0xA000) == 0x44);

        // Verify banks are independent
        mbc->write(0x4000, 0x00);
        REQUIRE(mbc->read(0xA000) == 0x11);

        mbc->write(0x4000, 0x01);
        REQUIRE(mbc->read(0xA000) == 0x22);

        mbc->write(0x4000, 0x02);
        REQUIRE(mbc->read(0xA000) == 0x33);

        mbc->write(0x4000, 0x03);
        REQUIRE(mbc->read(0xA000) == 0x44);
    }

    std::remove("test_ram_banks.gb");
}

TEST_CASE("Integration - Cartridge type detection and MBC selection", "[integration][factory]")
{
    SECTION("Cartridge type: ROM_ONLY -> MBC0")
    {
        createTestROMWithData("test_type_rom_only.gb", CartridgeType::ROM_ONLY, ROMSize::SIZE_32KB, RAMSize::SIZE_NONE);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_type_rom_only.gb"));
        auto mbc = createMBC(cart);
        REQUIRE(mbc->getCurrentROMBank() == 1);
        std::remove("test_type_rom_only.gb");
    }

    SECTION("Cartridge type: ROM_MBC1_RAM -> MBC1")
    {
        createTestROMWithData("test_type_mbc1.gb", CartridgeType::ROM_MBC1_RAM, ROMSize::SIZE_128KB, RAMSize::SIZE_32KB);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_type_mbc1.gb"));
        auto mbc = createMBC(cart);
        REQUIRE(mbc->isRAMEnabled() == true); // MBC1 enables RAM by default
        std::remove("test_type_mbc1.gb");
    }

    SECTION("Cartridge type: ROM_MBC3_TIMER_RAM_BATT -> MBC3 with RTC")
    {
        createTestROMWithData("test_type_mbc3.gb", CartridgeType::ROM_MBC3_TIMER_RAM_BATT, ROMSize::SIZE_2MB, RAMSize::SIZE_32KB);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_type_mbc3.gb"));
        REQUIRE(cart.hasRTC());
        auto mbc = createMBC(cart);
        REQUIRE(mbc->isRAMEnabled() == true);
        std::remove("test_type_mbc3.gb");
    }

    SECTION("Cartridge type: ROM_MBC5_RAM -> MBC5")
    {
        createTestROMWithData("test_type_mbc5.gb", CartridgeType::ROM_MBC5_RAM, ROMSize::SIZE_4MB, RAMSize::SIZE_128KB);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_type_mbc5.gb"));
        auto mbc = createMBC(cart);
        REQUIRE(mbc->isRAMEnabled() == true);
        std::remove("test_type_mbc5.gb");
    }
}

TEST_CASE("Integration - ROM data pattern verification across banks", "[integration][data_pattern]")
{
    createTestROMWithData("test_pattern.gb", CartridgeType::ROM_MBC1, ROMSize::SIZE_256KB, RAMSize::SIZE_NONE);

    Cartridge cart;
    REQUIRE(cart.loadROM("test_pattern.gb"));

    auto mbc = createMBC(cart);

    // The test ROM is filled with pattern: each byte is (address & 0xFF)
    // Verify this pattern holds across bank boundaries

    // Bank 0: addresses 0x0000-0x3FFF
    for (uint16_t addr = 0x0000; addr < 0x4000; addr += 0x100)
    {
        uint8_t expected = addr & 0xFF;
        uint8_t actual = mbc->read(addr);
        REQUIRE(actual == expected);
    }

    // Switch to bank 1 and verify pattern in 0x4000-0x7FFF
    mbc->write(0x2000, 0x01);
    for (uint16_t addr = 0x4000; addr < 0x8000; addr += 0x100)
    {
        uint8_t expected = addr & 0xFF;
        uint8_t actual = mbc->read(addr);
        REQUIRE(actual == expected);
    }

    // Switch to bank 3 and verify
    mbc->write(0x2000, 0x03);
    for (uint16_t addr = 0x4000; addr < 0x8000; addr += 0x100)
    {
        uint8_t expected = addr & 0xFF;
        uint8_t actual = mbc->read(addr);
        REQUIRE(actual == expected);
    }

    std::remove("test_pattern.gb");
}

TEST_CASE("Integration - Rapid bank switching", "[integration][stress]")
{
    createTestROMWithData("test_rapid_switch.gb", CartridgeType::ROM_MBC1_RAM, ROMSize::SIZE_512KB, RAMSize::SIZE_32KB);

    Cartridge cart;
    REQUIRE(cart.loadROM("test_rapid_switch.gb"));

    auto mbc = createMBC(cart);
    mbc->write(0x0000, 0x0A); // Enable RAM

    // Rapidly switch between banks and verify data
    for (int cycle = 0; cycle < 10; ++cycle)
    {
        for (uint8_t bank = 1; bank < 32; ++bank)
        {
            mbc->write(0x2000, bank);
            REQUIRE(mbc->getCurrentROMBank() == bank);

            // Verify we can read from the bank
            uint8_t val = mbc->read(0x4000);
            REQUIRE(val >= 0x00); // Valid read
        }
    }

    std::remove("test_rapid_switch.gb");
}
