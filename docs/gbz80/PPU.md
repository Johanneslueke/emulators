# PPU (Picture Processing Unit) Module

**File**: [src/gbz80/GBPPU.hpp](../../src/gbz80/GBPPU.hpp)

## Overview
The PPU (GBPPU class) implements the Game Boy's LCD display controller. It manages the 160×144 pixel screen, renders background, window, and sprites, and generates timing-accurate video signals with proper LCD modes and interrupts.

## Display Specifications

- **Resolution**: 160×144 pixels
- **Refresh Rate**: ~59.7 Hz
- **Colors**: 4 shades of gray (2-bit per pixel)
  - 0: White (lightest)
  - 1: Light gray
  - 2: Dark gray  
  - 3: Black (darkest)
- **Tile System**: 8×8 pixel tiles
- **Tile Maps**: 32×32 tiles (256×256 pixels)

## LCD Modes

The PPU operates in a state machine with 4 modes:

| Mode | Name | Duration | Description |
|------|------|----------|-------------|
| 0 | HBlank | 204 dots | Horizontal blank, VRAM/OAM accessible |
| 1 | VBlank | 4560 dots/line × 10 lines | Vertical blank, full access |
| 2 | OAM Search | 80 dots | Scanning OAM for sprites, VRAM accessible |
| 3 | Pixel Transfer | 172 dots | Drawing pixels, VRAM/OAM inaccessible |

**Timing**:
- One scanline (line 0-143): Mode 2 (80) → Mode 3 (172) → Mode 0 (204) = **456 dots**
- VBlank (line 144-153): Mode 1 for 10 lines = **4560 dots**
- Full frame: 154 lines × 456 dots = **70,224 dots** (~16.74ms @ 4.194 MHz)

## PPU Registers (0xFF40-0xFF4B)

### LCDC (0xFF40) - LCD Control
```
Bit 7: LCD Enable (0=Off, 1=On)
Bit 6: Window Tile Map (0=9800-9BFF, 1=9C00-9FFF)
Bit 5: Window Enable (0=Off, 1=On)
Bit 4: BG/Window Tile Data (0=8800-97FF signed, 1=8000-8FFF unsigned)
Bit 3: BG Tile Map (0=9800-9BFF, 1=9C00-9FFF)
Bit 2: Sprite Size (0=8x8, 1=8x16)
Bit 1: Sprite Enable (0=Off, 1=On)
Bit 0: BG/Window Enable (0=Off, 1=On) [Priority on CGB]
```

### STAT (0xFF41) - LCD Status
```
Bit 6: LYC=LY Interrupt Enable
Bit 5: Mode 2 OAM Interrupt Enable
Bit 4: Mode 1 VBlank Interrupt Enable
Bit 3: Mode 0 HBlank Interrupt Enable
Bit 2: LYC=LY Flag (1 when LY==LYC)
Bit 1-0: Mode Flag (read-only)
```

### Scrolling
- **SCY (0xFF42)**: Background Scroll Y
- **SCX (0xFF43)**: Background Scroll X

### LY/LYC
- **LY (0xFF44)**: Current scanline (0-153, read-only)
- **LYC (0xFF45)**: LY Compare for coincidence interrupt

### DMA
- **DMA (0xFF46)**: OAM DMA transfer source (high byte)

### Palettes (DMG)
- **BGP (0xFF47)**: Background Palette
- **OBP0 (0xFF48)**: Sprite Palette 0
- **OBP1 (0xFF49)**: Sprite Palette 1

Format: `[11][10][01][00]` - 2 bits per color (colors 3, 2, 1, 0)

### Window Position
- **WY (0xFF4A)**: Window Y Position
- **WX (0xFF4B)**: Window X Position (offset by 7)

## Memory Regions

### VRAM (0x8000-0x9FFF) - 8KB
```
0x8000-0x87FF: Tile Data Block 0 (tiles 0-127)
0x8800-0x8FFF: Tile Data Block 1 (tiles 128-255)
0x9000-0x97FF: Tile Data Block 2 (tiles -128 to -1, signed)
0x9800-0x9BFF: Background Tile Map 0 (32×32)
0x9C00-0x9FFF: Background Tile Map 1 (32×32)
```

### OAM (0xFE00-0xFE9F) - 160 bytes
Sprite Attribute Table: 40 sprites × 4 bytes each

Each sprite entry:
```
Byte 0: Y Position (offset by 16)
Byte 1: X Position (offset by 8)
Byte 2: Tile Number
Byte 3: Flags
  Bit 7: Priority (0=Above BG, 1=Behind BG colors 1-3)
  Bit 6: Y Flip
  Bit 5: X Flip
  Bit 4: Palette (0=OBP0, 1=OBP1)
  Bits 3-0: Unused
```

## Rendering Pipeline

### Frame Rendering Sequence
```mermaid
stateDiagram-v2
    [*] --> Mode2: LY=0
    Mode2 --> Mode3: 80 dots (OAM Search)
    Mode3 --> Mode0: 172 dots (Pixel Transfer)
    Mode0 --> Mode2: 204 dots (HBlank), LY++
    Mode0 --> Mode1: LY=144 (Enter VBlank)
    Mode1 --> Mode2: LY=154 (Frame complete)
```

### Per-Scanline Rendering (LY 0-143)
1. **Mode 2 (OAM Search)**: Find up to 10 sprites on current line
2. **Mode 3 (Pixel Transfer)**: Render 160 pixels
   - Fetch background tile
   - Fetch window tile (if enabled and visible)
   - Fetch sprite pixels
   - Mix with priority rules
   - Apply palettes
3. **Mode 0 (HBlank)**: Wait for next line

### Priority Rules
1. Backdrop (color 0) is always behind everything
2. Sprites with priority=0 are above BG/Window
3. Sprites with priority=1 are behind BG/Window colors 1-3
4. Among overlapping sprites, lower X has priority
5. If X is equal, earlier sprite in OAM has priority

## Key Methods

### Lifecycle
```cpp
GBPPU();
void reset();
void step(uint32_t cycles);
```

### Interrupts
```cpp
void setInterruptCallback(InterruptCallback callback);
```
Callback invoked when STAT or VBlank interrupt triggered:
```cpp
ppu.setInterruptCallback([&vm](uint8_t interrupt_bit) {
    vm.requestInterrupt(interrupt_bit);
});
```

### Register Access
```cpp
uint8_t readRegister(uint16_t address) const;
void writeRegister(uint16_t address, uint8_t value);
```

### VRAM Access
```cpp
uint8_t readVRAM(uint16_t address) const;
void writeVRAM(uint16_t address, uint8_t value);
```
Returns 0xFF if accessed during mode 3 (enforces LCD timing).

```cpp
uint8_t peekVRAM(uint16_t address) const;
void pokeVRAM(uint16_t address, uint8_t value);
```
Bypass mode restrictions (for debugging).

### Framebuffer Access
```cpp
const std::array<uint8_t, 160 * 144>& getFramebuffer() const;
```
Returns pixel shades (0-3) in row-major order.

### OAM Access
```cpp
uint8_t readOAM(uint16_t address) const;
void writeOAM(uint16_t address, uint8_t value);
```

### State Queries
```cpp
LCDMode getMode() const;
uint8_t getLY() const;
bool isLCDEnabled() const;
```

## STAT Interrupts

STAT register can trigger LCD interrupt (bit 1 of IF) on:
- **LYC=LY**: Scanline coincidence (bit 6 of STAT)
- **Mode 2**: OAM search start (bit 5)
- **Mode 1**: VBlank start (bit 4)
- **Mode 0**: HBlank start (bit 3)

Note: VBlank also triggers separate VBlank interrupt (bit 0 of IF).

## Implementation Details

### Internal State
```cpp
private:
    PPURegisters regs_;              // Control registers
    std::array<uint8_t, 8192> vram_; // VRAM buffer
    std::array<Sprite, 40> oam_;     // Sprite table
    std::array<uint8_t, 23040> framebuffer_;  // 160×144 pixels
    
    LCDMode mode_;
    uint32_t dots_;                  // Dot counter within mode
    bool frame_ready_;               // New frame available
```

### Timing Accuracy
- PPU is cycle-accurate at dot level (1 dot = 1 M-cycle)
- Mode transitions trigger callbacks
- LY increments at precise timings
- STAT interrupts fire on mode changes

### Optimization Opportunities
- Full frame buffering (not line-by-line)
- Sprite caching per scanline
- Dirty rectangle tracking
- Palette lookup tables

## Usage Example

```cpp
GBPPU ppu;
ppu.reset();

// Wire interrupt callback
ppu.setInterruptCallback([&vm](uint8_t bit) {
    vm.requestInterrupt(bit);
});

// Main loop
while (running) {
    uint8_t cycles = cpu.executeInstruction(memory);
    ppu.step(cycles);
    
    // Check for new frame
    if (ppu.isFrameReady()) {
        const auto& fb = ppu.getFramebuffer();
        renderToScreen(fb);
        ppu.clearFrameReady();
    }
}
```

## Common Patterns

### Waiting for VBlank
```cpp
// Typical game loop
while (true) {
    // Wait for VBlank
    while (ppu.getLY() < 144) {
        // CPU continues running
    }
    
    // Now in VBlank, safe to update VRAM
    memory.write(0x9800, 0x01);
    
    // Wait for VBlank end
    while (ppu.getLY() >= 144) {
        // ...
    }
}
```

### DMA Transfer
```cpp
// Copy sprite data to OAM
void copySpritesViaRealistic DMA() {
    // Write source address high byte to DMA register
    memory.write(0xFF46, 0xC1);  // Copy from 0xC100-0xC19F
    
    // Wait 160 M-cycles (DMA completes)
    for (int i = 0; i < 160; i++) {
        ppu.step(4);  // 4 dots = 1 M-cycle
    }
}
```

## Debugging

### Tile Viewer
```cpp
void dumpTiles(const GBPPU& ppu) {
    for (int tile = 0; tile < 384; tile++) {
        uint16_t addr = 0x8000 + tile * 16;
        for (int row = 0; row < 8; row++) {
            uint8_t low = ppu.peekVRAM(addr + row * 2);
            uint8_t high = ppu.peekVRAM(addr + row * 2 + 1);
            // Decode tile row...
        }
    }
}
```

### Background Viewer
```cpp
void dumpBackground(const GBPPU& ppu) {
    uint16_t map_base = (ppu.readRegister(0xFF40) & 0x08) ? 0x9C00 : 0x9800;
    for (int ty = 0; ty < 32; ty++) {
        for (int tx = 0; tx < 32; tx++) {
            uint8_t tile = ppu.peekVRAM(map_base + ty * 32 + tx);
            // Render tile...
        }
    }
}
```

## References
- [Pan Docs - Video Display](https://gbdev.io/pandocs/Rendering.html)
- [Pan Docs - PPU](https://gbdev.io/pandocs/pixel_fifo.html)
- [The Ultimate Game Boy Talk](https://www.youtube.com/watch?v=HyzD8pNlpwI)
