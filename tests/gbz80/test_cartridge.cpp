#include "../catch2/catch_amalgamated.hpp"
#include "../../src/gbz80/Cartridge.hpp"
#include <fstream>
#include <cstring>

using namespace GBZ80;

// Helper function to create a minimal valid ROM for testing
void createTestROM(const std::string &filename, CartridgeType type, ROMSize rom_size, RAMSize ram_size)
{
    // Determine actual ROM size to allocate
    uint32_t rom_size_bytes = 0x8000; // Default 32KB
    switch (rom_size)
    {
    case ROMSize::SIZE_32KB:
        rom_size_bytes = 0x8000;
        break;
    case ROMSize::SIZE_64KB:
        rom_size_bytes = 0x10000;
        break;
    case ROMSize::SIZE_128KB:
        rom_size_bytes = 0x20000;
        break;
    case ROMSize::SIZE_256KB:
        rom_size_bytes = 0x40000;
        break;
    case ROMSize::SIZE_512KB:
        rom_size_bytes = 0x80000;
        break;
    case ROMSize::SIZE_1MB:
        rom_size_bytes = 0x100000;
        break;
    case ROMSize::SIZE_2MB:
        rom_size_bytes = 0x200000;
        break;
    case ROMSize::SIZE_4MB:
        rom_size_bytes = 0x400000;
        break;
    case ROMSize::SIZE_8MB:
        rom_size_bytes = 0x800000;
        break;
    default:
        rom_size_bytes = 0x8000;
        break;
    }

    std::vector<uint8_t> rom(rom_size_bytes, 0x00);

    // Entry point (0x0100-0x0103)
    rom[0x0100] = 0x00; // NOP
    rom[0x0101] = 0xC3; // JP instruction
    rom[0x0102] = 0x50;
    rom[0x0103] = 0x01;

    // Logo area (0x0104-0x0133) - skip for now
    rom[0x0104] = 0xCE; // Nintendo logo start

    // Title (0x0134-0x0143)
    std::string title = "TESTGAME";
    std::memcpy(&rom[0x0134], title.c_str(), title.length());

    // Manufacturer code (0x013F-0x0142)
    rom[0x013F] = 0x30; // "0"
    rom[0x0140] = 0x31; // "1"

    // CGB flag (0x0143)
    rom[0x0143] = 0x00; // Not CGB

    // New licensee code (0x0144-0x0145)
    rom[0x0144] = 0x00;
    rom[0x0145] = 0x00;

    // SGB flag (0x0146)
    rom[0x0146] = 0x00; // Not SGB

    // Cartridge type (0x0147)
    rom[0x0147] = static_cast<uint8_t>(type);

    // ROM size (0x0148)
    switch (rom_size)
    {
    case ROMSize::SIZE_32KB:
        rom[0x0148] = 0x00;
        break;
    case ROMSize::SIZE_64KB:
        rom[0x0148] = 0x01;
        break;
    case ROMSize::SIZE_128KB:
        rom[0x0148] = 0x02;
        break;
    case ROMSize::SIZE_256KB:
        rom[0x0148] = 0x03;
        break;
    case ROMSize::SIZE_512KB:
        rom[0x0148] = 0x04;
        break;
    case ROMSize::SIZE_1MB:
        rom[0x0148] = 0x05;
        break;
    case ROMSize::SIZE_2MB:
        rom[0x0148] = 0x06;
        break;
    case ROMSize::SIZE_4MB:
        rom[0x0148] = 0x07;
        break;
    case ROMSize::SIZE_8MB:
        rom[0x0148] = 0x08;
        break;
    default:
        rom[0x0148] = 0x00;
        break;
    }

    // RAM size (0x0149)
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

    // Destination code (0x014A)
    rom[0x014A] = 0x00; // Japan

    // Old licensee code (0x014B)
    rom[0x014B] = 0x00;

    // ROM version (0x014C)
    rom[0x014C] = 0x00;

    // Header checksum (0x014D)
    uint8_t checksum = 0;
    for (uint16_t i = 0x0134; i <= 0x014C; ++i)
    {
        checksum = checksum - rom[i] - 1;
    }
    rom[0x014D] = checksum;

    // Global checksum (0x014E-0x014F)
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

    // Write to file
    std::ofstream file(filename, std::ios::binary);
    file.write(reinterpret_cast<const char *>(rom.data()), rom.size());
    file.close();
}

TEST_CASE("Cartridge - ROM loading", "[cartridge][loading]")
{
    SECTION("Load valid ROM")
    {
        createTestROM("test_rom.gb", CartridgeType::ROM_ONLY, ROMSize::SIZE_32KB, RAMSize::SIZE_NONE);

        Cartridge cart;
        REQUIRE(cart.loadROM("test_rom.gb"));
        REQUIRE(cart.getTitle() == "TESTGAME");

        // Clean up
        std::remove("test_rom.gb");
    }

    SECTION("Load non-existent ROM")
    {
        Cartridge cart;
        REQUIRE_FALSE(cart.loadROM("nonexistent_rom.gb"));
    }

    SECTION("Load too-small ROM")
    {
        // Create a tiny ROM (less than 32KB)
        std::vector<uint8_t> tiny_rom(1000, 0x00);
        std::ofstream file("tiny_rom.gb", std::ios::binary);
        file.write(reinterpret_cast<const char *>(tiny_rom.data()), tiny_rom.size());
        file.close();

        Cartridge cart;
        REQUIRE_FALSE(cart.loadROM("tiny_rom.gb"));

        std::remove("tiny_rom.gb");
    }
}

TEST_CASE("Cartridge - Header parsing", "[cartridge][header]")
{
    SECTION("Parse ROM_ONLY cartridge")
    {
        createTestROM("test_rom_only.gb", CartridgeType::ROM_ONLY, ROMSize::SIZE_32KB, RAMSize::SIZE_NONE);

        Cartridge cart;
        REQUIRE(cart.loadROM("test_rom_only.gb"));
        REQUIRE(cart.getType() == CartridgeType::ROM_ONLY);
        REQUIRE(cart.getROMSize() == ROMSize::SIZE_32KB);
        REQUIRE(cart.getRAMSize() == RAMSize::SIZE_NONE);
        REQUIRE_FALSE(cart.hasBattery());

        std::remove("test_rom_only.gb");
    }

    SECTION("Parse MBC1 cartridge")
    {
        createTestROM("test_mbc1.gb", CartridgeType::ROM_MBC1, ROMSize::SIZE_128KB, RAMSize::SIZE_8KB);

        Cartridge cart;
        REQUIRE(cart.loadROM("test_mbc1.gb"));
        REQUIRE(cart.getType() == CartridgeType::ROM_MBC1);
        REQUIRE(cart.getROMSize() == ROMSize::SIZE_128KB);
        REQUIRE(cart.getRAMSize() == RAMSize::SIZE_8KB);

        std::remove("test_mbc1.gb");
    }

    SECTION("Parse MBC1 with battery")
    {
        createTestROM("test_mbc1_batt.gb", CartridgeType::ROM_MBC1_RAM_BATT, ROMSize::SIZE_256KB, RAMSize::SIZE_32KB);

        Cartridge cart;
        REQUIRE(cart.loadROM("test_mbc1_batt.gb"));
        REQUIRE(cart.getType() == CartridgeType::ROM_MBC1_RAM_BATT);
        REQUIRE(cart.hasBattery());

        std::remove("test_mbc1_batt.gb");
    }

    SECTION("Parse MBC3 with RTC")
    {
        createTestROM("test_mbc3_rtc.gb", CartridgeType::ROM_MBC3_TIMER_BATT, ROMSize::SIZE_256KB, RAMSize::SIZE_32KB);

        Cartridge cart;
        REQUIRE(cart.loadROM("test_mbc3_rtc.gb"));
        REQUIRE(cart.getType() == CartridgeType::ROM_MBC3_TIMER_BATT);
        REQUIRE(cart.hasRTC());
        REQUIRE(cart.hasBattery());

        std::remove("test_mbc3_rtc.gb");
    }

    SECTION("Parse MBC5")
    {
        createTestROM("test_mbc5.gb", CartridgeType::ROM_MBC5, ROMSize::SIZE_4MB, RAMSize::SIZE_128KB);

        Cartridge cart;
        REQUIRE(cart.loadROM("test_mbc5.gb"));
        REQUIRE(cart.getType() == CartridgeType::ROM_MBC5);
        REQUIRE(cart.getROMSize() == ROMSize::SIZE_4MB);

        std::remove("test_mbc5.gb");
    }
}

TEST_CASE("Cartridge - ROM size parsing", "[cartridge][rom_size]")
{
    SECTION("32KB ROM")
    {
        createTestROM("test_32kb.gb", CartridgeType::ROM_ONLY, ROMSize::SIZE_32KB, RAMSize::SIZE_NONE);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_32kb.gb"));
        REQUIRE(cart.getROMSize() == ROMSize::SIZE_32KB);
        REQUIRE(cart.getROMBankCount() == 2);
        std::remove("test_32kb.gb");
    }

    SECTION("64KB ROM")
    {
        createTestROM("test_64kb.gb", CartridgeType::ROM_ONLY, ROMSize::SIZE_64KB, RAMSize::SIZE_NONE);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_64kb.gb"));
        REQUIRE(cart.getROMSize() == ROMSize::SIZE_64KB);
        REQUIRE(cart.getROMBankCount() == 4);
        std::remove("test_64kb.gb");
    }

    SECTION("128KB ROM")
    {
        createTestROM("test_128kb.gb", CartridgeType::ROM_MBC1, ROMSize::SIZE_128KB, RAMSize::SIZE_NONE);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_128kb.gb"));
        REQUIRE(cart.getROMSize() == ROMSize::SIZE_128KB);
        REQUIRE(cart.getROMBankCount() == 8);
        std::remove("test_128kb.gb");
    }

    SECTION("512KB ROM")
    {
        createTestROM("test_512kb.gb", CartridgeType::ROM_MBC5, ROMSize::SIZE_512KB, RAMSize::SIZE_NONE);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_512kb.gb"));
        REQUIRE(cart.getROMSize() == ROMSize::SIZE_512KB);
        REQUIRE(cart.getROMBankCount() == 32);
        std::remove("test_512kb.gb");
    }

    SECTION("4MB ROM")
    {
        createTestROM("test_4mb.gb", CartridgeType::ROM_MBC5, ROMSize::SIZE_4MB, RAMSize::SIZE_NONE);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_4mb.gb"));
        REQUIRE(cart.getROMSize() == ROMSize::SIZE_4MB);
        REQUIRE(cart.getROMBankCount() == 256);
        std::remove("test_4mb.gb");
    }
}

TEST_CASE("Cartridge - RAM size parsing", "[cartridge][ram_size]")
{
    SECTION("No RAM")
    {
        createTestROM("test_no_ram.gb", CartridgeType::ROM_ONLY, ROMSize::SIZE_32KB, RAMSize::SIZE_NONE);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_no_ram.gb"));
        REQUIRE(cart.getRAMSize() == RAMSize::SIZE_NONE);
        REQUIRE(cart.getRAMBankCount() == 0);
        REQUIRE(cart.getRAMData().empty());
        std::remove("test_no_ram.gb");
    }

    SECTION("2KB RAM")
    {
        createTestROM("test_2kb_ram.gb", CartridgeType::ROM_MBC1_RAM, ROMSize::SIZE_64KB, RAMSize::SIZE_2KB);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_2kb_ram.gb"));
        REQUIRE(cart.getRAMSize() == RAMSize::SIZE_2KB);
        REQUIRE(cart.getRAMBankCount() == 1);
        REQUIRE(cart.getRAMData().size() == 0x800);
        std::remove("test_2kb_ram.gb");
    }

    SECTION("8KB RAM")
    {
        createTestROM("test_8kb_ram.gb", CartridgeType::ROM_MBC1_RAM, ROMSize::SIZE_64KB, RAMSize::SIZE_8KB);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_8kb_ram.gb"));
        REQUIRE(cart.getRAMSize() == RAMSize::SIZE_8KB);
        REQUIRE(cart.getRAMBankCount() == 1);
        REQUIRE(cart.getRAMData().size() == 0x2000);
        std::remove("test_8kb_ram.gb");
    }

    SECTION("32KB RAM")
    {
        createTestROM("test_32kb_ram.gb", CartridgeType::ROM_MBC1_RAM_BATT, ROMSize::SIZE_256KB, RAMSize::SIZE_32KB);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_32kb_ram.gb"));
        REQUIRE(cart.getRAMSize() == RAMSize::SIZE_32KB);
        REQUIRE(cart.getRAMBankCount() == 4);
        REQUIRE(cart.getRAMData().size() == 0x8000);
        std::remove("test_32kb_ram.gb");
    }

    SECTION("128KB RAM")
    {
        createTestROM("test_128kb_ram.gb", CartridgeType::ROM_MBC5_RAM_BATT, ROMSize::SIZE_2MB, RAMSize::SIZE_128KB);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_128kb_ram.gb"));
        REQUIRE(cart.getRAMSize() == RAMSize::SIZE_128KB);
        REQUIRE(cart.getRAMBankCount() == 16);
        REQUIRE(cart.getRAMData().size() == 0x20000);
        std::remove("test_128kb_ram.gb");
    }
}

TEST_CASE("Cartridge - Title parsing", "[cartridge][title]")
{
    SECTION("Standard title")
    {
        createTestROM("test_title.gb", CartridgeType::ROM_ONLY, ROMSize::SIZE_32KB, RAMSize::SIZE_NONE);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_title.gb"));
        REQUIRE(cart.getTitle() == "TESTGAME");
        std::remove("test_title.gb");
    }
}

TEST_CASE("Cartridge - Features", "[cartridge][features]")
{
    SECTION("Battery flag")
    {
        createTestROM("test_battery.gb", CartridgeType::ROM_MBC1_RAM_BATT, ROMSize::SIZE_128KB, RAMSize::SIZE_32KB);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_battery.gb"));
        REQUIRE(cart.hasBattery());
        std::remove("test_battery.gb");
    }

    SECTION("RTC flag")
    {
        createTestROM("test_rtc.gb", CartridgeType::ROM_MBC3_TIMER_BATT, ROMSize::SIZE_256KB, RAMSize::SIZE_32KB);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_rtc.gb"));
        REQUIRE(cart.hasRTC());
        std::remove("test_rtc.gb");
    }

    SECTION("Rumble flag")
    {
        createTestROM("test_rumble.gb", CartridgeType::ROM_MBC5_RUMBLE, ROMSize::SIZE_512KB, RAMSize::SIZE_NONE);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_rumble.gb"));
        REQUIRE(cart.hasRumble());
        std::remove("test_rumble.gb");
    }
}

TEST_CASE("Cartridge - ROM data access", "[cartridge][rom_data]")
{
    SECTION("ROM data available after load")
    {
        createTestROM("test_data.gb", CartridgeType::ROM_ONLY, ROMSize::SIZE_32KB, RAMSize::SIZE_NONE);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_data.gb"));

        const auto &rom_data = cart.getROMData();
        REQUIRE(rom_data.size() >= 0x8000);
        REQUIRE(rom_data[0x0134] == 'T'); // Start of title

        std::remove("test_data.gb");
    }

    SECTION("RAM data allocated correctly")
    {
        createTestROM("test_ram_data.gb", CartridgeType::ROM_MBC1_RAM, ROMSize::SIZE_64KB, RAMSize::SIZE_8KB);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_ram_data.gb"));

        auto &ram_data = cart.getRAMData();
        REQUIRE(ram_data.size() == 0x2000);
        // RAM should be initialized to 0xFF
        REQUIRE(ram_data[0] == 0xFF);

        // Test modification
        ram_data[0] = 0x42;
        REQUIRE(ram_data[0] == 0x42);

        std::remove("test_ram_data.gb");
    }
}

TEST_CASE("Cartridge - Validation", "[cartridge][validation]")
{
    SECTION("Valid ROM passes validation")
    {
        createTestROM("test_valid.gb", CartridgeType::ROM_MBC1, ROMSize::SIZE_64KB, RAMSize::SIZE_8KB);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_valid.gb"));
        REQUIRE(cart.validate());
        std::remove("test_valid.gb");
    }

    SECTION("Header checksum validation")
    {
        createTestROM("test_checksum.gb", CartridgeType::ROM_ONLY, ROMSize::SIZE_32KB, RAMSize::SIZE_NONE);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_checksum.gb"));
        REQUIRE(cart.isHeaderChecksumValid());
        std::remove("test_checksum.gb");
    }
}

TEST_CASE("Cartridge - Multiple cartridge types", "[cartridge][types]")
{
    SECTION("ROM_ONLY")
    {
        createTestROM("test_rom_only.gb", CartridgeType::ROM_ONLY, ROMSize::SIZE_32KB, RAMSize::SIZE_NONE);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_rom_only.gb"));
        REQUIRE(cart.getType() == CartridgeType::ROM_ONLY);
        std::remove("test_rom_only.gb");
    }

    SECTION("ROM_MBC2")
    {
        createTestROM("test_mbc2.gb", CartridgeType::ROM_MBC2, ROMSize::SIZE_128KB, RAMSize::SIZE_NONE);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_mbc2.gb"));
        REQUIRE(cart.getType() == CartridgeType::ROM_MBC2);
        std::remove("test_mbc2.gb");
    }

    SECTION("ROM_MBC3_RAM")
    {
        createTestROM("test_mbc3_ram.gb", CartridgeType::ROM_MBC3_RAM, ROMSize::SIZE_256KB, RAMSize::SIZE_32KB);
        Cartridge cart;
        REQUIRE(cart.loadROM("test_mbc3_ram.gb"));
        REQUIRE(cart.getType() == CartridgeType::ROM_MBC3_RAM);
        std::remove("test_mbc3_ram.gb");
    }
}
