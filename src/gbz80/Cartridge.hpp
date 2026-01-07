#ifndef GB_CARTRIDGE_HPP
#define GB_CARTRIDGE_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace GBZ80
{
    // Cartridge type enumeration
    enum class CartridgeType : uint8_t
    {
        ROM_ONLY = 0x00,
        ROM_MBC1 = 0x01,
        ROM_MBC1_RAM = 0x02,
        ROM_MBC1_RAM_BATT = 0x03,
        ROM_MBC2 = 0x05,
        ROM_MBC2_BATT = 0x06,
        ROM_RAM = 0x08,
        ROM_RAM_BATT = 0x09,
        ROM_MMM01 = 0x0B,
        ROM_MMM01_SRAM = 0x0C,
        ROM_MMM01_SRAM_BATT = 0x0D,
        ROM_MBC3_TIMER_BATT = 0x0F,
        ROM_MBC3_TIMER_RAM_BATT = 0x10,
        ROM_MBC3 = 0x11,
        ROM_MBC3_RAM = 0x12,
        ROM_MBC3_RAM_BATT = 0x13,
        ROM_MBC5 = 0x19,
        ROM_MBC5_RAM = 0x1A,
        ROM_MBC5_RAM_BATT = 0x1B,
        ROM_MBC5_RUMBLE = 0x1C,
        ROM_MBC5_RUMBLE_SRAM = 0x1D,
        ROM_MBC5_RUMBLE_SRAM_BATT = 0x1E,
        ROM_MBC6 = 0x20,
        ROM_MBC7_SENSOR_RUMBLE_SRAM_BATT = 0x22,
        POCKET_MONSTER = 0xFC,
        BANDAI_TAMA5 = 0xFD,
        HUDSON_HUC3 = 0xFE,
        HUDSON_HUC1_SRAM_BATT = 0xFF,
        UNKNOWN = 0x99
    };

    // ROM size enumeration
    enum class ROMSize : uint8_t
    {
        SIZE_32KB = 0x00,  // 32KB (2 banks)
        SIZE_64KB = 0x01,  // 64KB (4 banks)
        SIZE_128KB = 0x02, // 128KB (8 banks)
        SIZE_256KB = 0x03, // 256KB (16 banks)
        SIZE_512KB = 0x04, // 512KB (32 banks)
        SIZE_1MB = 0x05,   // 1MB (64 banks)
        SIZE_2MB = 0x06,   // 2MB (128 banks)
        SIZE_4MB = 0x07,   // 4MB (256 banks)
        SIZE_8MB = 0x08,   // 8MB (512 banks)
        UNKNOWN = 0x99
    };

    // RAM size enumeration
    enum class RAMSize : uint8_t
    {
        SIZE_NONE = 0x00,  // No RAM
        SIZE_2KB = 0x01,   // 2KB (1 bank)
        SIZE_8KB = 0x02,   // 8KB (1 bank)
        SIZE_32KB = 0x03,  // 32KB (4 banks)
        SIZE_64KB = 0x04,  // 64KB (8 banks)
        SIZE_128KB = 0x05, // 128KB (16 banks)
        UNKNOWN = 0x99
    };

    class Cartridge
    {
    public:
        Cartridge();
        ~Cartridge() = default;

        // Load ROM from file
        bool loadROM(const std::string &filename);

        // Get cartridge information
        const std::string &getTitle() const { return title_; }
        CartridgeType getType() const { return type_; }
        ROMSize getROMSize() const { return rom_size_; }
        RAMSize getRAMSize() const { return ram_size_; }
        bool isCGB() const { return cgb_flag_; }
        bool isSGB() const { return sgb_flag_; }
        bool hasBattery() const { return has_battery_; }
        bool hasRTC() const { return has_rtc_; }
        bool hasRumble() const { return has_rumble_; }

        // Get ROM and RAM data
        const std::vector<uint8_t> &getROMData() const { return rom_data_; }
        std::vector<uint8_t> &getRAMData() { return ram_data_; }
        const std::vector<uint8_t> &getRAMData() const { return ram_data_; }

        // Get ROM bank count
        uint16_t getROMBankCount() const;

        // Get RAM bank count
        uint16_t getRAMBankCount() const;

        // Validate cartridge
        bool validate() const;

        // Get checksum information
        uint8_t getHeaderChecksum() const { return header_checksum_; }
        uint16_t getGlobalChecksum() const { return global_checksum_; }
        bool isHeaderChecksumValid() const;

    private:
        // ROM metadata
        std::string title_;
        CartridgeType type_;
        ROMSize rom_size_;
        RAMSize ram_size_;
        bool cgb_flag_;
        bool sgb_flag_;
        bool has_battery_;
        bool has_rtc_;
        bool has_rumble_;
        uint8_t header_checksum_;
        uint16_t global_checksum_;

        // ROM and RAM data
        std::vector<uint8_t> rom_data_;
        std::vector<uint8_t> ram_data_;

        // Parse ROM header (0x0100-0x014F)
        bool parseHeader();

        // Parse cartridge type and features
        void parseCartridgeType(uint8_t type_byte);

        // Calculate expected ROM size in bytes
        uint32_t getROMSizeBytes() const;

        // Calculate expected RAM size in bytes
        uint32_t getRAMSizeBytes() const;

        // Validate checksums
        bool validateHeaderChecksum() const;
        bool validateGlobalChecksum() const;
    };
} // namespace GBZ80

#endif // GB_CARTRIDGE_HPP
