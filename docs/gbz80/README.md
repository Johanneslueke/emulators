# Module Documentation Index

Comprehensive documentation for each module in the Game Boy emulator.

## Core System Modules

### [VM (Virtual Machine)](VM.md)
The top-level orchestrator that manages all subsystems, handles interrupts, and implements the main execution loop.

**Key Responsibilities:**
- Component lifecycle management
- Interrupt coordination (VBlank, STAT, Timer, Serial, Joypad)
- Execution control (step, run, runUntil)
- HALT and STOP state management

**Related Files:** [src/gbz80/VM.hpp](../../src/gbz80/VM.hpp), [src/gbz80/VM.cpp](../../src/gbz80/VM.cpp)

---

### [Machine (CPU)](Machine.md)
Sharp LR35902 CPU implementation with full instruction set, registers, and flags.

**Key Responsibilities:**
- Instruction fetch, decode, and execute
- 8-bit and 16-bit register management
- Flag operations (Z, N, H, C)
- Cycle-accurate timing

**Related Files:** [src/gbz80/Machine.hpp](../../src/gbz80/Machine.hpp), [src/gbz80/Machine.cpp](../../src/gbz80/Machine.cpp)

---

### [Memory](Memory.md)
Complete memory bus with ROM/RAM banking, VRAM/OAM access control, I/O dispatch, and DMA.

**Key Responsibilities:**
- Memory map implementation (ROM, VRAM, RAM, I/O, HRAM)
- Memory Bank Controller support (MBC1, MBC2, MBC3, MBC5)
- Boot ROM gating
- I/O register callbacks
- DMA transfers

**Related Files:** [src/gbz80/Memory.hpp](../../src/gbz80/Memory.hpp), [src/gbz80/Memory.cpp](../../src/gbz80/Memory.cpp)

---

## Graphics Modules

### [PPU (Picture Processing Unit)](PPU.md)
LCD controller implementing 160×144 display with background, window, and sprite rendering.

**Key Responsibilities:**
- LCD mode state machine (OAM Search, Pixel Transfer, HBlank, VBlank)
- Tile and sprite rendering
- VRAM/OAM management
- STAT and VBlank interrupts
- Framebuffer generation

**Related Files:** [src/gbz80/GBPPU.hpp](../../src/gbz80/GBPPU.hpp), [src/gbz80/GBPPU.cpp](../../src/gbz80/GBPPU.cpp)

---

### [VideoDriver](VideoDriver.md)
Output rendering for terminal or UDP streaming with multiple render modes.

**Key Responsibilities:**
- Terminal rendering (Blocks, Braille, ASCII, Colored, Raw modes)
- UDP framebuffer streaming
- Terminal control (raw mode, cursor positioning)
- Frame caching and optimization

**Related Files:** [src/gbz80/VideoDriver.hpp](../../src/gbz80/VideoDriver.hpp), [src/gbz80/VideoDriver.cpp](../../src/gbz80/VideoDriver.cpp)

---

## Input Modules

### [InputDriver](InputDriver.md)
Keyboard and UDP network input handling with raw terminal mode support.

**Key Responsibilities:**
- Keyboard input capture (arrow keys, Z/X, Enter, etc.)
- UDP network input reception
- Non-blocking polling
- Terminal raw mode management

**Related Files:** [src/gbz80/InputDriver.hpp](../../src/gbz80/InputDriver.hpp), [src/gbz80/InputDriver.cpp](../../src/gbz80/InputDriver.cpp)

---

### [Joypad](Joypad.md)
Game Boy button matrix (P1 register) with interrupt generation.

**Key Responsibilities:**
- P1 register (0xFF00) implementation
- Button state management (8 buttons)
- Direction/Action group selection
- Joypad interrupt generation

**Related Files:** [src/gbz80/GBJoypad.hpp](../../src/gbz80/GBJoypad.hpp), [src/gbz80/GBJoypad.cpp](../../src/gbz80/GBJoypad.cpp)

---

## Timing and I/O Modules

### [Timer](Timer.md)
Programmable timer with DIV, TIMA, TMA, and TAC registers.

**Key Responsibilities:**
- DIV register (16384 Hz free-running clock)
- TIMA counter with configurable frequency (4096-262144 Hz)
- TMA reload value
- Timer overflow interrupts

**Related Files:** [src/gbz80/GBTimer.hpp](../../src/gbz80/GBTimer.hpp), [src/gbz80/GBTimer.cpp](../../src/gbz80/GBTimer.cpp)

---

### [Serial](Serial.md)
Serial port (link cable) communication with SB and SC registers.

**Key Responsibilities:**
- Serial data transfer (SB register)
- Internal/external clock modes
- Transfer timing (8192 Hz or 262144 Hz)
- Serial interrupt generation

**Status:** Stub implementation (register-accurate but no actual link cable emulation)

**Related Files:** [src/gbz80/GBSerial.hpp](../../src/gbz80/GBSerial.hpp), [src/gbz80/GBSerial.cpp](../../src/gbz80/GBSerial.cpp)

---

### [APU (Audio Processing Unit)](APU.md)
4-channel audio system with square waves, wave output, and noise.

**Key Responsibilities:**
- Channel 1: Square wave with sweep
- Channel 2: Square wave
- Channel 3: Programmable wave
- Channel 4: White noise
- Master volume and panning

**Status:** Stub implementation (register-accurate but no audio output)

**Related Files:** [src/gbz80/GBAPU.hpp](../../src/gbz80/GBAPU.hpp), [src/gbz80/GBAPU.cpp](../../src/gbz80/GBAPU.cpp)

---

## Module Dependencies

```mermaid
graph TB
    VM[VM]
    CPU[Machine/CPU]
    MEM[Memory]
    PPU[GBPPU]
    TIMER[Timer]
    JOYPAD[Joypad]
    SERIAL[Serial]
    APU[APU]
    VIDEO[VideoDriver]
    INPUT[InputDriver]
    
    VM --> CPU
    VM --> MEM
    VM --> PPU
    VM --> TIMER
    VM --> JOYPAD
    VM --> SERIAL
    VM --> APU
    
    CPU --> MEM
    PPU --> MEM
    
    VIDEO --> PPU
    INPUT --> JOYPAD
    
    VIDEO -.UDP Socket.-> INPUT
    
    style VM fill:#e1f5ff
    style CPU fill:#ffe1e1
    style MEM fill:#e1ffe1
    style PPU fill:#ffe1ff
    style VIDEO fill:#fffee1
    style INPUT fill:#fffee1
```

## Quick Reference

### Register Addresses
| Range | Module | Purpose |
|-------|--------|---------|
| 0x0000-0x7FFF | Memory | ROM (switchable banks) |
| 0x8000-0x9FFF | PPU | VRAM (tiles and maps) |
| 0xA000-0xBFFF | Memory | External RAM (switchable banks) |
| 0xC000-0xDFFF | Memory | WRAM |
| 0xFE00-0xFE9F | PPU | OAM (sprite attributes) |
| 0xFF00 | Joypad | P1 (button matrix) |
| 0xFF01-0xFF02 | Serial | SB, SC |
| 0xFF04-0xFF07 | Timer | DIV, TIMA, TMA, TAC |
| 0xFF0F | VM | IF (Interrupt Flag) |
| 0xFF10-0xFF26 | APU | Sound registers |
| 0xFF40-0xFF4B | PPU | LCD control registers |
| 0xFFFF | VM | IE (Interrupt Enable) |

### Interrupt Vectors
| Bit | Vector | Module | Priority |
|-----|--------|--------|----------|
| 0 | 0x0040 | PPU | VBlank (Highest) |
| 1 | 0x0048 | PPU | LCD STAT |
| 2 | 0x0050 | Timer | Timer overflow |
| 3 | 0x0058 | Serial | Serial transfer |
| 4 | 0x0060 | Joypad | Button press (Lowest) |

### Timing Reference
- **CPU Speed**: ~4.194 MHz (1.048 MHz M-cycles)
- **Frame Rate**: ~59.7 Hz (70,224 dots/frame)
- **Scanline**: 456 dots (108.7 μs)
- **VBlank**: 4560 dots × 10 lines (1.09 ms)

## Testing Each Module

### VM
```cpp
GBVM vm;
vm.reset();
vm.run(100);  // Execute 100 cycles
```

### CPU
```cpp
GBMachine cpu;
GBMemory mem;
uint8_t cycles = cpu.executeInstruction(mem);
```

### Memory
```cpp
GBMemory mem;
mem.loadROM(rom_data);
uint8_t byte = mem.read(0x0100);
mem.write(0xC000, 0x42);
```

### PPU
```cpp
GBPPU ppu;
ppu.step(456);  // One scanline
const auto& fb = ppu.getFramebuffer();
```

### VideoDriver
```cpp
VideoDriver video;
std::string output = video.renderFrame(ppu);
std::cout << output;
```

### InputDriver
```cpp
InputDriver input;
input.enableRawMode();
input.pollInput(joypad);
```

### Joypad
```cpp
GBJoypad joypad;
joypad.pressButton(JoypadButton::A);
uint8_t p1 = joypad.readP1();
```

### Timer
```cpp
GBTimer timer;
timer.writeTAC(0x05);  // Enable, 4096 Hz
timer.step(1024);
```

### Serial
```cpp
GBSerial serial;
serial.writeSB(0x42);
serial.writeSC(0x81);  // Start transfer
```

### APU
```cpp
GBAPU apu;
apu.writeRegister(0xFF26, 0x80);  // Enable
apu.writeRegister(0xFF11, 0x80);  // Channel 1
```

## Documentation Conventions

- **File paths** link to source files in repository
- **Mermaid diagrams** illustrate data flow and state machines
- **Code examples** show both C++ and Z80 assembly where relevant
- **Register formats** use bit notation (Bit 7-0)
- **Addresses** shown in hexadecimal with 0x prefix
- **Implementation status** clearly marked (✓ complete, ✗ stub/incomplete)

## Contributing

When adding or modifying modules:
1. Update the corresponding module documentation
2. Add code examples demonstrating usage
3. Update dependency diagrams if relationships change
4. Include register/memory map changes
5. Document any timing-critical behavior

## References

- [Pan Docs](https://gbdev.io/pandocs/) - Comprehensive Game Boy technical reference
- [Game Boy CPU Manual](http://marc.rawer.de/Gameboy/Docs/GBCPUman.pdf)
- [The Cycle-Accurate Game Boy Docs](https://github.com/AntonioND/giibiiadvance/blob/master/docs/TCAGBD.pdf)
- [gbdev.io](https://gbdev.io/) - Game Boy development community
