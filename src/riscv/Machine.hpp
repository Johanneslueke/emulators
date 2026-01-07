#ifndef MACHINE_HPP
#define MACHINE_HPP

#include "memory_utils.hpp"
#include <memory>
#include <array>
#include <cstdint>

#ifdef ENABLE_REALTIME_TIMER
#include <thread>
#include <atomic>
#include <mutex>
#include <chrono>
#endif

// Forward declarations
class CSR;

// RISC-V Privilege Modes
enum class PrivilegeMode : uint8_t
{
    User = 0,       // U-mode (least privileged)
    Supervisor = 1, // S-mode
    Machine = 3     // M-mode (most privileged)
};

// RISC-V Exception Causes (bit 31 = 0)
namespace ExceptionCause
{
    constexpr uint32_t INSTRUCTION_ADDRESS_MISALIGNED = 0;
    constexpr uint32_t INSTRUCTION_ACCESS_FAULT = 1;
    constexpr uint32_t ILLEGAL_INSTRUCTION = 2;
    constexpr uint32_t BREAKPOINT = 3;
    constexpr uint32_t LOAD_ADDRESS_MISALIGNED = 4;
    constexpr uint32_t LOAD_ACCESS_FAULT = 5;
    constexpr uint32_t STORE_AMO_ADDRESS_MISALIGNED = 6;
    constexpr uint32_t STORE_AMO_ACCESS_FAULT = 7;
    constexpr uint32_t ECALL_FROM_U_MODE = 8;
    constexpr uint32_t ECALL_FROM_S_MODE = 9;
    constexpr uint32_t ECALL_FROM_M_MODE = 11;
    constexpr uint32_t INSTRUCTION_PAGE_FAULT = 12;
    constexpr uint32_t LOAD_PAGE_FAULT = 13;
    constexpr uint32_t STORE_AMO_PAGE_FAULT = 15;
}

// RISC-V Interrupt Causes (bit 31 = 1)
namespace InterruptCause
{
    constexpr uint32_t USER_SOFTWARE = 0 | 0x80000000;
    constexpr uint32_t SUPERVISOR_SOFTWARE = 1 | 0x80000000;
    constexpr uint32_t MACHINE_SOFTWARE = 3 | 0x80000000;
    constexpr uint32_t USER_TIMER = 4 | 0x80000000;
    constexpr uint32_t SUPERVISOR_TIMER = 5 | 0x80000000;
    constexpr uint32_t MACHINE_TIMER = 7 | 0x80000000;
    constexpr uint32_t USER_EXTERNAL = 8 | 0x80000000;
    constexpr uint32_t SUPERVISOR_EXTERNAL = 9 | 0x80000000;
    constexpr uint32_t MACHINE_EXTERNAL = 11 | 0x80000000;
}

// Interrupt bit positions (for MIE/MIP/SIE/SIP)
namespace InterruptBit
{
    constexpr uint32_t USIP = 0;  // User software interrupt
    constexpr uint32_t SSIP = 1;  // Supervisor software interrupt
    constexpr uint32_t MSIP = 3;  // Machine software interrupt
    constexpr uint32_t UTIP = 4;  // User timer interrupt
    constexpr uint32_t STIP = 5;  // Supervisor timer interrupt
    constexpr uint32_t MTIP = 7;  // Machine timer interrupt
    constexpr uint32_t UEIP = 8;  // User external interrupt
    constexpr uint32_t SEIP = 9;  // Supervisor external interrupt
    constexpr uint32_t MEIP = 11; // Machine external interrupt
}

// Machine class using PIMPL pattern
class Machine
{
private:
    // Forward declaration of implementation class
    class Impl;
    std::unique_ptr<Impl> pImpl;

public:
    // Constructor and destructor
    Machine();
    ~Machine();

    // Copy and move operations
    Machine(const Machine &other);
    Machine &operator=(const Machine &other);
    Machine(Machine &&other) noexcept;
    Machine &operator=(Machine &&other) noexcept;

    // PC access
    uint32_t getPC() const;
    void setPC(uint32_t value);

    // SP access
    uint32_t getSP() const;
    void setSP(uint32_t value);

    // Register access (x0 is hardwired to 0)
    uint32_t readRegister(uint32_t reg) const;
    void writeRegister(uint32_t reg, uint32_t value);

    // Memory access - raw byte access
    uint8_t readMemoryByte(uint32_t address) const;
    void writeMemoryByte(uint32_t address, uint8_t value);

    // Storage access
    uint8_t readStorageByte(uint32_t address) const;
    void writeStorageByte(uint32_t address, uint8_t value);

    // CSR (Control and Status Register) access
    uint32_t readCSR(uint16_t address) const;
    void writeCSR(uint16_t address, uint32_t value);
    uint32_t setCSRBits(uint16_t address, uint32_t mask);
    uint32_t clearCSRBits(uint16_t address, uint32_t mask);
    void incrementCycle();
    void incrementInstret();

    // Direct CSR object access (for timer and advanced operations)
    CSR &getCSR();
    const CSR &getCSR() const;

    // Privilege mode management
    PrivilegeMode getPrivilegeMode() const;
    void setPrivilegeMode(PrivilegeMode mode);

    // Trap handling
    void takeTrap(uint32_t cause, uint32_t tval);
    void returnFromTrap();

    // Interrupt management
    bool hasPendingInterrupt(uint32_t &cause) const;
    void checkAndHandleInterrupts();
    void setInterruptPending(uint32_t bit);
    void clearInterruptPending(uint32_t bit);

    // Exception raising
    void raiseException(uint32_t cause, uint32_t tval);

#ifdef ENABLE_REALTIME_TIMER
    // Real-time timer control (experimental)
    void startRealtimeTimer(uint64_t frequency_hz = 1000000); // 1 MHz default
    void stopRealtimeTimer();
    bool isRealtimeTimerRunning() const;
#endif

    // Template-based memory read using utilities
    template <typename T>
        requires MemoryType<T>
    T readMem(uint32_t address) const;

    // Template-based memory write using utilities
    template <typename T>
        requires MemoryType<T>
    void writeMem(uint32_t address, T value);

    // Check if memory access is valid
    template <typename T = uint8_t>
    bool isMemoryAccessValid(uint32_t address) const;

    // return the memory layout size
    static constexpr size_t getTotalMemorySize();

    // return the memory layout
    static constexpr size_t getMemoryRegionOffset(const char *region_name);
    static constexpr size_t getMemoryRegionSize(const char *region_name);

    // return the memory layout names
    static const std::array<const char *, 4> &getMemoryRegionNames();

    // direct memory access
    const uint8_t &operator[](size_t index) const;
    uint8_t &operator[](size_t index);
};

// Template method specializations (declared here, defined in Machine.cpp)
template <>
uint8_t Machine::readMem<uint8_t>(uint32_t address) const;

template <>
uint16_t Machine::readMem<uint16_t>(uint32_t address) const;

template <>
uint32_t Machine::readMem<uint32_t>(uint32_t address) const;

template <>
void Machine::writeMem<uint8_t>(uint32_t address, uint8_t value);

template <>
void Machine::writeMem<uint16_t>(uint32_t address, uint16_t value);

template <>
void Machine::writeMem<uint32_t>(uint32_t address, uint32_t value);

template <>
bool Machine::isMemoryAccessValid<uint8_t>(uint32_t address) const;

template <>
bool Machine::isMemoryAccessValid<uint16_t>(uint32_t address) const;

template <>
bool Machine::isMemoryAccessValid<uint32_t>(uint32_t address) const;

#endif // MACHINE_HPP
