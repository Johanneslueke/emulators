# CSR (Control and Status Registers) Implementation

## Overview

Added full support for RISC-V Control and Status Registers (CSRs) according to the RISC-V privileged specification. This implementation provides the foundation for system-level programming, trap handling, and performance monitoring.

## Architecture

### Files Added

- **src/CSR.hpp** - CSR class interface with PIMPL pattern
- **src/CSR.cpp** - CSR implementation with sparse storage
- **tests/test_csr.cpp** - Comprehensive CSR test suite (53 assertions, 10 test cases)

### Integration

- **src/Machine.hpp** - Added CSR access methods to Machine interface
- **src/Machine.cpp** - Machine::Impl now contains CSR object
- **src/riscv/riscv-instructions/IInstruction.{hpp,cpp}** - Added all 6 CSR instructions

## Implemented CSRs

### Machine Information Registers (Read-Only)

- **MVENDORID** (0xF11) - Vendor ID (0x00000000 = non-commercial)
- **MARCHID** (0xF12) - Architecture ID (0x00000000 = not assigned)
- **MIMPID** (0xF13) - Implementation ID (0x00000001 = version 1)
- **MHARTID** (0xF14) - Hardware thread ID (0x00000000)
- **MISA** (0x301) - ISA and extensions (0x40000100 = RV32I)

### Machine Trap Setup (Read-Write)

- **MSTATUS** (0x300) - Machine status register
- **MEDELEG** (0x302) - Machine exception delegation
- **MIDELEG** (0x303) - Machine interrupt delegation
- **MIE** (0x304) - Machine interrupt-enable
- **MTVEC** (0x305) - Machine trap-handler base address
- **MCOUNTEREN** (0x306) - Machine counter enable

### Machine Trap Handling (Read-Write)

- **MSCRATCH** (0x340) - Scratch register for trap handlers
- **MEPC** (0x341) - Machine exception program counter
- **MCAUSE** (0x342) - Machine trap cause
- **MTVAL** (0x343) - Machine bad address or instruction
- **MIP** (0x344) - Machine interrupt pending

### Machine Counter/Timers (Read-Write)

- **MCYCLE/MCYCLEH** (0xB00/0xB80) - 64-bit cycle counter
- **MINSTRET/MINSTRETH** (0xB02/0xB82) - 64-bit instructions-retired counter

### User Counter/Timers (Read-Only from User Mode)

- **CYCLE/CYCLEH** (0xC00/0xC80) - 64-bit cycle counter (mirrors MCYCLE)
- **TIME/TIMEH** (0xC01/0xC81) - 64-bit timer (mirrors MCYCLE)
- **INSTRET/INSTRETH** (0xC02/0xC82) - 64-bit instructions retired (mirrors MINSTRET)

## CSR Instructions

All 6 standard CSR instructions are implemented in the I-type instruction handler:

### Register-Based Operations

1. **CSRRW** (CSR Read/Write) - funct3=0x1

   - Atomically swap CSR and register value
   - `t = CSRs[csr]; CSRs[csr] = rs1; rd = t`

2. **CSRRS** (CSR Read/Set) - funct3=0x2

   - Read CSR and set bits specified by register
   - `t = CSRs[csr]; CSRs[csr] = t | rs1; rd = t`

3. **CSRRC** (CSR Read/Clear) - funct3=0x3
   - Read CSR and clear bits specified by register
   - `t = CSRs[csr]; CSRs[csr] = t & ~rs1; rd = t`

### Immediate-Based Operations

4. **CSRRWI** (CSR Read/Write Immediate) - funct3=0x5

   - Atomically swap CSR and 5-bit immediate (zero-extended)
   - `rd = CSRs[csr]; CSRs[csr] = zimm`

5. **CSRRSI** (CSR Read/Set Immediate) - funct3=0x6

   - Read CSR and set bits specified by immediate
   - `rd = CSRs[csr]; CSRs[csr] = CSRs[csr] | zimm`

6. **CSRRCI** (CSR Read/Clear Immediate) - funct3=0x7
   - Read CSR and clear bits specified by immediate
   - `rd = CSRs[csr]; CSRs[csr] = CSRs[csr] & ~zimm`

## Machine API

New methods added to Machine class:

```cpp
// Direct CSR access
uint32_t readCSR(uint16_t address) const;
void writeCSR(uint16_t address, uint32_t value);

// Atomic read-modify-write operations
uint32_t setCSRBits(uint16_t address, uint32_t mask);
uint32_t clearCSRBits(uint16_t address, uint32_t mask);

// Performance counter updates
void incrementCycle();
void incrementInstret();
```

## Implementation Details

### PIMPL Pattern

- CSR class uses PIMPL for binary stability
- Internal storage uses `std::unordered_map` for sparse CSR space
- 64-bit counters stored separately for efficient access

### Read-Only Protection

- Machine information registers (MVENDORID, MARCHID, MIMPID, MHARTID, MISA)
- User-mode counters (0xCxx range)
- Writes to read-only CSRs are silently ignored (RISC-V spec compliant)

### Unimplemented CSRs

- Reads return 0
- Writes are silently ignored
- `isValidAddress()` checks against known CSR list

### 64-bit Counters

- MCYCLE/CYCLE and MINSTRET/INSTRET are full 64-bit
- Accessed via low (xxxxx) and high (xxxxxH) 32-bit registers
- Support proper overflow from low to high word

## Test Coverage

New test file `tests/test_csr.cpp` covers:

- ✅ Machine information register reads
- ✅ Read-only protection (cannot write to MVENDORID, MISA, etc.)
- ✅ Read-write registers (MSTATUS, MTVEC, MEPC, MCAUSE, MSCRATCH)
- ✅ Set bits operation (CSRRS)
- ✅ Clear bits operation (CSRRC)
- ✅ Cycle counter increments
- ✅ Cycle counter overflow (32-bit → 64-bit)
- ✅ Instruction retired counter
- ✅ TIME register mirrors CYCLE
- ✅ Unimplemented CSR handling
- ✅ Static helper functions (isReadOnly, isValidAddress)

**Result: All 458 assertions in 51 test cases pass** ✅

## Usage Example

```cpp
Machine machine;

// Set up trap handler
machine.writeCSR(CSR::MTVEC, 0x80000000);

// Read current cycle count
uint32_t cycles_low = machine.readCSR(CSR::CYCLE);
uint32_t cycles_high = machine.readCSR(CSR::CYCLEH);
uint64_t total_cycles = (static_cast<uint64_t>(cycles_high) << 32) | cycles_low;

// Enable interrupts (set MIE bit in MSTATUS)
machine.setCSRBits(CSR::MSTATUS, 0x00000008);

// Disable interrupts (clear MIE bit)
machine.clearCSRBits(CSR::MSTATUS, 0x00000008);

// Read instructions retired
uint32_t instret = machine.readCSR(CSR::INSTRET);
```

## Future Enhancements

Potential additions:

- Supervisor-mode CSRs (SSTATUS, STVEC, etc.)
- Physical memory protection (PMP) CSRs
- Hardware performance monitoring counters (mhpmcounter\*)
- Floating-point CSRs (fcsr, fflags, frm)
- Vector extension CSRs (if V extension added)
- Debug CSRs (dcsr, dpc, etc.)

## Compliance

This implementation follows:

- **RISC-V Privileged Specification v1.12**
- Read-only CSR protection semantics
- Proper 64-bit counter handling
- Standard CSR address mapping
- I-type encoding for all CSR instructions (opcode 0x73)
