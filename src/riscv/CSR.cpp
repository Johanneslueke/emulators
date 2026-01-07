#include "CSR.hpp"
#include <array>
#include <unordered_map>
#include <utility>
#include <stdexcept>

// Implementation class definition
class CSR::Impl
{
public:
    // CSR storage - using unordered_map for sparse storage
    // Only implemented CSRs are stored
    std::unordered_map<uint16_t, uint32_t> registers;

    // 64-bit counters (split into low/high 32-bit parts)
    uint64_t cycle_counter;
    uint64_t instret_counter;
    uint64_t time_counter;
    uint64_t timer_compare;

    Impl() : registers{}, cycle_counter(0), instret_counter(0), time_counter(0), timer_compare(0xFFFFFFFFFFFFFFFFULL)
    {
        // Initialize read-only machine information registers
        registers[MVENDORID] = 0x00000000; // Non-commercial implementation
        registers[MARCHID] = 0x00000000;   // Not assigned
        registers[MIMPID] = 0x00000001;    // Version 1
        registers[MHARTID] = 0x00000000;   // Hardware thread 0

        // Initialize MISA - RV32I base ISA
        // Bit 31-30: MXL=1 (32-bit)
        // Bit 8: I extension (base integer ISA)
        registers[MISA] = 0x40000100;

        // Initialize other CSRs to zero
        registers[MSTATUS] = 0x00000000;
        registers[MTVEC] = 0x00000000;
        registers[MEPC] = 0x00000000;
        registers[MCAUSE] = 0x00000000;
        registers[MTVAL] = 0x00000000;
        registers[MIE] = 0x00000000;
        registers[MIP] = 0x00000000;
        registers[MSCRATCH] = 0x00000000;
        registers[MCOUNTEREN] = 0x00000000;
        registers[MEDELEG] = 0x00000000;
        registers[MIDELEG] = 0x00000000;
        registers[MTIMECMP] = 0xFFFFFFFF; // Initialize to max value

        // Initialize supervisor CSRs to zero
        registers[SSTATUS] = 0x00000000;
        registers[SIE] = 0x00000000;
        registers[STVEC] = 0x00000000;
        registers[SCOUNTEREN] = 0x00000000;
        registers[SSCRATCH] = 0x00000000;
        registers[SEPC] = 0x00000000;
        registers[SCAUSE] = 0x00000000;
        registers[STVAL] = 0x00000000;
        registers[SIP] = 0x00000000;
        registers[SATP] = 0x00000000;
    }
};

// CSR constructor
CSR::CSR()
    : pImpl(std::make_unique<CSR::Impl>())
{
}

// CSR destructor
CSR::~CSR() = default;

// Copy constructor
CSR::CSR(const CSR &other)
    : pImpl(std::make_unique<CSR::Impl>(*other.pImpl))
{
}

// Copy assignment
CSR &CSR::operator=(const CSR &other)
{
    if (this != &other)
    {
        *pImpl = *other.pImpl;
    }
    return *this;
}

// Move constructor
CSR::CSR(CSR &&other) noexcept
    : pImpl(std::move(other.pImpl))
{
}

// Move assignment
CSR &CSR::operator=(CSR &&other) noexcept
{
    if (this != &other)
    {
        pImpl = std::move(other.pImpl);
    }
    return *this;
}

// Read CSR value
uint32_t CSR::read(uint16_t address) const
{
    // Handle counter registers specially (64-bit values)
    switch (address)
    {
    case MCYCLE:
    case CYCLE:
        return static_cast<uint32_t>(pImpl->cycle_counter & 0xFFFFFFFF);

    case MCYCLEH:
    case CYCLEH:
        return static_cast<uint32_t>(pImpl->cycle_counter >> 32);

    case MINSTRET:
    case INSTRET:
        return static_cast<uint32_t>(pImpl->instret_counter & 0xFFFFFFFF);

    case MINSTRETH:
    case INSTRETH:
        return static_cast<uint32_t>(pImpl->instret_counter >> 32);

    case TIME:
        // TIME returns same as CYCLE for simplicity
        return static_cast<uint32_t>(pImpl->cycle_counter & 0xFFFFFFFF);

    case TIMEH:
        return static_cast<uint32_t>(pImpl->cycle_counter >> 32);

    default:
        // Standard CSR registers
        auto it = pImpl->registers.find(address);
        if (it != pImpl->registers.end())
        {
            return it->second;
        }
        // Return 0 for unimplemented CSRs
        return 0;
    }
}

// Write CSR value
void CSR::write(uint16_t address, uint32_t value)
{
    // Check if valid address
    if (!isValidAddress(address))
    {
        return; // Silently ignore writes to invalid/unimplemented registers
    }

    // Check if read-only
    if (isReadOnly(address))
    {
        return; // Silently ignore writes to read-only registers
    }

    // Handle counter registers specially
    switch (address)
    {
    case MCYCLE:
        pImpl->cycle_counter = (pImpl->cycle_counter & 0xFFFFFFFF00000000ULL) | value;
        return;

    case MCYCLEH:
        pImpl->cycle_counter = (pImpl->cycle_counter & 0x00000000FFFFFFFFULL) | (static_cast<uint64_t>(value) << 32);
        return;

    case MINSTRET:
        pImpl->instret_counter = (pImpl->instret_counter & 0xFFFFFFFF00000000ULL) | value;
        return;

    case MINSTRETH:
        pImpl->instret_counter = (pImpl->instret_counter & 0x00000000FFFFFFFFULL) | (static_cast<uint64_t>(value) << 32);
        return;

    default:
        // Standard CSR registers
        pImpl->registers[address] = value;
        break;
    }
}

// Set bits in CSR (read-modify-write with OR)
uint32_t CSR::setBits(uint16_t address, uint32_t mask)
{
    uint32_t old_value = read(address);
    write(address, old_value | mask);
    return old_value;
}

// Clear bits in CSR (read-modify-write with AND NOT)
uint32_t CSR::clearBits(uint16_t address, uint32_t mask)
{
    uint32_t old_value = read(address);
    write(address, old_value & ~mask);
    return old_value;
}

// Increment cycle counter
void CSR::incrementCycle()
{
    pImpl->cycle_counter++;
}

// Increment instruction retired counter
void CSR::incrementInstret()
{
    pImpl->instret_counter++;
}

// Check if CSR address is valid
bool CSR::isValidAddress(uint16_t address)
{
    // Check against known CSR addresses
    switch (address)
    {
    // Machine Information Registers
    case MVENDORID:
    case MARCHID:
    case MIMPID:
    case MHARTID:

    // Machine Trap Setup
    case MSTATUS:
    case MISA:
    case MEDELEG:
    case MIDELEG:
    case MIE:
    case MTVEC:
    case MCOUNTEREN:

    // Machine Trap Handling
    case MSCRATCH:
    case MEPC:
    case MCAUSE:
    case MTVAL:
    case MIP:

    // Machine Memory-Mapped
    case MTIMECMP:

    // Supervisor Trap Setup
    case SSTATUS:
    case SIE:
    case STVEC:
    case SCOUNTEREN:

    // Supervisor Trap Handling
    case SSCRATCH:
    case SEPC:
    case SCAUSE:
    case STVAL:
    case SIP:

    // Supervisor Protection and Translation
    case SATP:

    // Machine Counter/Timers
    case MCYCLE:
    case MINSTRET:
    case MCYCLEH:
    case MINSTRETH:

    // User Counter/Timers
    case CYCLE:
    case TIME:
    case INSTRET:
    case CYCLEH:
    case TIMEH:
    case INSTRETH:
        return true;

    default:
        return false;
    }
}

// Check if CSR is read-only
bool CSR::isReadOnly(uint16_t address)
{
    // Machine information registers are read-only
    if (address == MVENDORID || address == MARCHID ||
        address == MIMPID || address == MHARTID || address == MISA)
    {
        return true;
    }

    // User counter/timer registers are read-only (addresses 0xCxx)
    // Top 2 bits = 11 indicates read-only
    if ((address & 0xC00) == 0xC00)
    {
        return true;
    }

    return false;
}

// Get minimum privilege level required to access CSR
uint8_t CSR::getMinPrivilege(uint16_t address)
{
    // CSR address bits [9:8] encode minimum privilege level
    // 00 = User (0), 01 = Supervisor (1), 11 = Machine (3)
    return (address >> 8) & 0x3;
}

// Check if CSR access is allowed at given privilege level
bool CSR::isAccessAllowed(uint16_t address, uint8_t privilege_level)
{
    uint8_t min_priv = getMinPrivilege(address);

    // Special case: User counters (0xCxx) accessible from any mode
    if ((address & 0xC00) == 0xC00)
    {
        return true;
    }

    // Privilege levels: 0=User, 1=Supervisor, 3=Machine
    // Machine mode (3) can access everything
    if (privilege_level == 3)
    {
        return true;
    }

    // Supervisor mode (1) can access U and S CSRs
    if (privilege_level == 1 && min_priv <= 1)
    {
        return true;
    }

    // User mode (0) can only access U CSRs
    if (privilege_level == 0 && min_priv == 0)
    {
        return true;
    }

    return false;
}

// Get current time counter
uint64_t CSR::getTime() const
{
    return pImpl->time_counter;
}

// Increment time counter
void CSR::incrementTime()
{
    pImpl->time_counter++;
}

// Set time counter (for real-time timer mode)
void CSR::setTime(uint64_t value)
{
    pImpl->time_counter = value;
}

// Set timer compare value
void CSR::setTimerCompare(uint64_t value)
{
    pImpl->timer_compare = value;
}
