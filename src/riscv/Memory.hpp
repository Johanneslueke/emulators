#ifndef MEMORY_HPP
#define MEMORY_HPP

#include <array>
#include <cstdint>
#include <cstddef>
#include <memory>

// Memory subsystem for the RISC-V virtual machine
// Manages unified address space with multiple memory regions
class Memory
{
public:
    // Memory size constants
    static constexpr size_t MEMORY_SIZE = 16 * 1024 * 1024;      // 16 MB - Main RAM
    static constexpr size_t VIDEO_MEMORY_SIZE = 8 * 1024 * 1024; // 8 MB - Video RAM
    static constexpr size_t ROM_SIZE = 256 * 1024;               // 256 KB - EPROM/Flash (boot firmware)
    static constexpr size_t IO_MEMORY_SIZE = 256 * 1024;         // 256 KB - Memory-mapped I/O

    // Memory region offsets for unified addressing
    static constexpr size_t VIDEO_MEMORY_OFFSET = MEMORY_SIZE;
    static constexpr size_t ROM_OFFSET = VIDEO_MEMORY_OFFSET + VIDEO_MEMORY_SIZE;
    static constexpr size_t IO_MEMORY_OFFSET = ROM_OFFSET + ROM_SIZE;
    static constexpr size_t TOTAL_ADDRESSABLE = IO_MEMORY_OFFSET + IO_MEMORY_SIZE;

    // Constructor
    Memory();

    // Destructor
    ~Memory();

    // Copy constructor
    Memory(const Memory &other);

    // Copy assignment
    Memory &operator=(const Memory &other);

    // Move constructor
    Memory(Memory &&other) noexcept;

    // Move assignment
    Memory &operator=(Memory &&other) noexcept;

    // Unified memory access operators
    const uint8_t &operator[](size_t index) const;
    uint8_t &operator[](size_t index);

    // Size method for compatibility with memory_utils.hpp templates
    constexpr size_t size() const { return TOTAL_ADDRESSABLE; }

    // Direct access to specific memory regions (for specialized operations)
    std::array<uint8_t, MEMORY_SIZE> &getMainMemory();
    const std::array<uint8_t, MEMORY_SIZE> &getMainMemory() const;

    std::array<uint8_t, VIDEO_MEMORY_SIZE> &getVideoMemory();
    const std::array<uint8_t, VIDEO_MEMORY_SIZE> &getVideoMemory() const;

    std::array<uint8_t, ROM_SIZE> &getROM();
    const std::array<uint8_t, ROM_SIZE> &getROM() const;

    std::array<uint8_t, IO_MEMORY_SIZE> &getIOMemory();
    const std::array<uint8_t, IO_MEMORY_SIZE> &getIOMemory() const;

private:
    // PIMPL forward declaration
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

#endif // MEMORY_HPP
