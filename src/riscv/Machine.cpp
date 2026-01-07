#include "Machine.hpp"
#include "Memory.hpp"
#include "CSR.hpp"
#include "memory_utils.hpp"
#include <array>
#include <cstring>
#include <utility>

// Implementation class definition
class Machine::Impl
{
public:
    // Register count constant
    static constexpr size_t REGISTER_COUNT = 32;

    // Execution state
    uint32_t pc;
    uint32_t sp;
    std::array<uint32_t, REGISTER_COUNT> registers;
    PrivilegeMode privilege_mode;

    // Memory subsystem
    Memory memory;

    // Control and Status Registers
    CSR csr;

#ifdef ENABLE_REALTIME_TIMER
    // Real-time timer thread support
    std::atomic<bool> timer_running{false};
    std::thread timer_thread;
    mutable std::mutex csr_mutex;         // Protects CSR access in threaded mode
    uint64_t timer_frequency_hz{1000000}; // 1 MHz
    std::chrono::steady_clock::time_point timer_start;
#endif

    Impl() : pc(0), sp(0), registers{}, privilege_mode(PrivilegeMode::Machine), memory{}, csr{} {}

#ifdef ENABLE_REALTIME_TIMER
    ~Impl()
    {
        // Ensure timer thread is stopped
        if (timer_running)
        {
            timer_running = false;
            if (timer_thread.joinable())
            {
                timer_thread.join();
            }
        }
    }
#endif
};

// Machine constructor
Machine::Machine()
    : pImpl(std::make_unique<Machine::Impl>())
{
}

// Machine destructor
Machine::~Machine() = default;

// Copy constructor
Machine::Machine(const Machine &other)
    : pImpl(std::make_unique<Machine::Impl>())
{
#ifdef ENABLE_REALTIME_TIMER
    // Stop the timer in the source machine before copying
    const_cast<Machine &>(other).stopRealtimeTimer();
#endif

    // Copy the state
    pImpl->pc = other.pImpl->pc;
    pImpl->sp = other.pImpl->sp;
    pImpl->registers = other.pImpl->registers;
    pImpl->memory = other.pImpl->memory;
    pImpl->csr = other.pImpl->csr;
    pImpl->privilege_mode = other.pImpl->privilege_mode;

    // Note: timer thread is not copied, starts in stopped state
}

// Copy assignment
Machine &Machine::operator=(const Machine &other)
{
    if (this != &other)
    {
#ifdef ENABLE_REALTIME_TIMER
        // Stop both timers
        stopRealtimeTimer();
        const_cast<Machine &>(other).stopRealtimeTimer();
#endif

        // Copy the state
        pImpl->pc = other.pImpl->pc;
        pImpl->sp = other.pImpl->sp;
        pImpl->registers = other.pImpl->registers;
        pImpl->memory = other.pImpl->memory;
        pImpl->csr = other.pImpl->csr;
        pImpl->privilege_mode = other.pImpl->privilege_mode;

        // Note: timer thread is not copied, stays in stopped state
    }
    return *this;
}

// Move constructor
Machine::Machine(Machine &&other) noexcept
    : pImpl(std::move(other.pImpl))
{
}

// Move assignment
Machine &Machine::operator=(Machine &&other) noexcept
{
    if (this != &other)
    {
        pImpl = std::move(other.pImpl);
    }
    return *this;
}

// PC access
uint32_t Machine::getPC() const
{
    return pImpl->pc;
}

void Machine::setPC(uint32_t value)
{
    pImpl->pc = value;
}

// SP access
uint32_t Machine::getSP() const
{
    return pImpl->sp;
}

void Machine::setSP(uint32_t value)
{
    pImpl->sp = value;
}

// Register access (x0 is hardwired to 0)
uint32_t Machine::readRegister(uint32_t reg) const
{
    return (reg == 0) ? 0 : pImpl->registers[reg];
}

void Machine::writeRegister(uint32_t reg, uint32_t value)
{
    if (reg != 0)
    {
        pImpl->registers[reg] = value;
    }
}

// Memory access - raw byte access
uint8_t Machine::readMemoryByte(uint32_t address) const
{
    if (address < Memory::TOTAL_ADDRESSABLE)
    {
        return pImpl->memory[address];
    }
    return 0;
}

void Machine::writeMemoryByte(uint32_t address, uint8_t value)
{
    if (address < Memory::TOTAL_ADDRESSABLE)
    {
        pImpl->memory[address] = value;
    }
}

// ROM/EPROM access (read-only in typical use, but writable for loading firmware)
uint8_t Machine::readStorageByte(uint32_t address) const
{
    if (address < Memory::ROM_SIZE)
    {
        return pImpl->memory.getROM()[address];
    }
    return 0;
}

void Machine::writeStorageByte(uint32_t address, uint8_t value)
{
    if (address < Memory::ROM_SIZE)
    {
        pImpl->memory.getROM()[address] = value;
    }
}

// CSR (Control and Status Register) access
uint32_t Machine::readCSR(uint16_t address) const
{
#ifdef ENABLE_REALTIME_TIMER
    if (pImpl->timer_running)
    {
        std::lock_guard<std::mutex> lock(pImpl->csr_mutex);
        return pImpl->csr.read(address);
    }
#endif
    return pImpl->csr.read(address);
}

void Machine::writeCSR(uint16_t address, uint32_t value)
{
#ifdef ENABLE_REALTIME_TIMER
    if (pImpl->timer_running)
    {
        std::lock_guard<std::mutex> lock(pImpl->csr_mutex);
        pImpl->csr.write(address, value);
        return;
    }
#endif
    pImpl->csr.write(address, value);
}

uint32_t Machine::setCSRBits(uint16_t address, uint32_t mask)
{
    return pImpl->csr.setBits(address, mask);
}

uint32_t Machine::clearCSRBits(uint16_t address, uint32_t mask)
{
    return pImpl->csr.clearBits(address, mask);
}

void Machine::incrementCycle()
{
    pImpl->csr.incrementCycle();
}

void Machine::incrementInstret()
{
    pImpl->csr.incrementInstret();
}

// Direct CSR object access
CSR &Machine::getCSR()
{
    return pImpl->csr;
}

const CSR &Machine::getCSR() const
{
    return pImpl->csr;
}

// Privilege mode management
PrivilegeMode Machine::getPrivilegeMode() const
{
    return pImpl->privilege_mode;
}

void Machine::setPrivilegeMode(PrivilegeMode mode)
{
    pImpl->privilege_mode = mode;
}

// Trap handling
void Machine::takeTrap(uint32_t cause, uint32_t tval)
{
    bool is_interrupt = (cause & 0x80000000) != 0;
    uint32_t exception_code = cause & 0x7FFFFFFF;

    // Determine if trap should be delegated to S-mode
    bool delegate_to_s = false;

    // Check delegation if not already in M-mode
    if (pImpl->privilege_mode != PrivilegeMode::Machine)
    {
        uint32_t deleg_reg = is_interrupt ? readCSR(CSR::MIDELEG) : readCSR(CSR::MEDELEG);
        uint32_t deleg_bit = (exception_code < 32) ? (1U << exception_code) : 0;

        if ((deleg_reg & deleg_bit) != 0)
        {
            delegate_to_s = true;
        }
    }

    if (delegate_to_s)
    {
        // Delegate to Supervisor mode
        writeCSR(CSR::SEPC, pImpl->pc);
        writeCSR(CSR::SCAUSE, cause);
        writeCSR(CSR::STVAL, tval);

        // Update SSTATUS (simplified - use SPP and SPIE bits)
        uint32_t sstatus = readCSR(CSR::SSTATUS);
        uint32_t current_priv = static_cast<uint32_t>(pImpl->privilege_mode);

        // SPP (bit 8) saves previous privilege (0=User, 1=Supervisor)
        sstatus = (sstatus & ~0x100) | ((current_priv & 1) << 8);

        // SPIE (bit 5) saves SIE (bit 1)
        uint32_t sie = (sstatus >> 1) & 1;
        sstatus = (sstatus & ~0x20) | (sie << 5);

        // Clear SIE (disable interrupts)
        sstatus &= ~0x2;

        writeCSR(CSR::SSTATUS, sstatus);

        // Switch to supervisor mode
        pImpl->privilege_mode = PrivilegeMode::Supervisor;

        // Jump to supervisor trap handler
        uint32_t stvec = readCSR(CSR::STVEC);
        uint32_t mode = stvec & 0x3;
        uint32_t base = stvec & ~0x3;

        if (mode == 1 && is_interrupt)
        {
            // Vectored mode for interrupts
            pImpl->pc = base + (exception_code * 4);
        }
        else
        {
            // Direct mode (or exceptions in vectored mode)
            pImpl->pc = base;
        }
    }
    else
    {
        // Trap to Machine mode
        writeCSR(CSR::MEPC, pImpl->pc);
        writeCSR(CSR::MCAUSE, cause);
        writeCSR(CSR::MTVAL, tval);

        // Update MSTATUS
        uint32_t mstatus = readCSR(CSR::MSTATUS);

        // Save current privilege mode to MPP field (bits 11-12)
        uint32_t current_priv = static_cast<uint32_t>(pImpl->privilege_mode);
        mstatus = (mstatus & ~0x1800) | (current_priv << 11);

        // Save current MIE to MPIE (bit 7 = bit 3)
        uint32_t mie = (mstatus >> 3) & 1;
        mstatus = (mstatus & ~0x80) | (mie << 7);

        // Clear MIE (disable interrupts)
        mstatus &= ~0x8;

        writeCSR(CSR::MSTATUS, mstatus);

        // Switch to machine mode
        pImpl->privilege_mode = PrivilegeMode::Machine;

        // Jump to trap handler (MTVEC)
        uint32_t mtvec = readCSR(CSR::MTVEC);
        uint32_t mode = mtvec & 0x3;
        uint32_t base = mtvec & ~0x3;

        if (mode == 1 && is_interrupt)
        {
            // Vectored mode for interrupts: BASE + 4*cause
            pImpl->pc = base + (exception_code * 4);
        }
        else
        {
            // Direct mode (or exceptions in vectored mode)
            pImpl->pc = base;
        }
    }
}

void Machine::returnFromTrap()
{
    // Read MSTATUS to restore privilege
    uint32_t mstatus = readCSR(CSR::MSTATUS);

    // Restore privilege mode from MPP field (bits 11-12)
    uint32_t mpp = (mstatus >> 11) & 0x3;
    pImpl->privilege_mode = static_cast<PrivilegeMode>(mpp);

    // Set MPP to User mode (0)
    mstatus = (mstatus & ~0x1800);

    // Restore MIE from MPIE (bit 3 = bit 7)
    uint32_t mpie = (mstatus >> 7) & 1;
    mstatus = (mstatus & ~0x8) | (mpie << 3);

    // Set MPIE to 1
    mstatus |= 0x80;

    writeCSR(CSR::MSTATUS, mstatus);

    // Return to MEPC
    pImpl->pc = readCSR(CSR::MEPC);
}

// Check if there's a pending interrupt that should be taken
bool Machine::hasPendingInterrupt(uint32_t &cause) const
{
    uint32_t mip = readCSR(CSR::MIP);
    uint32_t mie = readCSR(CSR::MIE);
    uint32_t mstatus = readCSR(CSR::MSTATUS);

    // Check if interrupts are globally enabled for current privilege mode
    bool interrupts_enabled = false;
    uint32_t enabled_interrupts = 0;

    if (pImpl->privilege_mode == PrivilegeMode::Machine)
    {
        interrupts_enabled = (mstatus & 0x8) != 0; // MIE bit
        enabled_interrupts = mie;                  // Use MIE for machine mode
    }
    else if (pImpl->privilege_mode == PrivilegeMode::Supervisor)
    {
        uint32_t sstatus = readCSR(CSR::SSTATUS);
        interrupts_enabled = (sstatus & 0x2) != 0; // SIE bit

        // In S-mode, use SIE register for supervisor interrupts
        uint32_t sie = readCSR(CSR::SIE);
        enabled_interrupts = sie; // Use SIE for supervisor mode
    }
    else // User mode
    {
        interrupts_enabled = true; // Always enabled in U-mode
        enabled_interrupts = mie;  // Use MIE in user mode
    }

    if (!interrupts_enabled)
    {
        return false;
    }

    // Get enabled and pending interrupts
    uint32_t pending = mip & enabled_interrupts;

    if (pending == 0)
    {
        return false;
    }

    // Priority order (highest to lowest):
    // MEI(11), MSI(3), MTI(7), SEI(9), SSI(1), STI(5), UEI(8), USI(0), UTI(4)
    static const uint32_t priority_order[] = {11, 3, 7, 9, 1, 5, 8, 0, 4};

    for (uint32_t bit : priority_order)
    {
        if (pending & (1U << bit))
        {
            cause = bit | 0x80000000; // Set interrupt bit
            return true;
        }
    }

    return false;
}

// Check for pending interrupts and handle if present
void Machine::checkAndHandleInterrupts()
{
    uint32_t cause;
    if (hasPendingInterrupt(cause))
    {
        takeTrap(cause, 0);
    }
}

// Set an interrupt bit as pending
void Machine::setInterruptPending(uint32_t bit)
{
    if (bit < 32)
    {
        uint32_t mip = readCSR(CSR::MIP);
        mip |= (1U << bit);
        writeCSR(CSR::MIP, mip);

        // Also update SIP if it's a supervisor interrupt
        if (bit == InterruptBit::SSIP || bit == InterruptBit::STIP || bit == InterruptBit::SEIP)
        {
            uint32_t sip = readCSR(CSR::SIP);
            sip |= (1U << bit);
            writeCSR(CSR::SIP, sip);
        }
    }
}

// Clear an interrupt bit from pending
void Machine::clearInterruptPending(uint32_t bit)
{
    if (bit < 32)
    {
        uint32_t mip = readCSR(CSR::MIP);
        mip &= ~(1U << bit);
        writeCSR(CSR::MIP, mip);

        // Also update SIP if it's a supervisor interrupt
        if (bit == InterruptBit::SSIP || bit == InterruptBit::STIP || bit == InterruptBit::SEIP)
        {
            uint32_t sip = readCSR(CSR::SIP);
            sip &= ~(1U << bit);
            writeCSR(CSR::SIP, sip);
        }
    }
}

// Raise an exception
void Machine::raiseException(uint32_t cause, uint32_t tval)
{
    // Ensure bit 31 is clear (it's an exception, not interrupt)
    takeTrap(cause & 0x7FFFFFFF, tval);
}

#ifdef ENABLE_REALTIME_TIMER
// Start real-time timer thread (experimental feature)
void Machine::startRealtimeTimer(uint64_t frequency_hz)
{
    if (pImpl->timer_running)
    {
        return; // Already running
    }

    pImpl->timer_frequency_hz = frequency_hz;
    pImpl->timer_start = std::chrono::steady_clock::now();
    pImpl->timer_running = true;

    pImpl->timer_thread = std::thread([this]()
                                      {
        const auto tick_interval = std::chrono::microseconds(1000000 / pImpl->timer_frequency_hz);
        auto next_tick = std::chrono::steady_clock::now() + tick_interval;
        
        while (pImpl->timer_running) {
            // Calculate elapsed ticks based on real time
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(now - pImpl->timer_start);
            uint64_t ticks = (elapsed.count() * pImpl->timer_frequency_hz) / 1000000;
            
            // Thread-safe timer update
            {
                std::lock_guard<std::mutex> lock(pImpl->csr_mutex);
                pImpl->csr.setTime(ticks);
                
                // Check if timer interrupt should fire
                uint32_t mtimecmp = pImpl->csr.read(CSR::MTIMECMP);
                if (ticks >= mtimecmp) {
                    // Set timer interrupt pending
                    uint32_t mip = pImpl->csr.read(CSR::MIP);
                    mip |= (1U << InterruptBit::MTIP);
                    pImpl->csr.write(CSR::MIP, mip);
                }
            }
            
            // Sleep until next tick
            std::this_thread::sleep_until(next_tick);
            next_tick += tick_interval;
        } });
}

// Stop real-time timer thread
void Machine::stopRealtimeTimer()
{
    if (!pImpl->timer_running)
    {
        return; // Not running
    }

    pImpl->timer_running = false;

    if (pImpl->timer_thread.joinable())
    {
        pImpl->timer_thread.join();
    }
}

// Check if real-time timer is running
bool Machine::isRealtimeTimerRunning() const
{
    return pImpl->timer_running;
}
#endif

// Template specializations for readMem
template <>
uint8_t Machine::readMem<uint8_t>(uint32_t address) const
{
    return readMemory<uint8_t>(pImpl->memory, address);
}

template <>
uint16_t Machine::readMem<uint16_t>(uint32_t address) const
{
    return readMemory<uint16_t>(pImpl->memory, address);
}

template <>
uint32_t Machine::readMem<uint32_t>(uint32_t address) const
{
    return readMemory<uint32_t>(pImpl->memory, address);
}

// Template specializations for writeMem
template <>
void Machine::writeMem<uint8_t>(uint32_t address, uint8_t value)
{
    writeMemory<uint8_t>(pImpl->memory, address, value);
}

template <>
void Machine::writeMem<uint16_t>(uint32_t address, uint16_t value)
{
    writeMemory<uint16_t>(pImpl->memory, address, value);
}

template <>
void Machine::writeMem<uint32_t>(uint32_t address, uint32_t value)
{
    writeMemory<uint32_t>(pImpl->memory, address, value);
}

// Template specializations for isMemoryAccessValid
template <>
bool Machine::isMemoryAccessValid<uint8_t>(uint32_t address) const
{
    return address < Memory::TOTAL_ADDRESSABLE;
}

template <>
bool Machine::isMemoryAccessValid<uint16_t>(uint32_t address) const
{
    return (address + sizeof(uint16_t) - 1) < Memory::TOTAL_ADDRESSABLE;
}

template <>
bool Machine::isMemoryAccessValid<uint32_t>(uint32_t address) const
{
    return (address + sizeof(uint32_t) - 1) < Memory::TOTAL_ADDRESSABLE;
}

// Memory layout query methods
constexpr size_t Machine::getTotalMemorySize()
{
    return Memory::TOTAL_ADDRESSABLE;
}

constexpr size_t Machine::getMemoryRegionOffset(const char *region_name)
{
    if (std::strcmp(region_name, "memory") == 0)
        return 0;
    if (std::strcmp(region_name, "video_memory") == 0)
        return Memory::VIDEO_MEMORY_OFFSET;
    if (std::strcmp(region_name, "rom") == 0 || std::strcmp(region_name, "storage") == 0)
        return Memory::ROM_OFFSET;
    if (std::strcmp(region_name, "io_memory") == 0)
        return Memory::IO_MEMORY_OFFSET;
    return 0;
}

constexpr size_t Machine::getMemoryRegionSize(const char *region_name)
{
    if (std::strcmp(region_name, "memory") == 0)
        return Memory::MEMORY_SIZE;
    if (std::strcmp(region_name, "video_memory") == 0)
        return Memory::VIDEO_MEMORY_SIZE;
    if (std::strcmp(region_name, "rom") == 0 || std::strcmp(region_name, "storage") == 0)
        return Memory::ROM_SIZE;
    if (std::strcmp(region_name, "io_memory") == 0)
        return Memory::IO_MEMORY_SIZE;
    return 0;
}

const std::array<const char *, 4> &Machine::getMemoryRegionNames()
{
    static const std::array<const char *, 4> names = {
        "memory",
        "video_memory",
        "rom",
        "io_memory"};
    return names;
}

// Direct memory access operators
const uint8_t &Machine::operator[](size_t index) const
{
    return pImpl->memory[index];
}

uint8_t &Machine::operator[](size_t index)
{
    return pImpl->memory[index];
}
