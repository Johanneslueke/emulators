#ifndef GBMEMORY_HPP
#define GBMEMORY_HPP

#include <cstdint>
#include <memory>
#include <vector>

// Forward declarations
namespace GBZ80
{
    class GBPPU;
}

// Game Boy Memory Map:
// 0x0000-0x3FFF : ROM Bank 0 (16KB) - Fixed
// 0x4000-0x7FFF : ROM Bank 1-N (16KB) - Switchable
// 0x8000-0x9FFF : VRAM (8KB) - Switchable in GBC
// 0xA000-0xBFFF : External RAM (8KB) - Switchable
// 0xC000-0xCFFF : WRAM Bank 0 (4KB) - Fixed
// 0xD000-0xDFFF : WRAM Bank 1-7 (4KB) - Switchable in GBC
// 0xE000-0xFDFF : Echo RAM (mirror of C000-DDFF)
// 0xFE00-0xFE9F : OAM (Sprite Attribute Table - 160 bytes)
// 0xFEA0-0xFEFF : Unusable
// 0xFF00-0xFF7F : I/O Registers
// 0xFF80-0xFFFE : HRAM (High RAM - 127 bytes)
// 0xFFFF        : IE Register (Interrupt Enable)

// Memory Bank Controller types
enum class MBCType
{
    NONE, // No MBC (32KB ROM max)
    MBC1, // Up to 2MB ROM, 32KB RAM
    MBC2, // Up to 256KB ROM, 512x4 bits RAM
    MBC3, // Up to 2MB ROM, 32KB RAM, RTC
    MBC5  // Up to 8MB ROM, 128KB RAM
};

class GBMemory
{
private:
    class Impl;
    std::unique_ptr<Impl> pImpl;

public:
    // Memory size constants
    static constexpr size_t ROM_BANK_SIZE = 16 * 1024;         // 16KB per bank
    static constexpr size_t VRAM_SIZE = 8 * 1024;              // 8KB (16KB in GBC with 2 banks)
    static constexpr size_t EXTERNAL_RAM_BANK_SIZE = 8 * 1024; // 8KB per bank
    static constexpr size_t WRAM_BANK_SIZE = 4 * 1024;         // 4KB per bank
    static constexpr size_t OAM_SIZE = 160;                    // 160 bytes
    static constexpr size_t HRAM_SIZE = 127;                   // 127 bytes

    // Memory regions (addresses)
    static constexpr uint16_t ROM_BANK_0_START = 0x0000;
    static constexpr uint16_t ROM_BANK_0_END = 0x3FFF;
    static constexpr uint16_t ROM_BANK_N_START = 0x4000;
    static constexpr uint16_t ROM_BANK_N_END = 0x7FFF;
    static constexpr uint16_t VRAM_START = 0x8000;
    static constexpr uint16_t VRAM_END = 0x9FFF;
    static constexpr uint16_t EXTERNAL_RAM_START = 0xA000;
    static constexpr uint16_t EXTERNAL_RAM_END = 0xBFFF;
    static constexpr uint16_t WRAM_BANK_0_START = 0xC000;
    static constexpr uint16_t WRAM_BANK_0_END = 0xCFFF;
    static constexpr uint16_t WRAM_BANK_N_START = 0xD000;
    static constexpr uint16_t WRAM_BANK_N_END = 0xDFFF;
    static constexpr uint16_t ECHO_RAM_START = 0xE000;
    static constexpr uint16_t ECHO_RAM_END = 0xFDFF;
    static constexpr uint16_t OAM_START = 0xFE00;
    static constexpr uint16_t OAM_END = 0xFE9F;
    static constexpr uint16_t UNUSABLE_START = 0xFEA0;
    static constexpr uint16_t UNUSABLE_END = 0xFEFF;
    static constexpr uint16_t IO_START = 0xFF00;
    static constexpr uint16_t IO_END = 0xFF7F;
    static constexpr uint16_t HRAM_START = 0xFF80;
    static constexpr uint16_t HRAM_END = 0xFFFE;
    static constexpr uint16_t IE_REGISTER = 0xFFFF;

    // Constructor and destructor
    GBMemory();
    ~GBMemory();

    // Copy constructor and assignment
    GBMemory(const GBMemory &other);
    GBMemory &operator=(const GBMemory &other);

    // Move constructor and assignment
    GBMemory(GBMemory &&other) noexcept;
    GBMemory &operator=(GBMemory &&other) noexcept;

    // === Basic Memory Access ===
    uint8_t read(uint16_t address) const;
    void write(uint16_t address, uint8_t value);

    // Index accessor (calls read/write to preserve banking logic)
    const uint8_t operator[](uint16_t address) const;
    // uint8_t &operator[](uint16_t address);

    // Note: Non-const operator[] not provided to prevent bypassing write logic
    // Use write() method instead for modifications

    // 16-bit read/write (little-endian)
    uint16_t read16(uint16_t address) const;
    void write16(uint16_t address, uint16_t value);

    // === ROM Management ===
    void loadROM(const std::vector<uint8_t> &rom_data);
    size_t getROMSize() const;
    MBCType getMBCType() const;

    // === Banking Control ===
    void setROMBank(uint16_t bank);
    uint16_t getCurrentROMBank() const;

    void setRAMBank(uint8_t bank);
    uint8_t getCurrentRAMBank() const;

    void setVRAMBank(uint8_t bank); // GBC only
    uint8_t getCurrentVRAMBank() const;

    void setWRAMBank(uint8_t bank); // GBC only
    uint8_t getCurrentWRAMBank() const;

    // === RAM Enable ===
    void setRAMEnabled(bool enabled);
    bool isRAMEnabled() const;

    // === Direct Region Access (for PPU/DMA) ===
    const uint8_t *getVRAM() const;
    uint8_t *getVRAM();

    const uint8_t *getOAM() const;
    uint8_t *getOAM();

    // === Direct ROM Write (for testing/development) ===
    // Bypass MBC logic to write directly to ROM - use only for testing!
    void writeROM(uint16_t address, uint8_t value);

    // === DMA Operations ===
    void performOAMDMA(uint8_t source_high);

    // === Boot ROM ===
    void setBootROMEnabled(bool enabled);
    bool isBootROMEnabled() const;

    // === I/O Register Callbacks ===
    // These allow the VM to intercept I/O register reads/writes
    using IOReadCallback = uint8_t (*)(uint16_t address, void *user_data);
    using IOWriteCallback = void (*)(uint16_t address, uint8_t value, void *user_data);

    void setIOReadCallback(IOReadCallback callback, void *user_data);
    void setIOWriteCallback(IOWriteCallback callback, void *user_data);

    // === PPU Integration ===
    // Set PPU pointer for VRAM/OAM access delegation
    void setPPU(GBZ80::GBPPU *ppu);

    // === RTC Integration (for MBC3) ===
    void updateRTC(uint32_t cycles);

    // === Debugging ===
    void printMemoryMap() const;
};

#endif // GBMEMORY_HPP
