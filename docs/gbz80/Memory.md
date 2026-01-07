# Memory Module

**File**: [src/gbz80/Memory.hpp](../../src/gbz80/Memory.hpp)

## Overview
The Memory class (GBMemory) implements the complete Game Boy memory bus, including cartridge ROM/RAM banking, VRAM/OAM access control, I/O register dispatch, DMA transfers, and boot ROM gating. It serves as the central hub for all memory access in the system.

## Memory Map

```
Address Range    | Size  | Description
-----------------|-------|----------------------------------
0x0000 - 0x00FF  | 256B  | Boot ROM (unmapped after boot)
0x0000 - 0x3FFF  | 16KB  | ROM Bank 0 (fixed)
0x4000 - 0x7FFF  | 16KB  | ROM Bank 1-N (switchable via MBC)
0x8000 - 0x9FFF  | 8KB   | VRAM (PPU controls access)
0xA000 - 0xBFFF  | 8KB   | External RAM (cartridge, switchable)
0xC000 - 0xCFFF  | 4KB   | WRAM Bank 0 (fixed)
0xD000 - 0xDFFF  | 4KB   | WRAM Bank 1-7 (switchable in CGB)
0xE000 - 0xFDFF  | 7.5KB | Echo RAM (mirrors C000-DDFF)
0xFE00 - 0xFE9F  | 160B  | OAM (Sprite Attribute Table)
0xFEA0 - 0xFEFF  | 96B   | Unusable (returns 0xFF)
0xFF00 - 0xFF7F  | 128B  | I/O Registers
0xFF80 - 0xFFFE  | 127B  | HRAM (High RAM, fast)
0xFFFF           | 1B    | IE Register (Interrupt Enable)
```

## Memory Bank Controllers (MBC)

### Supported MBC Types

#### MBC1 (up to 2MB ROM, 32KB RAM)
- **ROM Banking**: Bits 0-4 select bank (0x2000-0x3FFF write)
- **RAM Banking**: Bits 0-1 select bank (0x4000-0x5FFF write)
- **Banking Mode**: ROM/RAM mode select (0x6000-0x7FFF write)
- **RAM Enable**: Write 0x0A to 0x0000-0x1FFF

#### MBC2 (up to 256KB ROM, 512×4-bit RAM)
- Integrated 512×4-bit RAM (not external)
- Bank select on writes to 0x2000-0x3FFF (bit 8 of address must be 1)
- RAM enable on writes to 0x0000-0x1FFF (bit 8 must be 0)

#### MBC3 (up to 2MB ROM, 32KB RAM, RTC)
- Similar to MBC1 but with Real-Time Clock
- RTC registers mapped to RAM space (banks 0x08-0x0C)
- Latch clock data by writing 0x00 then 0x01 to 0x6000-0x7FFF

#### MBC5 (up to 8MB ROM, 128KB RAM)
- 9-bit ROM bank select (0x2000-0x2FFF = low 8 bits, 0x3000-0x3FFF = bit 9)
- 4-bit RAM bank select (0x4000-0x5FFF)
- Most advanced MBC, used in later games

#### NONE (32KB ROM, 8KB RAM)
- No banking, direct mapping
- Used in simple games like Tetris

## Key Features

### 1. Boot ROM Gating
```cpp
void setBootROMEnabled(bool enabled);
bool isBootROMEnabled() const;
```
- First 256 bytes can be overlaid with boot ROM
- Boot ROM unmapped by writing to 0xFF50
- Once unmapped, cannot be re-enabled

### 2. Banking Control
```cpp
void setROMBank(uint16_t bank);
uint16_t getCurrentROMBank() const;

void setRAMBank(uint8_t bank);
uint8_t getCurrentRAMBank() const;
```
Banking is typically controlled by writes to specific address ranges, not these methods directly.

### 3. I/O Callbacks
```cpp
using IOReadCallback = std::function<uint8_t(uint16_t)>;
using IOWriteCallback = std::function<void(uint16_t, uint8_t)>;

void registerIOReadCallback(uint16_t address, IOReadCallback callback);
void registerIOWriteCallback(uint16_t address, IOWriteCallback callback);
```
Peripheral devices register callbacks for their I/O addresses. The memory system dispatches reads/writes to registered handlers.

**Example I/O Map**:
```
0xFF00: P1 (Joypad)
0xFF04-0xFF07: Timer registers
0xFF0F: IF (Interrupt Flag)
0xFF10-0xFF26: APU registers
0xFF40-0xFF4B: PPU registers
0xFF50: Boot ROM disable
```

### 4. DMA Transfer
```cpp
void triggerDMA(uint8_t source_high);
```
- Copies 160 bytes from source (XX00-XX9F) to OAM (0xFE00-0xFE9F)
- Takes 160 M-cycles (640 T-states)
- During DMA, only HRAM (0xFF80-0xFFFE) is accessible
- Triggered by writing to 0xFF46

### 5. VRAM/OAM Access Control
```cpp
uint8_t read(uint16_t address) const;
void write(uint16_t address, uint8_t value);
```
- VRAM (0x8000-0x9FFF) accessible only during HBlank/VBlank (PPU modes 0, 1, 2)
- OAM (0xFE00-0xFE9F) accessible only during HBlank/VBlank (PPU modes 0, 1)
- Returns 0xFF if accessed during restricted modes
- PPU sets access permissions via callbacks

## Read/Write Operations

### Standard Access
```cpp
uint8_t value = memory.read(0xC000);      // Read from WRAM
memory.write(0xFF00, 0x20);                // Write to joypad register
```

### 16-bit Operations
```cpp
uint16_t address = memory.read16(0x0100); // Little-endian read
memory.write16(0xC000, 0x1234);           // Little-endian write
```
16-bit operations are always little-endian: low byte at address, high byte at address+1.

### Array Operator
```cpp
uint8_t value = memory[0x0100];  // Read-only access
```
Note: Non-const operator[] not provided to prevent bypassing write logic.

## Banking Examples

### MBC1 ROM Banking
```cpp
// Switch to ROM bank 5
memory.write(0x2000, 0x05);

// Now reads from 0x4000-0x7FFF access ROM bank 5
uint8_t data = memory.read(0x4000);
```

### MBC1 RAM Banking
```cpp
// Enable RAM
memory.write(0x0000, 0x0A);

// Select RAM bank 2
memory.write(0x4000, 0x02);

// Access RAM
memory.write(0xA000, 0x42);
uint8_t data = memory.read(0xA000);
```

### MBC3 with RTC
```cpp
// Latch clock data
memory.write(0x6000, 0x00);
memory.write(0x6000, 0x01);

// Read RTC seconds (bank 0x08)
memory.write(0x4000, 0x08);
uint8_t seconds = memory.read(0xA000);
```

## Implementation Details

### PIMPL Pattern
Uses Pointer to Implementation pattern:
- Public interface stable across changes
- Internal details hidden (banking state, ROM/RAM buffers, etc.)
- Faster compilation

### ROM/RAM Storage
- ROM stored in contiguous buffer (up to 8MB)
- External RAM stored separately (up to 128KB)
- Banking implemented via offset calculations
- No actual memory copying during bank switches

### Echo RAM
Reads/writes to 0xE000-0xFDFF mirror 0xC000-0xDDFF:
```cpp
memory.write(0xC000, 0x42);
uint8_t value = memory.read(0xE000);  // Returns 0x42
```

### Performance Considerations
- I/O callbacks add overhead to every read/write in I/O range
- Critical path optimized (banking checks before callback lookup)
- VRAM/OAM access checks bypass for most addresses

## Integration with Other Modules

### With PPU
```cpp
// PPU registers callbacks for VRAM/OAM access control
memory.registerIOReadCallback(0xFF44, [&ppu](uint16_t addr) {
    return ppu.readRegister(addr);
});

// PPU triggers DMA
ppu.writeRegister(0xFF46, 0xC1);  // Calls memory.triggerDMA(0xC1)
```

### With Timer
```cpp
memory.registerIOReadCallback(0xFF04, [&timer](uint16_t) {
    return timer.readDIV();
});

memory.registerIOWriteCallback(0xFF04, [&timer](uint16_t, uint8_t val) {
    timer.writeDIV(val);  // Writing any value resets to 0
});
```

### With Joypad
```cpp
memory.registerIOReadCallback(0xFF00, [&joypad](uint16_t) {
    return joypad.readP1();
});

memory.registerIOWriteCallback(0xFF00, [&joypad](uint16_t, uint8_t val) {
    joypad.writeP1(val);
});
```

## Cartridge Header Parsing

ROM header at 0x0100-0x014F contains:
```
0x0100-0x0103: Entry point (usually NOP + JP)
0x0104-0x0133: Nintendo logo (validated by boot ROM)
0x0134-0x0143: Title (11 or 15 bytes)
0x0144-0x0145: New licensee code
0x0146: SGB flag
0x0147: Cartridge type (MBC type)
0x0148: ROM size
0x0149: RAM size
0x014A: Destination code
0x014B: Old licensee code
0x014C: Mask ROM version
0x014D: Header checksum
0x014E-0x014F: Global checksum
```

`loadROM()` parses this header to:
- Detect MBC type
- Allocate appropriate RAM
- Validate checksums (optional)

## Usage Example
```cpp
GBMemory memory;

// Load cartridge ROM
std::vector<uint8_t> rom_data = loadFile("game.gb");
memory.loadROM(rom_data);

// Check MBC type
MBCType mbc = memory.getMBCType();
std::cout << "MBC: " << (int)mbc << "\n";

// Register I/O callbacks
memory.registerIOReadCallback(0xFF44, [&ppu](uint16_t addr) {
    return ppu.getLY();
});

// Access memory
uint8_t opcode = memory.read(0x0100);  // Read entry point
memory.write(0xC000, 0x42);            // Write to WRAM
```

## References
- [Pan Docs - Memory Map](https://gbdev.io/pandocs/Memory_Map.html)
- [Pan Docs - MBC](https://gbdev.io/pandocs/MBCs.html)
- [Cartridge Header](https://gbdev.io/pandocs/The_Cartridge_Header.html)
