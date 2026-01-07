#ifndef GB_MBC_HPP
#define GB_MBC_HPP

#include "Cartridge.hpp"
#include "RTC.hpp"
#include <cstdint>
#include <memory>
#include <vector>

namespace GBZ80
{
    // Memory Bank Controller base interface
    class MBC
    {
    public:
        MBC(const Cartridge &cartridge);
        virtual ~MBC() = default;

        // Read from ROM/RAM address space (0x0000-0x7FFF for ROM, 0xA000-0xBFFF for RAM)
        virtual uint8_t read(uint16_t address) const;

        // Write to ROM/RAM address space (for bank selection and RAM access)
        virtual void write(uint16_t address, uint8_t value);

        // Get current ROM bank
        virtual uint16_t getCurrentROMBank() const { return current_rom_bank_; }

        // Get current RAM bank
        virtual uint16_t getCurrentRAMBank() const { return current_ram_bank_; }

        // Check if RAM is enabled
        virtual bool isRAMEnabled() const { return ram_enabled_; }

        // Update MBC state (for RTC, etc.)
        virtual void update(uint32_t cycles) {}

    protected:
        const Cartridge &cartridge_;
        std::vector<uint8_t> &ram_data_;
        uint16_t current_rom_bank_;
        uint16_t current_ram_bank_;
        bool ram_enabled_;
        uint16_t rom_bank_count_;
        uint16_t ram_bank_count_;

        // Helper functions
        uint8_t readROM(uint16_t address) const;
        uint8_t readRAM(uint16_t address) const;
        void writeRAM(uint16_t address, uint8_t value);
    };

    // MBC0: No banking (32KB ROM max, no RAM)
    class MBC0 : public MBC
    {
    public:
        MBC0(const Cartridge &cartridge);

        uint8_t read(uint16_t address) const override;
        void write(uint16_t address, uint8_t value) override;
    };

    // MBC1: 2MB ROM (125 banks) and up to 32KB RAM (4 banks)
    class MBC1 : public MBC
    {
    public:
        MBC1(const Cartridge &cartridge);

        uint8_t read(uint16_t address) const override;
        void write(uint16_t address, uint8_t value) override;

    private:
        uint8_t ram_bank_mode_; // 0 = ROM bank mode, 1 = RAM bank mode

        void updateROMBank();
        void updateRAMBank();
    };

    // MBC3: 2MB ROM (125 banks), 32KB RAM (4 banks), and Real-Time Clock
    class MBC3 : public MBC
    {
    public:
        MBC3(const Cartridge &cartridge);

        uint8_t read(uint16_t address) const override;
        void write(uint16_t address, uint8_t value) override;

        // Update RTC with CPU cycles
        void update(uint32_t cycles) override;

        // RTC access
        RTC &getRTC() { return rtc_; }
        const RTC &getRTC() const { return rtc_; }

    private:
        RTC rtc_;
        uint8_t rtc_register_; // Currently selected RTC register (0x08-0x0C)
        bool rtc_latch_;       // RTC latch state

        void updateROMBank();
        void updateRAMBank();
    };

    // MBC5: 8MB ROM (512 banks), 128KB RAM (16 banks)
    class MBC5 : public MBC
    {
    public:
        MBC5(const Cartridge &cartridge);

        uint8_t read(uint16_t address) const override;
        void write(uint16_t address, uint8_t value) override;

    private:
        bool rumble_enabled_; // For rumble feature

        void updateROMBank();
        void updateRAMBank();
    };

    // Factory function to create appropriate MBC based on cartridge type
    std::unique_ptr<MBC> createMBC(const Cartridge &cartridge);

} // namespace GBZ80

#endif // GB_MBC_HPP
