#include "Memory.hpp"
#include "GBPPU.hpp"
#include "RTC.hpp"
#include "BootROM.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <iostream>
#include <iomanip>
#include <fstream>

// Implementation class (PIMPL)
class GBMemory::Impl
{
public:
    // ROM storage (dynamically sized based on cartridge)
    std::vector<uint8_t> rom;
    MBCType mbc_type = MBCType::NONE;

    // RAM banks
    std::vector<uint8_t> external_ram; // Cart RAM (up to 128KB)
    std::array<uint8_t, VRAM_SIZE> vram{};
    std::array<uint8_t, VRAM_SIZE> vram_bank1{}; // GBC second VRAM bank
    std::array<uint8_t, WRAM_BANK_SIZE> wram_bank0{};
    std::array<uint8_t, WRAM_BANK_SIZE * 7> wram_banks{}; // 7 switchable banks (GBC)

    // Special regions
    std::array<uint8_t, OAM_SIZE> oam{};
    std::array<uint8_t, HRAM_SIZE> hram{};
    std::array<uint8_t, 128> io_registers{}; // 0xFF00-0xFF7F
    uint8_t ie_register = 0;                 // 0xFFFF

    // Banking state
    uint16_t current_rom_bank = 1;
    uint8_t current_ram_bank = 0;
    uint8_t current_vram_bank = 0; // GBC only
    uint8_t current_wram_bank = 1; // GBC only (1-7)
    bool ram_enabled = false;

    // Boot ROM
    bool boot_rom_enabled = true;
    std::array<uint8_t, 256> boot_rom{};

    // I/O callbacks
    IOReadCallback io_read_callback = nullptr;
    IOWriteCallback io_write_callback = nullptr;
    void *io_callback_user_data = nullptr;

    // PPU pointer for VRAM/OAM access
    GBZ80::GBPPU *ppu = nullptr;

    // RTC for MBC3
    GBZ80::RTC rtc;
    uint8_t rtc_register = 0; // Currently selected RTC register (0x08-0x0C)
    bool rtc_latch = false;   // RTC latch state

    Impl()
    {
        // Initialize external RAM with at least one bank
        external_ram.resize(EXTERNAL_RAM_BANK_SIZE, 0);

        // Try to load boot ROM from file, fall back to embedded if not found
        std::ifstream boot_file("dmg_boot.bin", std::ios::binary);
        if (boot_file.is_open())
        {
            boot_file.read(reinterpret_cast<char *>(boot_rom.data()), boot_rom.size());
            boot_file.close();
            std::cout << "[BOOT ROM] Loaded DMG boot ROM from dmg_boot.bin" << std::endl;
        }
        else
        {
            // Load the DMG boot ROM
            std::copy(DMG_BOOT_ROM.begin(), DMG_BOOT_ROM.end(), boot_rom.begin());
        }
    };
};

// Constructor
GBMemory::GBMemory()
    : pImpl(std::make_unique<Impl>())
{
}

// Destructor
GBMemory::~GBMemory() = default;

// Copy constructor
GBMemory::GBMemory(const GBMemory &other)
    : pImpl(std::make_unique<Impl>(*other.pImpl))
{
}

    // Copy assignment
    GBMemory &GBMemory::operator=(const GBMemory &other)
    {
        if (this != &other)
        {
            *pImpl = *other.pImpl;
        }
        return *this;
    }

    // Move constructor
    GBMemory::GBMemory(GBMemory &&other) noexcept = default;

    // Move assignment
    GBMemory &GBMemory::operator=(GBMemory &&other) noexcept = default;

    // === Basic Memory Access ===
    uint8_t GBMemory::read(uint16_t address) const
    {
        // ROM Bank 0 (0x0000-0x3FFF)
        if (address <= ROM_BANK_0_END)
        {
            // Boot ROM override (first 256 bytes)
            if (pImpl->boot_rom_enabled && address < 0x0100)
            {
                return pImpl->boot_rom[address];
            }

            // Log cartridge logo reads (0x0104-0x0133)
            if (address >= 0x0104 && address <= 0x0133)
            {
                static bool logo_read_started = false;
                if (!logo_read_started)
                {
                    std::cout << "[BOOT ROM] Reading cartridge logo from 0x0104-0x0133" << std::endl;
                    logo_read_started = true;
                }
            }

            if (address < pImpl->rom.size())
            {
                return pImpl->rom[address];
            }
            return 0xFF;
        }

        // ROM Bank N (0x4000-0x7FFF)
        if (address >= ROM_BANK_N_START && address <= ROM_BANK_N_END)
        {
            size_t rom_offset = (pImpl->current_rom_bank * ROM_BANK_SIZE) + (address - ROM_BANK_N_START);
            if (rom_offset < pImpl->rom.size())
            {
                return pImpl->rom[rom_offset];
            }
            return 0xFF;
        }

        // VRAM (0x8000-0x9FFF)
        if (address >= VRAM_START && address <= VRAM_END)
        {
            // Delegate to PPU if available (enforces access restrictions)
            if (pImpl->ppu)
            {
                return pImpl->ppu->readVRAM(address);
            }

            // Fallback to direct access if no PPU
            size_t offset = address - VRAM_START;
            if (pImpl->current_vram_bank == 0)
            {
                return pImpl->vram[offset];
            }
            else
            {
                return pImpl->vram_bank1[offset];
            }
        }

        // External RAM (0xA000-0xBFFF)
        if (address >= EXTERNAL_RAM_START && address <= EXTERNAL_RAM_END)
        {
            if (!pImpl->ram_enabled)
            {
                return 0xFF;
            }

            // MBC3: Check if RTC register is selected (0x08-0x0C)
            if (pImpl->mbc_type == MBCType::MBC3 && pImpl->rtc_register >= 0x08 && pImpl->rtc_register <= 0x0C)
            {
                switch (pImpl->rtc_register)
                {
                case 0x08:
                    return pImpl->rtc.getSeconds();
                case 0x09:
                    return pImpl->rtc.getMinutes();
                case 0x0A:
                    return pImpl->rtc.getHours();
                case 0x0B:
                    return pImpl->rtc.getDayLow();
                case 0x0C:
                    return pImpl->rtc.getDayHigh();
                default:
                    return 0xFF;
                }
            }

            // Normal RAM access
            size_t ram_offset = (pImpl->current_ram_bank * EXTERNAL_RAM_BANK_SIZE) + (address - EXTERNAL_RAM_START);
            if (ram_offset < pImpl->external_ram.size())
            {
                return pImpl->external_ram[ram_offset];
            }
            return 0xFF;
        }

        // WRAM Bank 0 (0xC000-0xCFFF)
        if (address >= WRAM_BANK_0_START && address <= WRAM_BANK_0_END)
        {
            return pImpl->wram_bank0[address - WRAM_BANK_0_START];
        }

        // WRAM Bank N (0xD000-0xDFFF)
        if (address >= WRAM_BANK_N_START && address <= WRAM_BANK_N_END)
        {
            size_t bank_offset = (pImpl->current_wram_bank - 1) * WRAM_BANK_SIZE;
            return pImpl->wram_banks[bank_offset + (address - WRAM_BANK_N_START)];
        }

        // Echo RAM (0xE000-0xFDFF) - mirrors C000-DDFF
        if (address >= ECHO_RAM_START && address <= ECHO_RAM_END)
        {
            return read(address - 0x2000);
        }

        // OAM (0xFE00-0xFE9F)
        if (address >= OAM_START && address <= OAM_END)
        {
            // Delegate to PPU if available (enforces access restrictions)
            if (pImpl->ppu)
            {
                return pImpl->ppu->readOAM(address);
            }

            // Fallback to direct access if no PPU
            return pImpl->oam[address - OAM_START];
        }

        // Unusable region (0xFEA0-0xFEFF)
        if (address >= UNUSABLE_START && address <= UNUSABLE_END)
        {
            return 0xFF;
        }

        // I/O Registers (0xFF00-0xFF7F)
        if (address >= IO_START && address <= IO_END)
        {
            // Peripheral registers - use callback if set
            // Joypad (0xFF00), Serial (0xFF01-0xFF02), Timer (0xFF04-0xFF07),
            // APU (0xFF10-0xFF26, 0xFF30-0xFF3F), PPU (0xFF40-0xFF4B)
            if (pImpl->io_read_callback &&
                (address == 0xFF00 ||
                 (address >= 0xFF01 && address <= 0xFF02) ||
                 (address >= 0xFF04 && address <= 0xFF07) ||
                 (address >= 0xFF10 && address <= 0xFF26) ||
                 (address >= 0xFF30 && address <= 0xFF3F) ||
                 (address >= 0xFF40 && address <= 0xFF4B)))
            {
                return pImpl->io_read_callback(address, pImpl->io_callback_user_data);
            }

            return pImpl->io_registers[address - IO_START];
        }

        // HRAM (0xFF80-0xFFFE)
        if (address >= HRAM_START && address <= HRAM_END)
        {
            return pImpl->hram[address - HRAM_START];
        }

        // IE Register (0xFFFF)
        if (address == IE_REGISTER)
        {
            return pImpl->ie_register;
        }

        return 0xFF;
    }

    // Index accessor (syntactic sugar for read())
    const uint8_t GBMemory::operator[](uint16_t address) const
    {
        return read(address);
    }

    void GBMemory::write(uint16_t address, uint8_t value)
    {
        // ROM area (0x0000-0x7FFF) - MBC register writes
        if (address <= ROM_BANK_N_END)
        {
            // MBC register writes would go here
            // For now, simple ROM bank switching
            if (address >= 0x2000 && address <= 0x3FFF)
            {
                // ROM bank selection
                uint16_t bank = value & 0x7F;
                if (bank == 0)
                    bank = 1; // Bank 0 -> Bank 1
                setROMBank(bank);
            }
            else if (address >= 0x0000 && address <= 0x1FFF)
            {
                // RAM enable
                setRAMEnabled((value & 0x0F) == 0x0A);
            }
            else if (address >= 0x4000 && address <= 0x5FFF)
            {
                // RAM bank or RTC register select
                // For MBC3: 0x00-0x03 = RAM banks, 0x08-0x0C = RTC registers
                // Store the value directly - it will be used to determine RAM vs RTC access
                if (pImpl->mbc_type == MBCType::MBC3)
                {
                    pImpl->rtc_register = value;
                    // Also update RAM bank for values 0x00-0x03
                    if (value <= 0x03)
                    {
                        setRAMBank(value & 0x03);
                    }
                }
                else
                {
                    // Other MBCs: upper ROM bank bits or RAM bank
                    setRAMBank(value & 0x03);
                }
            }
            else if (address >= 0x6000 && address <= 0x7FFF)
            {
                // MBC3: Latch RTC data on 0x00 -> 0x01 transition
                if (pImpl->mbc_type == MBCType::MBC3)
                {
                    if (!pImpl->rtc_latch && value == 0x01)
                    {
                        pImpl->rtc.latch();
                    }
                    pImpl->rtc_latch = (value != 0x00);
                }
            }
            return;
        }

        // VRAM (0x8000-0x9FFF)
        if (address >= VRAM_START && address <= VRAM_END)
        {
            // Delegate to PPU if available (enforces access restrictions)
            if (pImpl->ppu)
            {
                pImpl->ppu->writeVRAM(address, value);
                return;
            }

            // Fallback to direct access if no PPU
            size_t offset = address - VRAM_START;
            if (pImpl->current_vram_bank == 0)
            {
                pImpl->vram[offset] = value;
            }
            else
            {
                pImpl->vram_bank1[offset] = value;
            }
            return;
        }

        // External RAM (0xA000-0xBFFF)
        if (address >= EXTERNAL_RAM_START && address <= EXTERNAL_RAM_END)
        {
            if (!pImpl->ram_enabled)
            {
                return;
            }

            // MBC3: Check if RTC register is selected (0x08-0x0C)
            if (pImpl->mbc_type == MBCType::MBC3 && pImpl->rtc_register >= 0x08 && pImpl->rtc_register <= 0x0C)
            {
                switch (pImpl->rtc_register)
                {
                case 0x08:
                    pImpl->rtc.setSeconds(value);
                    break;
                case 0x09:
                    pImpl->rtc.setMinutes(value);
                    break;
                case 0x0A:
                    pImpl->rtc.setHours(value);
                    break;
                case 0x0B:
                    pImpl->rtc.setDayLow(value);
                    break;
                case 0x0C:
                    pImpl->rtc.setDayHigh(value);
                    break;
                }
                return;
            }

            // Normal RAM access
            size_t ram_offset = (pImpl->current_ram_bank * EXTERNAL_RAM_BANK_SIZE) + (address - EXTERNAL_RAM_START);
            if (ram_offset < pImpl->external_ram.size())
            {
                pImpl->external_ram[ram_offset] = value;
            }
            return;
        }

        // WRAM Bank 0 (0xC000-0xCFFF)
        if (address >= WRAM_BANK_0_START && address <= WRAM_BANK_0_END)
        {
            pImpl->wram_bank0[address - WRAM_BANK_0_START] = value;
            return;
        }

        // WRAM Bank N (0xD000-0xDFFF)
        if (address >= WRAM_BANK_N_START && address <= WRAM_BANK_N_END)
        {
            size_t bank_offset = (pImpl->current_wram_bank - 1) * WRAM_BANK_SIZE;
            pImpl->wram_banks[bank_offset + (address - WRAM_BANK_N_START)] = value;
            return;
        }

        // Echo RAM (0xE000-0xFDFF) - mirrors C000-DDFF
        if (address >= ECHO_RAM_START && address <= ECHO_RAM_END)
        {
            write(address - 0x2000, value);
            return;
        }

        // OAM (0xFE00-0xFE9F)
        if (address >= OAM_START && address <= OAM_END)
        {
            // Delegate to PPU if available (enforces access restrictions)
            if (pImpl->ppu)
            {
                pImpl->ppu->writeOAM(address, value);
                return;
            }

            // Fallback to direct access if no PPU
            pImpl->oam[address - OAM_START] = value;
            return;
        }

        // Unusable region (0xFEA0-0xFEFF)
        if (address >= UNUSABLE_START && address <= UNUSABLE_END)
        {
            return;
        }

        // I/O Registers (0xFF00-0xFF7F)
        if (address >= IO_START && address <= IO_END)
        {
            // Peripheral registers - use callback if set
            // Joypad (0xFF00), Serial (0xFF01-0xFF02), Timer (0xFF04-0xFF07),
            // APU (0xFF10-0xFF26, 0xFF30-0xFF3F), PPU (0xFF40-0xFF4B)
            if (pImpl->io_write_callback &&
                (address == 0xFF00 ||
                 (address >= 0xFF01 && address <= 0xFF02) ||
                 (address >= 0xFF04 && address <= 0xFF07) ||
                 (address >= 0xFF10 && address <= 0xFF26) ||
                 (address >= 0xFF30 && address <= 0xFF3F) ||
                 (address >= 0xFF40 && address <= 0xFF4B)))
            {
                pImpl->io_write_callback(address, value, pImpl->io_callback_user_data);
            }
            else
            {
                pImpl->io_registers[address - IO_START] = value;
            }

            // Handle special registers
            if (address == 0xFF46)
            {
                // DMA transfer
                performOAMDMA(value);
            }
            else if (address == 0xFF50)
            {
                // Boot ROM disable
                if (value != 0)
                {
                    setBootROMEnabled(false);
                }
            }
            else if (address == 0xFF4F)
            {
                // GBC VRAM bank switch
                setVRAMBank(value & 0x01);
            }
            else if (address == 0xFF70)
            {
                // GBC WRAM bank switch
                uint8_t bank = value & 0x07;
                if (bank == 0)
                    bank = 1;
                setWRAMBank(bank);
            }
            return;
        }

        // HRAM (0xFF80-0xFFFE)
        if (address >= HRAM_START && address <= HRAM_END)
        {
            pImpl->hram[address - HRAM_START] = value;
            return;
        }

        // IE Register (0xFFFF)
        if (address == IE_REGISTER)
        {
            pImpl->ie_register = value;
            return;
        }
    }

    uint16_t GBMemory::read16(uint16_t address) const
    {
        uint8_t low = read(address);
        uint8_t high = read(address + 1);
        return (static_cast<uint16_t>(high) << 8) | low;
    }

    void GBMemory::write16(uint16_t address, uint16_t value)
    {
        write(address, static_cast<uint8_t>(value & 0xFF));
        write(address + 1, static_cast<uint8_t>(value >> 8));
    }

    // === ROM Management ===
    void GBMemory::loadROM(const std::vector<uint8_t> &rom_data)
    {
        pImpl->rom = rom_data;

        // Detect MBC type from cartridge header (0x0147)
        if (pImpl->rom.size() > 0x0147)
        {
            uint8_t cart_type = pImpl->rom[0x0147];

            if (cart_type == 0x00)
                pImpl->mbc_type = MBCType::NONE;
            else if (cart_type >= 0x01 && cart_type <= 0x03)
                pImpl->mbc_type = MBCType::MBC1;
            else if (cart_type == 0x05 || cart_type == 0x06)
                pImpl->mbc_type = MBCType::MBC2;
            else if (cart_type >= 0x0F && cart_type <= 0x13)
            {
                pImpl->mbc_type = MBCType::MBC3;
            }
            else if (cart_type >= 0x19 && cart_type <= 0x1E)
                pImpl->mbc_type = MBCType::MBC5;
        }

        // Allocate external RAM based on RAM size (0x0149)
        if (pImpl->rom.size() > 0x0149)
        {
            uint8_t ram_size = pImpl->rom[0x0149];
            size_t ram_bytes = 0;

            switch (ram_size)
            {
            case 0x00:
                ram_bytes = 0;
                break;
            case 0x01:
                ram_bytes = 2 * 1024;
                break;
            case 0x02:
                ram_bytes = 8 * 1024;
                break;
            case 0x03:
                ram_bytes = 32 * 1024;
                break;
            case 0x04:
                ram_bytes = 128 * 1024;
                break;
            case 0x05:
                ram_bytes = 64 * 1024;
                break;
            }

            if (ram_bytes > 0)
            {
                pImpl->external_ram.resize(ram_bytes, 0);
            }
        }
    }

    size_t GBMemory::getROMSize() const
    {
        return pImpl->rom.size();
    }

    MBCType GBMemory::getMBCType() const
    {
        return pImpl->mbc_type;
    }

    // === Banking Control ===
    void GBMemory::setROMBank(uint16_t bank)
    {
        pImpl->current_rom_bank = bank;
    }

    uint16_t GBMemory::getCurrentROMBank() const
    {
        return pImpl->current_rom_bank;
    }

    void GBMemory::setRAMBank(uint8_t bank)
    {
        pImpl->current_ram_bank = bank;
    }

    uint8_t GBMemory::getCurrentRAMBank() const
    {
        return pImpl->current_ram_bank;
    }

    void GBMemory::setVRAMBank(uint8_t bank)
    {
        pImpl->current_vram_bank = bank & 0x01;
    }

    uint8_t GBMemory::getCurrentVRAMBank() const
    {
        return pImpl->current_vram_bank;
    }

    void GBMemory::setWRAMBank(uint8_t bank)
    {
        if (bank >= 1 && bank <= 7)
        {
            pImpl->current_wram_bank = bank;
        }
    }

    uint8_t GBMemory::getCurrentWRAMBank() const
    {
        return pImpl->current_wram_bank;
    }

    // === RAM Enable ===
    void GBMemory::setRAMEnabled(bool enabled)
    {
        pImpl->ram_enabled = enabled;
    }

    bool GBMemory::isRAMEnabled() const
    {
        return pImpl->ram_enabled;
    }

    // === Direct Region Access ===
    const uint8_t *GBMemory::getVRAM() const
    {
        return pImpl->vram.data();
    }

    uint8_t *GBMemory::getVRAM()
    {
        return pImpl->vram.data();
    }

    const uint8_t *GBMemory::getOAM() const
    {
        return pImpl->oam.data();
    }

    uint8_t *GBMemory::getOAM()
    {
        return pImpl->oam.data();
    }

    // === DMA Operations ===
    void GBMemory::performOAMDMA(uint8_t source_high)
    {
        uint16_t source_address = static_cast<uint16_t>(source_high) << 8;

        // Copy 160 bytes to OAM
        for (size_t i = 0; i < OAM_SIZE; ++i)
        {
            pImpl->oam[i] = read(source_address + i);
        }
    }

    // === Boot ROM ===
    void GBMemory::setBootROMEnabled(bool enabled)
    {
        pImpl->boot_rom_enabled = enabled;
    }

    bool GBMemory::isBootROMEnabled() const
    {
        return pImpl->boot_rom_enabled;
    }

    // === I/O Callbacks ===
    void GBMemory::setIOReadCallback(IOReadCallback callback, void *user_data)
    {
        pImpl->io_read_callback = callback;
        pImpl->io_callback_user_data = user_data;
    }

    void GBMemory::setIOWriteCallback(IOWriteCallback callback, void *user_data)
    {
        pImpl->io_write_callback = callback;
        pImpl->io_callback_user_data = user_data;
    }

    // === PPU Integration ===
    void GBMemory::setPPU(GBZ80::GBPPU *ppu)
    {
        pImpl->ppu = ppu;
    }

    // === Debugging ===
    void GBMemory::printMemoryMap() const
    {
        std::cout << "=== Game Boy Memory Map ===" << std::endl;
        std::cout << "ROM Size: " << (pImpl->rom.size() / 1024) << " KB" << std::endl;
        std::cout << "MBC Type: ";

        switch (pImpl->mbc_type)
        {
        case MBCType::NONE:
            std::cout << "None";
            break;
        case MBCType::MBC1:
            std::cout << "MBC1";
            break;
        case MBCType::MBC2:
            std::cout << "MBC2";
            break;
        case MBCType::MBC3:
            std::cout << "MBC3";
            break;
        case MBCType::MBC5:
            std::cout << "MBC5";
            break;
        }
        std::cout << std::endl;

        std::cout << "Current ROM Bank: " << pImpl->current_rom_bank << std::endl;
        std::cout << "Current RAM Bank: " << static_cast<int>(pImpl->current_ram_bank) << std::endl;
        std::cout << "Current VRAM Bank: " << static_cast<int>(pImpl->current_vram_bank) << std::endl;
        std::cout << "Current WRAM Bank: " << static_cast<int>(pImpl->current_wram_bank) << std::endl;
        std::cout << "RAM Enabled: " << (pImpl->ram_enabled ? "Yes" : "No") << std::endl;
        std::cout << "Boot ROM: " << (pImpl->boot_rom_enabled ? "Enabled" : "Disabled") << std::endl;
        std::cout << "===========================" << std::endl;
    }

    void GBMemory::updateRTC(uint32_t cycles)
    {
        if (pImpl->mbc_type == MBCType::MBC3)
        {
            pImpl->rtc.updateByCycles(cycles);
        }
    }

    void GBMemory::writeROM(uint16_t address, uint8_t value)
    {
        // Bypass MBC logic - for testing only!
        if (address < pImpl->rom.size())
        {
            pImpl->rom[address] = value;
        }
        else if (pImpl->rom.empty() || pImpl->rom.size() < 32768)
        {
            // Ensure ROM is at least 32KB for test programs
            if (pImpl->rom.size() <= address)
            {
                pImpl->rom.resize(std::max<size_t>(32768, address + 1), 0);
            }
            pImpl->rom[address] = value;
        }
    }
