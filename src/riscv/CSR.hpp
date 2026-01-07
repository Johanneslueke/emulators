#ifndef CSR_HPP
#define CSR_HPP

#include <cstdint>
#include <memory>

// Control and Status Registers for RISC-V
// Implements CSR access according to RISC-V privileged specification
class CSR
{
public:
    // Standard RISC-V CSR addresses (12-bit)

    // Machine Information Registers
    static constexpr uint16_t MVENDORID = 0xF11; // Vendor ID
    static constexpr uint16_t MARCHID = 0xF12;   // Architecture ID
    static constexpr uint16_t MIMPID = 0xF13;    // Implementation ID
    static constexpr uint16_t MHARTID = 0xF14;   // Hardware thread ID

    // Machine Trap Setup
    static constexpr uint16_t MSTATUS = 0x300;    // Machine status register
    static constexpr uint16_t MISA = 0x301;       // ISA and extensions
    static constexpr uint16_t MEDELEG = 0x302;    // Machine exception delegation
    static constexpr uint16_t MIDELEG = 0x303;    // Machine interrupt delegation
    static constexpr uint16_t MIE = 0x304;        // Machine interrupt-enable
    static constexpr uint16_t MTVEC = 0x305;      // Machine trap-handler base address
    static constexpr uint16_t MCOUNTEREN = 0x306; // Machine counter enable

    // Machine Trap Handling
    static constexpr uint16_t MSCRATCH = 0x340; // Scratch register for trap handlers
    static constexpr uint16_t MEPC = 0x341;     // Machine exception program counter
    static constexpr uint16_t MCAUSE = 0x342;   // Machine trap cause
    static constexpr uint16_t MTVAL = 0x343;    // Machine bad address or instruction
    static constexpr uint16_t MIP = 0x344;      // Machine interrupt pending

    // Machine Memory-Mapped Registers
    static constexpr uint16_t MTIMECMP = 0x780; // Machine timer compare (custom address)

    // Supervisor Trap Setup
    static constexpr uint16_t SSTATUS = 0x100;    // Supervisor status register
    static constexpr uint16_t SIE = 0x104;        // Supervisor interrupt-enable
    static constexpr uint16_t STVEC = 0x105;      // Supervisor trap handler base address
    static constexpr uint16_t SCOUNTEREN = 0x106; // Supervisor counter enable

    // Supervisor Trap Handling
    static constexpr uint16_t SSCRATCH = 0x140; // Supervisor scratch register
    static constexpr uint16_t SEPC = 0x141;     // Supervisor exception program counter
    static constexpr uint16_t SCAUSE = 0x142;   // Supervisor trap cause
    static constexpr uint16_t STVAL = 0x143;    // Supervisor bad address or instruction
    static constexpr uint16_t SIP = 0x144;      // Supervisor interrupt pending

    // Supervisor Protection and Translation
    static constexpr uint16_t SATP = 0x180; // Supervisor address translation and protection

    // Machine Counter/Timers
    static constexpr uint16_t MCYCLE = 0xB00;    // Machine cycle counter
    static constexpr uint16_t MINSTRET = 0xB02;  // Machine instructions-retired counter
    static constexpr uint16_t MCYCLEH = 0xB80;   // Upper 32 bits of mcycle
    static constexpr uint16_t MINSTRETH = 0xB82; // Upper 32 bits of minstret

    // User Counter/Timers (read-only from user mode)
    static constexpr uint16_t CYCLE = 0xC00;    // Cycle counter
    static constexpr uint16_t TIME = 0xC01;     // Timer
    static constexpr uint16_t INSTRET = 0xC02;  // Instructions retired counter
    static constexpr uint16_t CYCLEH = 0xC80;   // Upper 32 bits of cycle
    static constexpr uint16_t TIMEH = 0xC81;    // Upper 32 bits of time
    static constexpr uint16_t INSTRETH = 0xC82; // Upper 32 bits of instret

    // Constructor
    CSR();

    // Destructor
    ~CSR();

    // Copy constructor
    CSR(const CSR &other);

    // Copy assignment
    CSR &operator=(const CSR &other);

    // Move constructor
    CSR(CSR &&other) noexcept;

    // Move assignment
    CSR &operator=(CSR &&other) noexcept;

    // Read CSR value
    uint32_t read(uint16_t address) const;

    // Write CSR value
    void write(uint16_t address, uint32_t value);

    // Set bits in CSR (read-modify-write with OR)
    uint32_t setBits(uint16_t address, uint32_t mask);

    // Clear bits in CSR (read-modify-write with AND NOT)
    uint32_t clearBits(uint16_t address, uint32_t mask);

    // Increment cycle counter
    void incrementCycle();

    // Increment instruction retired counter
    void incrementInstret();

    // Timer management
    uint64_t getTime() const;
    void incrementTime();
    void setTime(uint64_t value); // For real-time timer mode
    void setTimerCompare(uint64_t value);

    // Check if CSR address is valid
    static bool isValidAddress(uint16_t address);

    // Check if CSR is read-only
    static bool isReadOnly(uint16_t address);

    // Get minimum privilege level required to access CSR
    static uint8_t getMinPrivilege(uint16_t address);

    // Check if CSR access is allowed at given privilege level
    static bool isAccessAllowed(uint16_t address, uint8_t privilege_level);

private:
    // PIMPL forward declaration
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

#endif // CSR_HPP
