#ifndef MEMORY_UTILS_HPP
#define MEMORY_UTILS_HPP

#include <cstdint>
#include <cstddef>
#include <array>
#include <type_traits>

// Template-based memory access utilities
template <typename T>
concept MemoryType = std::is_same_v<T, uint8_t> || std::is_same_v<T, uint16_t> || std::is_same_v<T, uint32_t>;

// Generic memory read with endianness handling
template <typename T, typename MemoryArray>
    requires MemoryType<T>
inline T readMemory(const MemoryArray &memory, uint32_t address)
{
    if constexpr (std::is_same_v<T, uint8_t>)
    {
        return memory[address];
    }
    else if constexpr (std::is_same_v<T, uint16_t>)
    {
        // Little-endian 16-bit read
        return static_cast<uint16_t>(memory[address]) |
               (static_cast<uint16_t>(memory[address + 1]) << 8);
    }
    else if constexpr (std::is_same_v<T, uint32_t>)
    {
        // Little-endian 32-bit read
        return static_cast<uint32_t>(memory[address]) |
               (static_cast<uint32_t>(memory[address + 1]) << 8) |
               (static_cast<uint32_t>(memory[address + 2]) << 16) |
               (static_cast<uint32_t>(memory[address + 3]) << 24);
    }
}

// Generic memory write with endianness handling
template <typename T, typename MemoryArray>
    requires MemoryType<T>
inline void writeMemory(MemoryArray &memory, uint32_t address, T value)
{
    if constexpr (std::is_same_v<T, uint8_t>)
    {
        memory[address] = value;
    }
    else if constexpr (std::is_same_v<T, uint16_t>)
    {
        // Little-endian 16-bit write
        memory[address] = static_cast<uint8_t>(value & 0xFF);
        memory[address + 1] = static_cast<uint8_t>((value >> 8) & 0xFF);
    }
    else if constexpr (std::is_same_v<T, uint32_t>)
    {
        // Little-endian 32-bit write
        memory[address] = static_cast<uint8_t>(value & 0xFF);
        memory[address + 1] = static_cast<uint8_t>((value >> 8) & 0xFF);
        memory[address + 2] = static_cast<uint8_t>((value >> 16) & 0xFF);
        memory[address + 3] = static_cast<uint8_t>((value >> 24) & 0xFF);
    }
}

// Compile-time size calculation
template <typename T>
constexpr size_t memoryAccessSize()
{
    return sizeof(T);
}

// Bounds checking helper
template <typename T, typename MemoryArray>
inline bool isAddressValid(const MemoryArray &memory, uint32_t address)
{
    return (address + sizeof(T) - 1) < memory.size();
}

// Sign-extension helper template
template <typename From, typename To>
    requires(std::is_integral_v<From> && std::is_integral_v<To> && sizeof(From) < sizeof(To))
constexpr To signExtend(From value)
{
    // Create a type that matches the input size for sign extension
    using SignedFrom = std::make_signed_t<From>;
    using SignedTo = std::make_signed_t<To>;

    // Cast to signed, then extend, then cast to destination type
    return static_cast<To>(static_cast<SignedTo>(static_cast<SignedFrom>(value)));
}

// Zero-extension is just a regular cast, but we provide it for symmetry
template <typename From, typename To>
    requires(std::is_integral_v<From> && std::is_integral_v<To> && sizeof(From) <= sizeof(To))
constexpr To zeroExtend(From value)
{
    return static_cast<To>(value);
}

#endif // MEMORY_UTILS_HPP
