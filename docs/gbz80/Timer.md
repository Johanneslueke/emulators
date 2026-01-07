# Timer Module

**File**: [src/gbz80/GBTimer.hpp](../../src/gbz80/GBTimer.hpp)

## Overview
The Timer class (GBTimer) implements the Game Boy's programmable timer system, which includes a divider register (DIV) that increments at a fixed rate and a timer counter (TIMA) that increments at a configurable frequency. Timer overflow generates an interrupt, commonly used for music tempo, animation timing, and game logic.

## Timer Registers

### DIV (0xFF04) - Divider Register
- **Read**: Returns upper 8 bits of internal 16-bit counter
- **Write**: Any write resets counter to 0 (write value is ignored)
- **Frequency**: Increments at 16384 Hz (CPU clock / 256)
- **Use**: Free-running clock, random number generation

### TIMA (0xFF05) - Timer Counter
- **Read**: Returns current timer value
- **Write**: Sets timer value
- **Behavior**: Increments at rate specified by TAC
- **Overflow**: When TIMA overflows (0xFF → 0x00):
  - TIMA reloaded with TMA value
  - Timer interrupt requested (bit 2 of IF)

### TMA (0xFF06) - Timer Modulo
- **Read/Write**: Reload value for TIMA on overflow
- **Purpose**: Allows timer to count from arbitrary starting point
- **Example**: TMA=0xF0 → TIMA counts 0xF0-0xFF (16 cycles before overflow)

### TAC (0xFF07) - Timer Control
```
Bit 2: Timer Enable (0=Off, 1=On)
Bit 1-0: Clock Select (frequency)
  00 = 4096 Hz   (CPU clock / 1024)
  01 = 262144 Hz (CPU clock / 16)
  10 = 65536 Hz  (CPU clock / 64)
  11 = 16384 Hz  (CPU clock / 256)
Bits 3-7: Unused (read as 1)
```

## Frequencies

| TAC Bits | Frequency | CPU Divider | Cycles per Tick |
|----------|-----------|-------------|-----------------|
| 00 | 4096 Hz | ÷1024 | 1024 |
| 01 | 262144 Hz | ÷16 | 16 |
| 10 | 65536 Hz | ÷64 | 64 |
| 11 | 16384 Hz | ÷256 | 256 |

**DIV Frequency**: 16384 Hz (÷256) - always running

## Key Methods

### Lifecycle
```cpp
GBTimer();
void reset();
void step(uint32_t cycles);
```
`step()` called each instruction with CPU cycle count.

### Register Access
```cpp
uint8_t readDIV() const;       // Read DIV (0xFF04)
void writeDIV(uint8_t value);  // Reset DIV to 0

uint8_t readTIMA() const;      // Read TIMA (0xFF05)
void writeTIMA(uint8_t value); // Write TIMA

uint8_t readTMA() const;       // Read TMA (0xFF06)
void writeTMA(uint8_t value);  // Write TMA

uint8_t readTAC() const;       // Read TAC (0xFF07)
void writeTAC(uint8_t value);  // Write TAC, update frequency
```

### Interrupt Handling
```cpp
bool isInterruptPending() const;
void clearInterruptPending();
```
Checked by VM after each instruction to request timer interrupt.

## Implementation Details

### Internal State
```cpp
private:
    uint16_t div_counter_;   // 16-bit DIV counter (DIV = upper 8 bits)
    uint16_t tima_counter_;  // 16-bit TIMA counter for precision
    
    uint8_t div_;            // DIV register (upper 8 bits of div_counter_)
    uint8_t tima_;           // TIMA register
    uint8_t tma_;            // TMA register
    uint8_t tac_;            // TAC register
    
    bool timer_enabled_;     // Timer enable flag (TAC bit 2)
    TimerFrequency frequency_; // Selected frequency
    bool interrupt_pending_; // Interrupt requested
```

### DIV Counting
```cpp
void step(uint32_t cycles) {
    // DIV always increments (free-running)
    div_counter_ += cycles;
    div_ = (div_counter_ >> 8) & 0xFF;  // Upper 8 bits
    
    if (timer_enabled_) {
        // TIMA increments based on frequency
        // ...
    }
}
```

### TIMA Overflow
```cpp
void step(uint32_t cycles) {
    if (timer_enabled_) {
        tima_counter_ += cycles;
        
        uint16_t threshold = getTimerThreshold();
        while (tima_counter_ >= threshold) {
            tima_counter_ -= threshold;
            tima_++;
            
            if (tima_ == 0) {  // Overflow
                tima_ = tma_;  // Reload from TMA
                interrupt_pending_ = true;
            }
        }
    }
}
```

### Threshold Calculation
```cpp
uint16_t getTimerThreshold() const {
    switch (frequency_) {
        case TimerFrequency::Hz_4096:   return 1024;  // Slowest
        case TimerFrequency::Hz_16384:  return 256;
        case TimerFrequency::Hz_65536:  return 64;
        case TimerFrequency::Hz_262144: return 16;    // Fastest
    }
}
```

## Usage Examples

### Basic Timer Setup
```cpp
GBTimer timer;

// Set timer to overflow every ~61 Hz
timer.writeTMA(0x00);       // Reload from 0
timer.writeTIMA(0x00);      // Start at 0
timer.writeTAC(0x05);       // Enable + 4096 Hz

// Run for one frame
timer.step(70224);  // ~16.7ms worth of cycles

// Check interrupt
if (timer.isInterruptPending()) {
    std::cout << "Timer overflow occurred\n";
    timer.clearInterruptPending();
}
```

### Music Tempo Timer
```cpp
// Setup ~60 Hz timer for music
// 4096 Hz / 68 = ~60.2 Hz
timer.writeTMA(256 - 68);   // Reload at 188
timer.writeTIMA(256 - 68);  // Start at 188
timer.writeTAC(0x04);       // Enable + 4096 Hz

// In interrupt handler
void onTimerInterrupt() {
    playNextMusicNote();
    timer.clearInterruptPending();
}
```

### Random Number Generation
```cpp
uint8_t getRandom() {
    // DIV increments rapidly and unpredictably from player input timing
    return timer.readDIV();
}
```

### High-Precision Timing
```cpp
// Use fastest timer for precise delays
timer.writeTMA(0xF0);      // Overflow after 16 counts
timer.writeTIMA(0xF0);     // Start at 0xF0
timer.writeTAC(0x05);      // Enable + 262144 Hz (fastest)

// Each overflow = 16/262144 = ~61 microseconds
```

## Integration with VM

### Memory Callbacks
```cpp
memory.registerIOReadCallback(0xFF04, [&timer](uint16_t) {
    return timer.readDIV();
});

memory.registerIOWriteCallback(0xFF04, [&timer](uint16_t, uint8_t val) {
    timer.writeDIV(val);  // Resets DIV to 0
});

// Similar for 0xFF05 (TIMA), 0xFF06 (TMA), 0xFF07 (TAC)
```

### Interrupt Handling
```cpp
// In VM main loop
void GBVM::step() {
    uint8_t cycles = machine.executeInstruction(memory);
    
    timer.step(cycles);
    
    if (timer.isInterruptPending()) {
        uint8_t if_reg = memory.read(0xFF0F);
        memory.write(0xFF0F, if_reg | 0x04);  // Set timer interrupt bit
        timer.clearInterruptPending();
    }
}
```

## Common Use Cases

### 1. Music and Sound Effects
Most games use timer for music timing:
```asm
; Setup timer for music (60 Hz)
ld a, $BC        ; TMA = 188 (256-68)
ld [$FF06], a
ld a, $BC
ld [$FF05], a    ; TIMA = 188
ld a, $04        ; Enable, 4096 Hz
ld [$FF07], a

; Enable timer interrupt
ld a, [$FFFF]    ; Read IE
or $04           ; Enable timer interrupt
ld [$FFFF], a

; In timer ISR at 0x0050
push af
call UpdateMusic
pop af
reti
```

### 2. Animation Timing
Frame-based animation:
```cpp
// 30 FPS animation (overflow every 2 frames)
// 4096 Hz / 136 = ~30.1 Hz
timer.writeTMA(256 - 136);
timer.writeTIMA(256 - 136);
timer.writeTAC(0x04);

int frame_counter = 0;
void onTimerInterrupt() {
    frame_counter++;
    updateSprites();
}
```

### 3. Game Logic Tick
Fixed timestep game updates:
```cpp
// 30 Hz game tick
timer.writeTMA(256 - 136);
timer.writeTIMA(256 - 136);
timer.writeTAC(0x04);

void gameLoop() {
    while (running) {
        if (timer.isInterruptPending()) {
            updateGameLogic();  // 30 times per second
            timer.clearInterruptPending();
        }
        renderFrame();
    }
}
```

## Timing Precision

### Cycle Accuracy
Timer implementation is cycle-accurate:
- Uses 16-bit internal counters for precision
- Accumulates cycles, triggers overflow at exact threshold
- Multiple overflows per step handled correctly

### Example Calculation
```
TAC = 0x05 (enabled, 4096 Hz)
TMA = 0xF0 (reload value)
TIMA = 0xF0 (start value)

Cycles until first overflow:
  Threshold = 1024 cycles per TIMA increment
  TIMA counts: 0xF0 → 0xFF (16 increments)
  Total cycles: 16 * 1024 = 16,384 cycles

Time until overflow:
  16,384 / 4,194,304 Hz = ~3.9 ms
```

## Edge Cases

### DIV Reset
Writing to DIV resets the entire 16-bit counter:
```cpp
timer.writeDIV(0x00);  // Counter = 0x0000
timer.writeDIV(0xFF);  // Counter = 0x0000 (value ignored!)
```

### TIMA Write During Overflow
Writing to TIMA on the same cycle as overflow:
- Write takes priority
- Interrupt still triggered (implementation dependent)
- Real hardware behavior is complex

### Disabling Timer Mid-Count
Disabling timer (TAC bit 2 = 0):
- TIMA stops incrementing
- DIV continues (always enabled)
- Re-enabling resumes from current TIMA value

## Debugging

### Dump Timer State
```cpp
void dumpTimerState(const GBTimer& timer) {
    std::cout << "Timer State:\n";
    std::cout << "  DIV:  0x" << std::hex << (int)timer.readDIV() << "\n";
    std::cout << "  TIMA: 0x" << std::hex << (int)timer.readTIMA() << "\n";
    std::cout << "  TMA:  0x" << std::hex << (int)timer.readTMA() << "\n";
    std::cout << "  TAC:  0x" << std::hex << (int)timer.readTAC();
    
    uint8_t tac = timer.readTAC();
    std::cout << " [" << (tac & 0x04 ? "ON" : "OFF");
    const char* freq[] = {"4096Hz", "262144Hz", "65536Hz", "16384Hz"};
    std::cout << ", " << freq[tac & 0x03] << "]\n";
    
    std::cout << "  Interrupt: " << timer.isInterruptPending() << "\n";
}
```

### Monitor Overflows
```cpp
uint32_t overflow_count = 0;
while (running) {
    timer.step(cycles);
    if (timer.isInterruptPending()) {
        overflow_count++;
        std::cout << "Timer overflow #" << overflow_count << "\n";
        timer.clearInterruptPending();
    }
}
```

## Performance Considerations

- Timer checking adds minimal overhead
- Only active when enabled (TAC bit 2)
- DIV always runs but very lightweight
- No system calls or I/O

## References
- [Pan Docs - Timer](https://gbdev.io/pandocs/Timer_and_Divider_Registers.html)
- [Timer Obscure Behavior](https://github.com/AntonioND/giibiiadvance/blob/master/docs/TCAGBD.pdf)
