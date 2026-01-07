#include "MBC.hpp"
#include <iostream>

namespace GBZ80
{
    // MBC Base Class Implementation
    MBC::MBC(const Cartridge &cartridge)
        : cartridge_(cartridge),
          ram_data_(const_cast<std::vector<uint8_t> &>(cartridge_.getRAMData())),
          current_rom_bank_(1),
          current_ram_bank_(0),
          ram_enabled_(false),
          rom_bank_count_(cartridge_.getROMBankCount()),
          ram_bank_count_(cartridge_.getRAMBankCount())
    {
    }

    uint8_t MBC::read(uint16_t address) const
    {
        // 0x0000-0x7FFF: ROM address space
        if (address < 0x8000)
        {
            return readROM(address);
        }
        // 0xA000-0xBFFF: RAM address space
        else if (address >= 0xA000 && address <= 0xBFFF)
        {
            return readRAM(address);
        }

        return 0xFF;
    }

    void MBC::write(uint16_t address, uint8_t value)
    {
        // 0xA000-0xBFFF: RAM address space
        if (address >= 0xA000 && address <= 0xBFFF)
        {
            writeRAM(address, value);
        }
    }

    uint8_t MBC::readROM(uint16_t address) const
    {
        const auto &rom_data = cartridge_.getROMData();

        if (address < 0x4000)
        {
            // 0x0000-0x3FFF: Always read from bank 0
            return rom_data[address];
        }
        else
        {
            // 0x4000-0x7FFF: Read from switchable bank
            uint32_t offset = (static_cast<uint32_t>(current_rom_bank_) * 0x4000) + (address - 0x4000);
            if (offset < rom_data.size())
            {
                return rom_data[offset];
            }
        }

        return 0xFF;
    }

    uint8_t MBC::readRAM(uint16_t address) const
    {
        if (!ram_enabled_ || ram_data_.empty())
        {
            return 0xFF;
        }

        uint32_t offset = (static_cast<uint32_t>(current_ram_bank_) * 0x2000) + (address - 0xA000);
        if (offset < ram_data_.size())
        {
            return ram_data_[offset];
        }

        return 0xFF;
    }

    void MBC::writeRAM(uint16_t address, uint8_t value)
    {
        if (!ram_enabled_ || ram_data_.empty())
        {
            return;
        }

        uint32_t offset = (static_cast<uint32_t>(current_ram_bank_) * 0x2000) + (address - 0xA000);
        if (offset < ram_data_.size())
        {
            ram_data_[offset] = value;
        }
    }

    // MBC0 Implementation
    MBC0::MBC0(const Cartridge &cartridge)
        : MBC(cartridge)
    {
        // MBC0 doesn't support banking or RAM
        ram_enabled_ = false;
    }

    uint8_t MBC0::read(uint16_t address) const
    {
        // No banking, just read directly from fixed addresses
        if (address < 0x8000)
        {
            const auto &rom_data = cartridge_.getROMData();
            if (address < rom_data.size())
            {
                return rom_data[address];
            }
        }
        // MBC0 doesn't support external RAM
        return 0xFF;
    }

    void MBC0::write(uint16_t address, uint8_t value)
    {
        // MBC0 doesn't support writing (no banking, no RAM)
        (void)address;
        (void)value;
    }

    // MBC1 Implementation
    MBC1::MBC1(const Cartridge &cartridge)
        : MBC(cartridge),
          ram_bank_mode_(0)
    {
        // MBC1 can have RAM
        if (ram_bank_count_ > 0)
        {
            ram_enabled_ = true;
        }
    }

    uint8_t MBC1::read(uint16_t address) const
    {
        // 0x0000-0x7FFF: ROM address space
        if (address < 0x8000)
        {
            return readROM(address);
        }
        // 0xA000-0xBFFF: RAM address space
        else if (address >= 0xA000 && address <= 0xBFFF)
        {
            return readRAM(address);
        }

        return 0xFF;
    }

    void MBC1::write(uint16_t address, uint8_t value)
    {
        // 0x0000-0x1FFF: RAM enable register
        if (address < 0x2000)
        {
            // Any write with lower 4 bits = 0x0A enables RAM, otherwise disables
            ram_enabled_ = ((value & 0x0F) == 0x0A);
            return;
        }

        // 0x2000-0x3FFF: ROM bank select (lower 5 bits)
        if (address < 0x4000)
        {
            uint8_t bank_select = value & 0x1F;
            // Bank 0 is not allowed in switchable region, wraps to 1
            if (bank_select == 0)
            {
                bank_select = 1;
            }
            // Set lower 5 bits of ROM bank
            current_rom_bank_ = (current_rom_bank_ & 0xE0) | bank_select;
            updateROMBank();
            return;
        }

        // 0x4000-0x5FFF: RAM bank select or upper ROM bank bits
        if (address < 0x6000)
        {
            uint8_t bank_select = value & 0x03;
            if (ram_bank_mode_ == 0)
            {
                // ROM bank mode: bits 5-6 of ROM bank
                current_rom_bank_ = (current_rom_bank_ & 0x1F) | ((bank_select & 0x03) << 5);
                updateROMBank();
            }
            else
            {
                // RAM bank mode: RAM bank select
                current_ram_bank_ = bank_select & 0x03;
            }
            return;
        }

        // 0x6000-0x7FFF: Banking mode select
        if (address < 0x8000)
        {
            ram_bank_mode_ = value & 0x01;
            return;
        }

        // 0xA000-0xBFFF: RAM write
        if (address >= 0xA000 && address <= 0xBFFF)
        {
            writeRAM(address, value);
            return;
        }
    }

    void MBC1::updateROMBank()
    {
        // Ensure ROM bank is within valid range
        if (rom_bank_count_ > 0 && current_rom_bank_ >= rom_bank_count_)
        {
            current_rom_bank_ = current_rom_bank_ % rom_bank_count_;
        }
    }

    void MBC1::updateRAMBank()
    {
        // Ensure RAM bank is within valid range
        if (ram_bank_count_ > 0 && current_ram_bank_ >= ram_bank_count_)
        {
            current_ram_bank_ = current_ram_bank_ % ram_bank_count_;
        }
    }

    // MBC3 Implementation
    MBC3::MBC3(const Cartridge &cartridge)
        : MBC(cartridge),
          rtc_register_(0),
          rtc_latch_(false)
    {
        // MBC3 can have RAM
        if (ram_bank_count_ > 0 || cartridge.hasRTC())
        {
            ram_enabled_ = true;
        }
    }

    uint8_t MBC3::read(uint16_t address) const
    {
        // 0x0000-0x7FFF: ROM address space
        if (address < 0x8000)
        {
            return readROM(address);
        }
        // 0xA000-0xBFFF: RAM/RTC address space
        else if (address >= 0xA000 && address <= 0xBFFF)
        {
            // If RTC register is selected, return RTC data
            if (rtc_register_ >= 0x08 && rtc_register_ <= 0x0C)
            {
                switch (rtc_register_)
                {
                case 0x08:
                    return rtc_.getSeconds();
                case 0x09:
                    return rtc_.getMinutes();
                case 0x0A:
                    return rtc_.getHours();
                case 0x0B:
                    return rtc_.getDayLow();
                case 0x0C:
                    return rtc_.getDayHigh();
                default:
                    return 0xFF;
                }
            }
            else
            {
                // Otherwise read from RAM
                return readRAM(address);
            }
        }

        return 0xFF;
    }

    void MBC3::write(uint16_t address, uint8_t value)
    {
        // 0x0000-0x1FFF: RAM/RTC enable register
        if (address < 0x2000)
        {
            ram_enabled_ = ((value & 0x0F) == 0x0A);
            return;
        }

        // 0x2000-0x3FFF: ROM bank select (all 7 bits)
        if (address < 0x4000)
        {
            uint8_t bank_select = value & 0x7F;
            // Bank 0 is not allowed in switchable region, wraps to 1
            if (bank_select == 0)
            {
                bank_select = 1;
            }
            current_rom_bank_ = bank_select;
            updateROMBank();
            return;
        }

        // 0x4000-0x5FFF: RAM bank select or RTC register select
        if (address < 0x6000)
        {
            uint8_t bank_select = value & 0x0F;
            if (bank_select < 0x04)
            {
                // RAM bank select
                current_ram_bank_ = bank_select;
            }
            else if (bank_select >= 0x08 && bank_select <= 0x0C)
            {
                // RTC register select
                rtc_register_ = bank_select;
            }
            return;
        }

        // 0x6000-0x7FFF: Latch clock register
        if (address < 0x8000)
        {
            // Latch RTC data on 0x00 -> 0x01 transition
            if (!rtc_latch_ && value == 0x01)
            {
                rtc_.step();
            }
            rtc_latch_ = (value != 0x00);
            return;
        }

        // 0xA000-0xBFFF: RAM/RTC write
        if (address >= 0xA000 && address <= 0xBFFF)
        {
            if (rtc_register_ >= 0x08 && rtc_register_ <= 0x0C)
            {
                // Write to RTC register
                switch (rtc_register_)
                {
                case 0x08:
                    rtc_.setSeconds(value);
                    break;
                case 0x09:
                    rtc_.setMinutes(value);
                    break;
                case 0x0A:
                    rtc_.setHours(value);
                    break;
                case 0x0B:
                    rtc_.setDayLow(value);
                    break;
                case 0x0C:
                    rtc_.setDayHigh(value);
                    break;
                default:
                    break;
                }
            }
            else
            {
                // Write to RAM
                writeRAM(address, value);
            }
            return;
        }
    }

    void MBC3::updateROMBank()
    {
        // Ensure ROM bank is within valid range
        if (rom_bank_count_ > 0 && current_rom_bank_ >= rom_bank_count_)
        {
            current_rom_bank_ = current_rom_bank_ % rom_bank_count_;
        }
    }

    void MBC3::updateRAMBank()
    {
        // Ensure RAM bank is within valid range
        if (ram_bank_count_ > 0 && current_ram_bank_ >= ram_bank_count_)
        {
            current_ram_bank_ = current_ram_bank_ % ram_bank_count_;
        }
    }

    void MBC3::update(uint32_t cycles)
    {
        // Update RTC with CPU cycles
        rtc_.updateByCycles(cycles);
    }

    // MBC5 Implementation
    MBC5::MBC5(const Cartridge &cartridge)
        : MBC(cartridge),
          rumble_enabled_(cartridge.hasRumble())
    {
        // MBC5 can have RAM
        if (ram_bank_count_ > 0)
        {
            ram_enabled_ = true;
        }
    }

    uint8_t MBC5::read(uint16_t address) const
    {
        // 0x0000-0x7FFF: ROM address space
        if (address < 0x8000)
        {
            return readROM(address);
        }
        // 0xA000-0xBFFF: RAM address space
        else if (address >= 0xA000 && address <= 0xBFFF)
        {
            return readRAM(address);
        }

        return 0xFF;
    }

    void MBC5::write(uint16_t address, uint8_t value)
    {
        // 0x0000-0x1FFF: RAM enable register
        if (address < 0x2000)
        {
            ram_enabled_ = ((value & 0x0F) == 0x0A);
            return;
        }

        // 0x2000-0x2FFF: ROM bank select low (bits 0-7)
        if (address < 0x3000)
        {
            current_rom_bank_ = (current_rom_bank_ & 0x100) | value;
            updateROMBank();
            return;
        }

        // 0x3000-0x3FFF: ROM bank select high (bit 8) + Rumble
        if (address < 0x4000)
        {
            current_rom_bank_ = (current_rom_bank_ & 0xFF) | ((value & 0x01) << 8);
            if (rumble_enabled_)
            {
                // Bit 3 would control rumble motor, but we don't implement actual rumble
                // rumble_motor_on = (value & 0x08) != 0;
            }
            updateROMBank();
            return;
        }

        // 0x4000-0x5FFF: RAM bank select (bits 0-3)
        if (address < 0x6000)
        {
            current_ram_bank_ = value & 0x0F;
            updateRAMBank();
            return;
        }

        // 0xA000-0xBFFF: RAM write
        if (address >= 0xA000 && address <= 0xBFFF)
        {
            writeRAM(address, value);
            return;
        }
    }

    void MBC5::updateROMBank()
    {
        // Ensure ROM bank is within valid range
        if (rom_bank_count_ > 0 && current_rom_bank_ >= rom_bank_count_)
        {
            current_rom_bank_ = current_rom_bank_ % rom_bank_count_;
        }
    }

    void MBC5::updateRAMBank()
    {
        // Ensure RAM bank is within valid range
        if (ram_bank_count_ > 0 && current_ram_bank_ >= ram_bank_count_)
        {
            current_ram_bank_ = current_ram_bank_ % ram_bank_count_;
        }
    }

    // Factory function
    std::unique_ptr<MBC> createMBC(const Cartridge &cartridge)
    {
        switch (cartridge.getType())
        {
        case CartridgeType::ROM_ONLY:
            return std::make_unique<MBC0>(cartridge);

        case CartridgeType::ROM_MBC1:
        case CartridgeType::ROM_MBC1_RAM:
        case CartridgeType::ROM_MBC1_RAM_BATT:
            return std::make_unique<MBC1>(cartridge);

        case CartridgeType::ROM_MBC3:
        case CartridgeType::ROM_MBC3_RAM:
        case CartridgeType::ROM_MBC3_RAM_BATT:
        case CartridgeType::ROM_MBC3_TIMER_BATT:
        case CartridgeType::ROM_MBC3_TIMER_RAM_BATT:
            return std::make_unique<MBC3>(cartridge);

        case CartridgeType::ROM_MBC5:
        case CartridgeType::ROM_MBC5_RAM:
        case CartridgeType::ROM_MBC5_RAM_BATT:
        case CartridgeType::ROM_MBC5_RUMBLE:
        case CartridgeType::ROM_MBC5_RUMBLE_SRAM:
        case CartridgeType::ROM_MBC5_RUMBLE_SRAM_BATT:
            return std::make_unique<MBC5>(cartridge);

        // TODO: MBC2 and others
        default:
            std::cerr << "MBC type not yet implemented" << std::endl;
            return std::make_unique<MBC0>(cartridge);
        }
    }

} // namespace GBZ80
