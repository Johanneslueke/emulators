# VM (Virtual Machine) Module

**File**: [src/gbz80/VM.hpp](../../src/gbz80/VM.hpp)

## Overview
The VM (GBVM class) is the top-level orchestrator for the Game Boy emulator. It composes all subsystems (CPU, memory, PPU, timer, joypad, serial, APU) and implements the main execution loop, interrupt handling, and system coordination.

## Responsibilities

### 1. Component Orchestration
- Owns and manages all hardware components:
  - **GBMachine** (CPU) - LR35902 processor
  - **GBMemory** - Memory bus and banking
  - **GBPPU** - Picture Processing Unit
  - **GBTimer** - Timer and divider registers
  - **GBJoypad** - Input controller
  - **GBSerial** - Serial port (link cable)
  - **GBAPU** - Audio Processing Unit

### 2. Interrupt Management
- Maintains the Interrupt Master Enable (IME) flag
- Implements EI instruction delay (1 instruction after EI before interrupts are enabled)
- Checks and services pending interrupts in priority order:
  1. VBlank (0x40) - Highest priority
  2. LCD STAT (0x48)
  3. Timer (0x50)
  4. Serial (0x58)
  5. Joypad (0x60) - Lowest priority
- Coordinates with IE (0xFFFF) and IF (0xFF0F) registers

### 3. Execution Control
- Implements HALT and STOP CPU states
- Tracks total cycle count for timing
- Provides multiple execution modes:
  - **step()** - Execute one instruction
  - **run(cycles)** - Run for specified cycles
  - **runUntil(condition)** - Run until condition met

### 4. System Integration
- Wires interrupt callbacks between components
- Synchronizes PPU/Timer/APU with CPU cycles
- Manages DMA transfers through memory system

## Key Methods

### Execution
```cpp
uint8_t step()
```
Executes a single CPU instruction. Returns cycles consumed (0 if halted/stopped).

```cpp
uint64_t run(uint64_t maxCycles)
```
Runs for up to `maxCycles`, returning actual cycles executed.

```cpp
uint64_t runUntil(std::function<bool(const GBVM&)> condition, uint64_t maxCycles = 0)
```
Runs until `condition` returns true or `maxCycles` reached (0 = unlimited).

### State Access
```cpp
GBMachine& getMachine()
GBMemory& getMemory()
GBPPU& getPPU()
GBTimer& getTimer()
GBJoypad& getJoypad()
GBSerial& getSerial()
GBAPU& getAPU()
```
Accessors for all subsystems.

### Interrupt Handling
```cpp
bool checkInterrupts()
```
Private method called each instruction to check for pending interrupts. Returns true if interrupt was serviced.

```cpp
void serviceInterrupt(uint8_t interruptBit, uint16_t vector)
```
Services a specific interrupt:
1. Push PC to stack
2. Clear IME flag
3. Clear interrupt bit in IF
4. Jump to interrupt vector

## Interrupt Flow

```mermaid
sequenceDiagram
    participant CPU as Machine
    participant VM as GBVM
    participant IF as IF Register (0xFF0F)
    participant IE as IE Register (0xFFFF)
    
    Note over CPU,VM: Each instruction cycle
    CPU->>VM: Instruction complete
    VM->>VM: Check IME flag
    alt IME enabled
        VM->>IF: Read pending interrupts
        VM->>IE: Read enabled interrupts
        VM->>VM: IF & IE & 0x1F (mask bits)
        alt Interrupt pending
            VM->>VM: Find highest priority
            VM->>CPU: Push PC to stack
            VM->>VM: Clear IME
            VM->>IF: Clear interrupt bit
            VM->>CPU: Jump to vector
        end
    end
```

## Timing Model
- All timing is measured in **machine cycles** (M-cycles)
- 1 M-cycle = 4 clock cycles (T-states)
- Game Boy CPU runs at ~4.194 MHz (1.048576 MHz M-cycles)
- Each step() call consumes variable cycles depending on instruction
- PPU, Timer, Serial, and APU are stepped by CPU cycle count

## HALT and STOP States

### HALT
- CPU stops executing until interrupt occurs
- PPU/Timer/Serial/APU continue running
- IME determines behavior:
  - **IME=1**: Resume on any enabled interrupt
  - **IME=0**: Resume on any interrupt (even if disabled), no jump to vector (HALT bug)

### STOP
- Entire system stops (CPU, PPU, Timer)
- Used for power saving
- Resumed by joypad interrupt
- Not fully implemented in current version

## Usage Example
```cpp
GBVM vm;
vm.reset();
vm.getMemory().loadROM(rom_data);

// Run frame (~70224 cycles for VBlank)
vm.run(70224);

// Or run until PC reaches address
vm.runUntil([](const GBVM& v) {
    return v.getPC() == 0x0100;
}, 1000000);
```

## Dependencies
- All subsystem headers (Machine, Memory, PPU, Timer, etc.)
- Functional header for callbacks

## Notes
- VM does NOT handle rendering or input polling - those are handled by external drivers
- Interrupt callbacks are set up during VM construction to wire components together
- The VM is responsible for the accuracy of instruction-level timing
