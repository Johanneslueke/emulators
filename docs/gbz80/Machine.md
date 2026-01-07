# Machine (CPU) Module

**File**: [src/gbz80/Machine.hpp](../../src/gbz80/Machine.hpp)

## Overview
The Machine class (GBMachine) implements the Sharp LR35902 CPU used in the Game Boy. This is a hybrid of the Intel 8080 and Zilog Z80, but with significant differences including no shadow registers, no IX/IY registers, and a unique instruction set.

## Architecture

### Registers
The CPU has eight 8-bit registers that can be paired into four 16-bit registers:

| 8-bit | 16-bit Pair | Purpose |
|-------|-------------|---------|
| A     | AF          | Accumulator + Flags |
| F     | AF          | Flags register |
| B     | BC          | General purpose |
| C     | BC          | General purpose |
| D     | DE          | General purpose |
| E     | DE          | General purpose |
| H     | HL          | General purpose / Memory pointer |
| L     | HL          | General purpose / Memory pointer |

Additional 16-bit registers:
- **PC** (Program Counter) - Points to next instruction
- **SP** (Stack Pointer) - Points to top of stack

### Flags Register (F)
Only upper 4 bits are used:

| Bit | Name | Purpose |
|-----|------|---------|
| 7   | Z    | Zero flag - Set when result is zero |
| 6   | N    | Subtract flag - Set for BCD subtraction |
| 5   | H    | Half-carry flag - Set on carry from bit 3 to 4 |
| 4   | C    | Carry flag - Set on carry/borrow |
| 3-0 | -    | Always zero |

## Implementation Pattern

The class uses the **PIMPL (Pointer to Implementation)** pattern:
- Public interface in header
- Implementation details hidden in private Impl class
- Provides ABI stability and faster compilation

## Key Methods

### Register Access
```cpp
// 8-bit registers
uint8_t getA() const;
void setA(uint8_t value);
// ... similar for B, C, D, E, F, H, L

// 16-bit register pairs
uint16_t getAF() const;
void setAF(uint16_t value);
// ... similar for BC, DE, HL

// Special registers
uint16_t getPC() const;
void setPC(uint16_t value);
uint16_t getSP() const;
void setSP(uint16_t value);
```

### Flag Operations
```cpp
bool getFlag(uint8_t flag) const;
void setFlag(uint8_t flag, bool value);
void clearFlags();
```

Common flag patterns:
```cpp
machine.setFlag(GBFlags::ZERO, result == 0);
machine.setFlag(GBFlags::SUBTRACT, false);
machine.setFlag(GBFlags::HALF_CARRY, (a & 0x0F) + (b & 0x0F) > 0x0F);
machine.setFlag(GBFlags::CARRY, result > 0xFF);
```

### Execution
```cpp
uint8_t executeInstruction(GBMemory& memory);
```
Fetches opcode from PC, decodes, executes, and returns cycle count. This is the core of the CPU implementation.

### State Management
```cpp
void reset();
```
Resets CPU to power-on state:
- PC = 0x0100 (after boot ROM, or 0x0000 with boot ROM)
- SP = 0xFFFE
- AF = 0x01B0 (DMG), flags set for boot ROM completion
- BC, DE, HL initialized to specific values

## Instruction Set

The LR35902 has approximately 500 opcodes including:

### Categories
1. **8-bit loads** - LD r, r'; LD r, n; LD r, (HL); etc.
2. **16-bit loads** - LD rr, nn; PUSH rr; POP rr; etc.
3. **8-bit arithmetic** - ADD, ADC, SUB, SBC, AND, OR, XOR, CP, INC, DEC
4. **16-bit arithmetic** - ADD HL, rr; INC rr; DEC rr
5. **Rotate/Shift** - RLCA, RLA, RRCA, RRA, RLC, RL, RRC, RR, SLA, SRA, SRL, SWAP
6. **Bit operations** - BIT, SET, RES (CB-prefixed)
7. **Jumps** - JP, JR, CALL, RET, RST
8. **Conditional** - JP cc; JR cc; CALL cc; RET cc
9. **Misc** - NOP, HALT, STOP, DI, EI, DAA, CPL, CCF, SCF

### Opcode Structure
- **0x00-0xFF**: Main instruction set
- **0xCB**: Extended instruction prefix (bit operations)

### Special Instructions

**HALT (0x76)**
```
Stops CPU until interrupt occurs
IF IME=0 and (IE & IF) != 0: HALT bug (PC not incremented)
```

**STOP (0x10)**
```
Stops CPU and LCD until button press
Primarily for power management
```

**DI (0xF3) / EI (0xFB)**
```
Disable/Enable interrupts
EI has 1-instruction delay before IME is set
```

**DAA (0x27)**
```
Decimal Adjust Accumulator for BCD arithmetic
Adjusts A register after ADD/SUB to maintain BCD format
```

## Timing

All instructions have specific cycle counts:
- Simple operations: 4 cycles (1 M-cycle)
- Memory operations: 8-12 cycles (2-3 M-cycles)
- Complex operations: 16-24 cycles (4-6 M-cycles)
- Conditional branches: Variable (taken vs not taken)

Example cycle counts:
```
NOP: 4 cycles
LD A, B: 4 cycles
LD A, (HL): 8 cycles
ADD A, n: 8 cycles
JP nn: 16 cycles
CALL nn: 24 cycles
```

## Memory Interface

The CPU doesn't own memory - it receives a GBMemory reference:
```cpp
// Fetch instruction
uint8_t opcode = memory.read(pc++);

// Read/write data
uint8_t value = memory.read(address);
memory.write(address, value);

// 16-bit operations
uint16_t addr = memory.read16(pc);
memory.write16(address, value);
```

## Debugging Support

The class provides introspection for debuggers:
```cpp
// Disassemble instruction at address
std::string disassemble(const GBMemory& memory, uint16_t address);

// Dump CPU state
void dumpState() const;
```

## Implementation Notes

### Undefined Behavior
- Opcodes with undefined behavior (e.g., 0xD3, 0xDB, 0xDD, 0xE3, 0xE4, 0xEB, 0xEC, 0xED, 0xF4, 0xFC, 0xFD) typically act as NOP
- Some may lock up the CPU on real hardware

### HALT Bug
When HALT is executed with IME=0 and an interrupt pending:
- PC is not incremented after HALT
- Next instruction is executed twice
- This is accurately emulated for compatibility

### Interrupt Handling
The Machine class doesn't handle interrupts directly - the VM class manages:
- Reading IE/IF registers
- Pushing PC and jumping to vectors
- Setting/clearing IME

The CPU just executes EI/DI instructions which the VM monitors.

## Usage Example
```cpp
GBMachine cpu;
GBMemory memory;

// Load program
memory.loadROM(rom_data);

// Execute one instruction
cpu.setPC(0x0100);
uint8_t cycles = cpu.executeInstruction(memory);

// Check flags after operation
if (cpu.getFlag(GBFlags::ZERO)) {
    std::cout << "Result was zero\n";
}
```

## Dependencies
- GBMemory class for bus access
- Standard library (cstdint, memory)

## References
- [Game Boy CPU Manual](http://marc.rawer.de/Gameboy/Docs/GBCPUman.pdf)
- [Pan Docs - CPU](https://gbdev.io/pandocs/CPU_Registers_and_Flags.html)
- [The Cycle-Accurate Game Boy Docs](https://github.com/AntonioND/giibiiadvance/blob/master/docs/TCAGBD.pdf)
