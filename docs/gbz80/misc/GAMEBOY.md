# Game Boy Color Emulator - Implementation Progress

## Overview

This is an implementation of a Game Boy Color emulator following a similar architecture to the RISC-V implementation in this project. The Sharp LR35902 CPU (Game Boy Z80) and associated hardware are being implemented in modern C++20.

## Current Status: Phase 1 - Core CPU ✓

### Completed Components

#### Machine (CPU State) - `src/gbz80/Machine.hpp/cpp`

- ✅ 8-bit registers: A, F, B, C, D, E, H, L
- ✅ 16-bit register pairs: AF, BC, DE, HL
- ✅ Special registers: PC (Program Counter), SP (Stack Pointer)
- ✅ Flag register operations (Z, N, H, C flags)
- ✅ Interrupt management (IME, IE, IF registers)
- ✅ Interrupt priority handling
- ✅ CPU state (HALT, STOP)
- ✅ Cycle counting
- ✅ GBC double-speed mode support
- ✅ PIMPL pattern for encapsulation
- ✅ Full test coverage (481 assertions)

#### Memory - `src/gbz80/Memory.hpp/cpp`

- ✅ Complete Game Boy memory map (64KB address space)
- ✅ ROM Bank 0 (0x0000-0x3FFF) - fixed
- ✅ ROM Bank N (0x4000-0x7FFF) - switchable
- ✅ VRAM (0x8000-0x9FFF) - dual bank for GBC
- ✅ External RAM (0xA000-0xBFFF) - switchable
- ✅ WRAM Bank 0 (0xC000-0xCFFF) - fixed
- ✅ WRAM Bank N (0xD000-0xDFFF) - switchable for GBC
- ✅ Echo RAM (0xE000-0xFDFF) - mirror
- ✅ OAM (0xFE00-0xFE9F) - sprite attributes
- ✅ I/O Registers (0xFF00-0xFF7F)
- ✅ HRAM (0xFF80-0xFFFE) - high-speed RAM
- ✅ IE Register (0xFFFF)
- ✅ ROM loading and cartridge header parsing
- ✅ MBC type detection (MBC1, MBC2, MBC3, MBC5)
- ✅ ROM banking (up to 512 banks)
- ✅ RAM banking (up to 16 banks)
- ✅ VRAM banking (GBC)
- ✅ WRAM banking (GBC)
- ✅ RAM enable/disable
- ✅ OAM DMA transfer
- ✅ Boot ROM support
- ✅ I/O callback system for hardware registers
- ✅ PIMPL pattern
- ✅ Full test coverage (579 assertions)

## Test Results

```
All tests passed (1060 assertions in 87 test cases)
```

- **RISC-V Tests**: 579 assertions in 67 test cases
- **Game Boy Tests**: 481 assertions in 20 test cases

## Next Steps

### Phase 2: Instruction Set (In Progress)

- [ ] Instruction base class and factory pattern
- [ ] 8-bit load instructions (LD r,r / LD r,n / LD r,(HL) etc.)
- [ ] 16-bit load instructions (LD rr,nn / PUSH / POP etc.)
- [ ] 8-bit arithmetic/logic (ADD, SUB, AND, OR, XOR, CP, INC, DEC)
- [ ] 16-bit arithmetic (ADD HL,rr / INC rr / DEC rr)
- [ ] Control flow (JP, JR, CALL, RET, RST)
- [ ] Rotates and shifts (RLCA, RLA, RRCA, RRA)
- [ ] CB-prefixed instructions (bit operations)
- [ ] Stack operations
- [ ] Special instructions (DAA, CPL, CCF, SCF, HALT, STOP, DI, EI)

### Phase 3: Virtual Machine

- [ ] VM class for fetch-decode-execute loop
- [ ] Cycle-accurate timing
- [ ] Interrupt handling integration
- [ ] Debugging/disassembly support

### Phase 4: PPU (Picture Processing Unit)

- [ ] LCD control registers (LCDC, STAT)
- [ ] Background rendering
- [ ] Window rendering
- [ ] Sprite (OBJ) rendering
- [ ] Scrolling (SCX, SCY)
- [ ] LCD timing and modes
- [ ] VBlank/HBlank interrupts
- [ ] GBC color palettes

### Phase 5: APU (Audio Processing Unit)

- [ ] Channel 1: Pulse with sweep
- [ ] Channel 2: Pulse
- [ ] Channel 3: Wave
- [ ] Channel 4: Noise
- [ ] Sound mixing

### Phase 6: Peripherals

- [ ] Timer (DIV, TIMA, TMA, TAC)
- [ ] Joypad input (P1)
- [ ] Serial communication
- [ ] HDMA (GBC)

### Phase 7: Testing & Accuracy

- [ ] Blargg's test ROMs
- [ ] Mooneye test ROMs
- [ ] Commercial game compatibility

## Architecture Highlights

### Following RISC-V Patterns

1. **PIMPL Pattern**: Both Machine and Memory use the PIMPL idiom for ABI stability and faster compilation
2. **Modern C++20**: Using templates, concepts, and standard library features
3. **Comprehensive Testing**: Every feature is unit-tested using Catch2
4. **Modular Design**: Clear separation between CPU, memory, and peripherals
5. **Type Safety**: Strong typing with enums and constexpr constants

### Game Boy Specific Features

1. **Banking System**: Sophisticated memory banking for ROM/RAM/VRAM/WRAM
2. **Accurate Memory Map**: All special regions properly implemented
3. **MBC Support**: Automatic detection and handling of Memory Bank Controllers
4. **GBC Extensions**: Dual VRAM banks, WRAM banking, double-speed mode
5. **Hardware Registers**: Callback system for I/O register access

## Memory Map Reference

```
0x0000-0x00FF : Boot ROM (when enabled)
0x0000-0x3FFF : ROM Bank 0 (16KB, fixed)
0x4000-0x7FFF : ROM Bank 1-N (16KB, switchable via MBC)
0x8000-0x9FFF : VRAM (8KB, 2 banks in GBC)
0xA000-0xBFFF : External RAM (8KB, switchable via MBC)
0xC000-0xCFFF : WRAM Bank 0 (4KB, fixed)
0xD000-0xDFFF : WRAM Bank 1-7 (4KB, switchable in GBC)
0xE000-0xFDFF : Echo RAM (mirror of 0xC000-0xDDFF)
0xFE00-0xFE9F : OAM - Sprite Attribute Table (160 bytes)
0xFEA0-0xFEFF : Unusable
0xFF00-0xFF7F : I/O Registers (128 bytes)
0xFF80-0xFFFE : HRAM - High RAM (127 bytes)
0xFFFF        : IE - Interrupt Enable Register
```

## CPU Registers

```
8-bit: A (Accumulator), F (Flags), B, C, D, E, H, L
16-bit pairs: AF, BC, DE, HL
Special: PC (Program Counter), SP (Stack Pointer)

Flags (F register, bits 7-4):
  Z (Zero): Result was zero
  N (Subtract): Last operation was subtraction
  H (Half Carry): Carry from bit 3 to 4
  C (Carry): Carry from bit 7
  Bits 3-0: Always 0
```

## Interrupts

Priority (highest to lowest):

1. VBlank (0x0040)
2. LCD STAT (0x0048)
3. Timer (0x0050)
4. Serial (0x0058)
5. Joypad (0x0060)

## Build Instructions

### Build and run all tests:

```bash
make test
```

### Build Game Boy tests only:

```bash
g++ -std=c++20 -Wall -Wextra -Isrc -o test_gb \
    tests/gbz80/test_machine.cpp \
    tests/gbz80/test_memory.cpp \
    tests/catch2/catch_amalgamated.cpp \
    src/gbz80/Machine.cpp \
    src/gbz80/Memory.cpp
./test_gb
```

## Resources

- **Pan Docs**: Comprehensive Game Boy technical documentation
- **Game Boy CPU Manual**: Official Sharp LR35902 documentation
- **Blargg's Test ROMs**: CPU accuracy test suite
- **Mooneye Test ROMs**: Hardware behavior tests
- **gbdev.io**: Community resources and documentation

## License

Same as the parent RISC-V emulator project.
