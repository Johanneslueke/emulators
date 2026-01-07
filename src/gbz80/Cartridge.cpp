#include "Cartridge.hpp"
#include <fstream>
#include <iostream>
#include <cstring>

namespace GBZ80
{
    Cartridge::Cartridge()
        : type_(CartridgeType::UNKNOWN),
          rom_size_(ROMSize::UNKNOWN),
          ram_size_(RAMSize::UNKNOWN),
          cgb_flag_(false),
          sgb_flag_(false),
          has_battery_(false),
          has_rtc_(false),
          has_rumble_(false),
          header_checksum_(0),
          global_checksum_(0)
    {
    }

    bool Cartridge::loadROM(const std::string &filename)
    {
        std::ifstream file(filename, std::ios::binary | std::ios::ate);
        if (!file.is_open())
        {
            std::cerr << "Failed to open ROM file: " << filename << std::endl;
            return false;
        }

        // Get file size
        std::streamsize file_size = file.tellg();
        file.seekg(0, std::ios::beg);

        // Read entire ROM into memory
        rom_data_.resize(file_size);
        if (!file.read(reinterpret_cast<char *>(rom_data_.data()), file_size))
        {
            std::cerr << "Failed to read ROM file: " << filename << std::endl;
            return false;
        }
        file.close();

        // Minimum ROM size: 32KB (0x8000 bytes)
        if (rom_data_.size() < 0x8000)
        {
            std::cerr << "ROM file too small (must be at least 32KB): " << rom_data_.size() << " bytes" << std::endl;
            return false;
        }

        // Parse header
        if (!parseHeader())
        {
            std::cerr << "Failed to parse ROM header" << std::endl;
            return false;
        }

        // Validate cartridge
        if (!validate())
        {
            std::cerr << "Cartridge validation failed" << std::endl;
            return false;
        }

        // Allocate RAM based on cartridge type
        uint32_t ram_size_bytes = getRAMSizeBytes();
        if (ram_size_bytes > 0)
        {
            ram_data_.resize(ram_size_bytes, 0xFF);
        }

        return true;
    }

    bool Cartridge::parseHeader()
    {
        // ROM header is at 0x0100-0x014F
        if (rom_data_.size() < 0x0150)
        {
            std::cerr << "ROM too small to contain header (need 336 bytes)" << std::endl;
            return false;
        }

        // Entry point (0x0100-0x0103): should be JP instruction
        // Check for typical boot ROM sequence
        if (rom_data_[0x0100] != 0x00 && rom_data_[0x0100] != 0xC3)
        {
            // Some ROMs may have different entry points, allow non-standard
        }

        // Logo (0x0104-0x0133): should match Nintendo logo
        // For now, we'll just accept it without validation

        // Title (0x0134-0x0143): 11 bytes max (16 bytes in CGB mode)
        title_ = std::string(reinterpret_cast<const char *>(&rom_data_[0x0134]), 11);
        // Remove null terminators and trim
        size_t null_pos = title_.find('\0');
        if (null_pos != std::string::npos)
        {
            title_ = title_.substr(0, null_pos);
        }

        // CGB flag (0x0143): 0x80 = CGB only, 0xC0 = CGB compatible
        uint8_t cgb_flag = rom_data_[0x0143];
        cgb_flag_ = (cgb_flag == 0x80 || cgb_flag == 0xC0);

        // Cartridge type (0x0147)
        parseCartridgeType(rom_data_[0x0147]);

        // ROM size (0x0148)
        uint8_t rom_size_byte = rom_data_[0x0148];
        switch (rom_size_byte)
        {
        case 0x00:
            rom_size_ = ROMSize::SIZE_32KB;
            break;
        case 0x01:
            rom_size_ = ROMSize::SIZE_64KB;
            break;
        case 0x02:
            rom_size_ = ROMSize::SIZE_128KB;
            break;
        case 0x03:
            rom_size_ = ROMSize::SIZE_256KB;
            break;
        case 0x04:
            rom_size_ = ROMSize::SIZE_512KB;
            break;
        case 0x05:
            rom_size_ = ROMSize::SIZE_1MB;
            break;
        case 0x06:
            rom_size_ = ROMSize::SIZE_2MB;
            break;
        case 0x07:
            rom_size_ = ROMSize::SIZE_4MB;
            break;
        case 0x08:
            rom_size_ = ROMSize::SIZE_8MB;
            break;
        default:
            std::cerr << "Unknown ROM size byte: 0x" << std::hex << (int)rom_size_byte << std::endl;
            rom_size_ = ROMSize::UNKNOWN;
            break;
        }

        // RAM size (0x0149)
        uint8_t ram_size_byte = rom_data_[0x0149];
        switch (ram_size_byte)
        {
        case 0x00:
            ram_size_ = RAMSize::SIZE_NONE;
            break;
        case 0x01:
            ram_size_ = RAMSize::SIZE_2KB;
            break;
        case 0x02:
            ram_size_ = RAMSize::SIZE_8KB;
            break;
        case 0x03:
            ram_size_ = RAMSize::SIZE_32KB;
            break;
        case 0x04:
            ram_size_ = RAMSize::SIZE_64KB;
            break;
        case 0x05:
            ram_size_ = RAMSize::SIZE_128KB;
            break;
        default:
            std::cerr << "Unknown RAM size byte: 0x" << std::hex << (int)ram_size_byte << std::endl;
            ram_size_ = RAMSize::UNKNOWN;
            break;
        }

        // Destination code (0x014A): 0x00 = Japan, 0x01 = Non-Japan

        // Header checksum (0x014D): 8-bit checksum
        header_checksum_ = rom_data_[0x014D];

        // Global checksum (0x014E-0x014F): 16-bit checksum
        global_checksum_ = (static_cast<uint16_t>(rom_data_[0x014E]) << 8) | rom_data_[0x014F];

        // SGB flag (0x0146): 0x03 = SGB compatible
        uint8_t sgb_flag = rom_data_[0x0146];
        sgb_flag_ = (sgb_flag == 0x03);

        return true;
    }

    void Cartridge::parseCartridgeType(uint8_t type_byte)
    {
        type_ = CartridgeType::UNKNOWN;
        has_battery_ = false;
        has_rtc_ = false;
        has_rumble_ = false;

        switch (type_byte)
        {
        case 0x00:
            type_ = CartridgeType::ROM_ONLY;
            break;
        case 0x01:
            type_ = CartridgeType::ROM_MBC1;
            break;
        case 0x02:
            type_ = CartridgeType::ROM_MBC1_RAM;
            break;
        case 0x03:
            type_ = CartridgeType::ROM_MBC1_RAM_BATT;
            has_battery_ = true;
            break;
        case 0x05:
            type_ = CartridgeType::ROM_MBC2;
            break;
        case 0x06:
            type_ = CartridgeType::ROM_MBC2_BATT;
            has_battery_ = true;
            break;
        case 0x08:
            type_ = CartridgeType::ROM_RAM;
            break;
        case 0x09:
            type_ = CartridgeType::ROM_RAM_BATT;
            has_battery_ = true;
            break;
        case 0x0F:
            type_ = CartridgeType::ROM_MBC3_TIMER_BATT;
            has_battery_ = true;
            has_rtc_ = true;
            break;
        case 0x10:
            type_ = CartridgeType::ROM_MBC3_TIMER_RAM_BATT;
            has_battery_ = true;
            has_rtc_ = true;
            break;
        case 0x11:
            type_ = CartridgeType::ROM_MBC3;
            break;
        case 0x12:
            type_ = CartridgeType::ROM_MBC3_RAM;
            break;
        case 0x13:
            type_ = CartridgeType::ROM_MBC3_RAM_BATT;
            has_battery_ = true;
            break;
        case 0x19:
            type_ = CartridgeType::ROM_MBC5;
            break;
        case 0x1A:
            type_ = CartridgeType::ROM_MBC5_RAM;
            break;
        case 0x1B:
            type_ = CartridgeType::ROM_MBC5_RAM_BATT;
            has_battery_ = true;
            break;
        case 0x1C:
            type_ = CartridgeType::ROM_MBC5_RUMBLE;
            has_rumble_ = true;
            break;
        case 0x1D:
            type_ = CartridgeType::ROM_MBC5_RUMBLE_SRAM;
            has_rumble_ = true;
            break;
        case 0x1E:
            type_ = CartridgeType::ROM_MBC5_RUMBLE_SRAM_BATT;
            has_battery_ = true;
            has_rumble_ = true;
            break;
        default:
            std::cerr << "Unknown cartridge type: 0x" << std::hex << (int)type_byte << std::endl;
            type_ = CartridgeType::UNKNOWN;
            break;
        }
    }

    uint32_t Cartridge::getROMSizeBytes() const
    {
        switch (rom_size_)
        {
        case ROMSize::SIZE_32KB:
            return 0x8000; // 32KB
        case ROMSize::SIZE_64KB:
            return 0x10000; // 64KB
        case ROMSize::SIZE_128KB:
            return 0x20000; // 128KB
        case ROMSize::SIZE_256KB:
            return 0x40000; // 256KB
        case ROMSize::SIZE_512KB:
            return 0x80000; // 512KB
        case ROMSize::SIZE_1MB:
            return 0x100000; // 1MB
        case ROMSize::SIZE_2MB:
            return 0x200000; // 2MB
        case ROMSize::SIZE_4MB:
            return 0x400000; // 4MB
        case ROMSize::SIZE_8MB:
            return 0x800000; // 8MB
        default:
            return 0;
        }
    }

    uint32_t Cartridge::getRAMSizeBytes() const
    {
        switch (ram_size_)
        {
        case RAMSize::SIZE_NONE:
            return 0; // No RAM
        case RAMSize::SIZE_2KB:
            return 0x800; // 2KB
        case RAMSize::SIZE_8KB:
            return 0x2000; // 8KB
        case RAMSize::SIZE_32KB:
            return 0x8000; // 32KB
        case RAMSize::SIZE_64KB:
            return 0x10000; // 64KB
        case RAMSize::SIZE_128KB:
            return 0x20000; // 128KB
        default:
            return 0;
        }
    }

    uint16_t Cartridge::getROMBankCount() const
    {
        switch (rom_size_)
        {
        case ROMSize::SIZE_32KB:
            return 2;
        case ROMSize::SIZE_64KB:
            return 4;
        case ROMSize::SIZE_128KB:
            return 8;
        case ROMSize::SIZE_256KB:
            return 16;
        case ROMSize::SIZE_512KB:
            return 32;
        case ROMSize::SIZE_1MB:
            return 64;
        case ROMSize::SIZE_2MB:
            return 128;
        case ROMSize::SIZE_4MB:
            return 256;
        case ROMSize::SIZE_8MB:
            return 512;
        default:
            return 0;
        }
    }

    uint16_t Cartridge::getRAMBankCount() const
    {
        switch (ram_size_)
        {
        case RAMSize::SIZE_NONE:
            return 0;
        case RAMSize::SIZE_2KB:
            return 1;
        case RAMSize::SIZE_8KB:
            return 1;
        case RAMSize::SIZE_32KB:
            return 4;
        case RAMSize::SIZE_64KB:
            return 8;
        case RAMSize::SIZE_128KB:
            return 16;
        default:
            return 0;
        }
    }

    bool Cartridge::validate() const
    {
        // Check ROM size matches actual file size
        uint32_t expected_size = getROMSizeBytes();
        if (expected_size > 0 && rom_data_.size() < expected_size)
        {
            std::cerr << "ROM file size mismatch. Expected at least " << expected_size
                      << " bytes, got " << rom_data_.size() << " bytes" << std::endl;
            return false;
        }

        // Check cartridge type is known
        if (type_ == CartridgeType::UNKNOWN)
        {
            std::cerr << "Unknown cartridge type" << std::endl;
            return false;
        }

        // Check ROM size is known
        if (rom_size_ == ROMSize::UNKNOWN)
        {
            std::cerr << "Unknown ROM size" << std::endl;
            return false;
        }

        // Check RAM size is known
        if (ram_size_ == RAMSize::UNKNOWN)
        {
            std::cerr << "Unknown RAM size" << std::endl;
            return false;
        }

        return true;
    }

    bool Cartridge::isHeaderChecksumValid() const
    {
        return validateHeaderChecksum();
    }

    bool Cartridge::validateHeaderChecksum() const
    {
        uint8_t checksum = 0;
        // Checksum is calculated from 0x0134-0x014C
        for (uint16_t i = 0x0134; i <= 0x014C; ++i)
        {
            checksum = checksum - rom_data_[i] - 1;
        }
        return checksum == header_checksum_;
    }

    bool Cartridge::validateGlobalChecksum() const
    {
        uint16_t checksum = 0;
        // Checksum is calculated from entire ROM except bytes 0x014E-0x014F
        for (size_t i = 0; i < rom_data_.size(); ++i)
        {
            if (i != 0x014E && i != 0x014F)
            {
                checksum = checksum + rom_data_[i];
            }
        }
        return checksum == global_checksum_;
    }
} // namespace GBZ80
