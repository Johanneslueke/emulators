# APU (Audio Processing Unit) Module

**File**: [src/gbz80/GBAPU.hpp](../../src/gbz80/GBAPU.hpp)

## Overview
The APU class (GBAPU) implements the Game Boy's audio system, which features 4 sound channels mixed to stereo output. The current implementation is a register-accurate **stub** that maintains register state and timing without generating actual audio output.

## Sound Architecture

### Four Sound Channels

1. **Channel 1 (0xFF10-0xFF14)**: Square wave with frequency sweep
2. **Channel 2 (0xFF16-0xFF19)**: Square wave  
3. **Channel 3 (0xFF1A-0xFF1E)**: Programmable wave pattern
4. **Channel 4 (0xFF20-0xFF23)**: White noise

### Master Control
- **NR50 (0xFF24)**: Master volume & VIN mixing
- **NR51 (0xFF25)**: Sound panning (L/R selection)
- **NR52 (0xFF26)**: Master enable & channel status

## Register Map

### Channel 1: Square Wave with Sweep
```
NR10 (0xFF10): Sweep
  Bit 6-4: Sweep time (n/128 Hz)
  Bit 3:   Sweep direction (0=add, 1=subtract)
  Bit 2-0: Sweep shift

NR11 (0xFF11): Length timer & duty cycle
  Bit 7-6: Duty cycle (00=12.5%, 01=25%, 10=50%, 11=75%)
  Bit 5-0: Length timer (64 - n steps)

NR12 (0xFF12): Volume envelope
  Bit 7-4: Initial volume (0-15)
  Bit 3:   Envelope direction (0=decrease, 1=increase)
  Bit 2-0: Envelope sweep (n/64 seconds)

NR13 (0xFF13): Frequency low 8 bits (write-only)

NR14 (0xFF14): Control & frequency high 3 bits
  Bit 7:   Trigger (restart channel)
  Bit 6:   Length enable
  Bit 2-0: Frequency high 3 bits
```

### Channel 2: Square Wave
```
NR21 (0xFF16): Length timer & duty cycle
NR22 (0xFF17): Volume envelope
NR23 (0xFF18): Frequency low
NR24 (0xFF19): Control & frequency high
```
(Same format as Channel 1, but no sweep)

### Channel 3: Wave Output
```
NR30 (0xFF1A): DAC enable
  Bit 7: DAC on/off

NR31 (0xFF1B): Length timer (256 - n steps)

NR32 (0xFF1C): Output level
  Bit 6-5: Output level (00=mute, 01=100%, 10=50%, 11=25%)

NR33 (0xFF1D): Frequency low

NR34 (0xFF1E): Control & frequency high
  Bit 7: Trigger
  Bit 6: Length enable
  Bit 2-0: Frequency high

Wave RAM (0xFF30-0xFF3F): 32 4-bit samples
```

### Channel 4: Noise
```
NR41 (0xFF20): Length timer (64 - n steps)

NR42 (0xFF21): Volume envelope

NR43 (0xFF22): Frequency & randomness
  Bit 7-4: Clock shift
  Bit 3:   LFSR width (0=15-bit, 1=7-bit)
  Bit 2-0: Clock divider

NR44 (0xFF23): Control
  Bit 7: Trigger
  Bit 6: Length enable
```

### Master Control
```
NR50 (0xFF24): Master volume & VIN
  Bit 7:   VIN to left enable
  Bit 6-4: Left volume (0-7)
  Bit 3:   VIN to right enable
  Bit 2-0: Right volume (0-7)

NR51 (0xFF25): Sound panning
  Bit 7: Channel 4 to left
  Bit 6: Channel 3 to left
  Bit 5: Channel 2 to left
  Bit 4: Channel 1 to left
  Bit 3: Channel 4 to right
  Bit 2: Channel 3 to right
  Bit 1: Channel 2 to right
  Bit 0: Channel 1 to right

NR52 (0xFF26): Sound on/off
  Bit 7: All sound on/off
  Bit 3: Channel 4 status (read-only)
  Bit 2: Channel 3 status (read-only)
  Bit 1: Channel 2 status (read-only)
  Bit 0: Channel 1 status (read-only)
```

## Key Methods

### Lifecycle
```cpp
GBAPU();
void reset();
void step(uint32_t cycles);
```

### Register Access
```cpp
uint8_t readRegister(uint16_t address) const;
void writeRegister(uint16_t address, uint8_t value);
```

### State Query
```cpp
bool isEnabled() const;  // Returns NR52 bit 7
```

## Implementation Status

Current implementation is a **stub** that:
- ✓ Maintains all register state
- ✓ Provides read/write access to all APU registers
- ✓ Tracks enabled/disabled state
- ✗ Does not generate audio samples
- ✗ Does not process envelopes, sweeps, or length counters
- ✗ Does not output to audio device

### Why Stub?
Audio implementation is complex and not critical for:
- Core CPU/PPU emulation testing
- Visual ROM compatibility testing
- Debugging CPU/graphics issues

A full implementation would require:
- Sample generation for each channel
- Mixing and panning
- Audio driver (SDL, OpenAL, etc.)
- Resampling and buffering
- Significant additional complexity

## Usage Example

```cpp
GBAPU apu;

// Enable sound
apu.writeRegister(0xFF26, 0x80);  // Master enable

// Setup Channel 1 (square wave)
apu.writeRegister(0xFF11, 0x80);  // 50% duty, length = 64
apu.writeRegister(0xFF12, 0xF3);  // Volume 15, envelope up, period 3
apu.writeRegister(0xFF13, 0x00);  // Frequency low = 0
apu.writeRegister(0xFF14, 0x87);  // Trigger, length enable, freq high = 7

// Set panning (both channels to both speakers)
apu.writeRegister(0xFF25, 0xFF);

// Set volume (max)
apu.writeRegister(0xFF24, 0x77);

// Step APU (called from main loop)
apu.step(cycles);

// Read status
bool enabled = apu.isEnabled();
uint8_t ch1_status = apu.readRegister(0xFF26) & 0x01;
```

## Integration with VM

### Memory Callbacks
```cpp
// Register all APU registers (0xFF10-0xFF26, 0xFF30-0xFF3F)
for (uint16_t addr = 0xFF10; addr <= 0xFF26; addr++) {
    memory.registerIOReadCallback(addr, [&apu, addr](uint16_t) {
        return apu.readRegister(addr);
    });
    
    memory.registerIOWriteCallback(addr, [&apu, addr](uint16_t, uint8_t val) {
        apu.writeRegister(addr, val);
    });
}

// Wave RAM
for (uint16_t addr = 0xFF30; addr <= 0xFF3F; addr++) {
    memory.registerIOReadCallback(addr, [&apu, addr](uint16_t) {
        return apu.readRegister(addr);
    });
    
    memory.registerIOWriteCallback(addr, [&apu, addr](uint16_t, uint8_t val) {
        apu.writeRegister(addr, val);
    });
}
```

### Stepping
```cpp
void GBVM::step() {
    uint8_t cycles = machine.executeInstruction(memory);
    
    ppu.step(cycles);
    timer.step(cycles);
    apu.step(cycles);  // Step APU alongside other components
}
```

## Sound Characteristics

### Frequency Calculation
```
Channel 1/2/3: frequency = 131072 / (2048 - x) Hz
  where x = 11-bit value from NR13/NR23/NR33 and NR14/NR24/NR34
  
Channel 4: frequency = 524288 / r / 2^(s+1) Hz
  where r = clock divider (NR43 bits 2-0), s = clock shift (NR43 bits 7-4)
```

### Duty Cycles
```
00 = 12.5%: _-------_-------
01 = 25%:   __------__------
10 = 50%:   ____----____----
11 = 75%:   ______--______--
```

### Envelope
- Increases or decreases volume over time
- Step every n/64 seconds (n from NR12/NR22/NR42)
- Range: 0 (silent) to 15 (max)

### Sweep (Channel 1 only)
- Automatically modifies frequency
- Step every n/128 Hz (n from NR10)
- Can increase (add) or decrease (subtract) by shift amount

## Common Patterns

### Play Simple Tone
```asm
; 1000 Hz square wave
; Calculation: x = 2048 - 131072/1000 = 1917 = 0x77D

; Enable sound
ld a, $80
ld [$FF26], a

; Setup channel 1
ld a, $80        ; 50% duty
ld [$FF11], a
ld a, $F3        ; Volume 15, envelope up
ld [$FF12], a
ld a, $7D        ; Frequency low
ld [$FF13], a
ld a, $87        ; Trigger, freq high = 7
ld [$FF14], a

; Pan to both speakers
ld a, $FF
ld [$FF25], a

; Max volume
ld a, $77
ld [$FF24], a
```

### Custom Wave Sound
```asm
; Load wave RAM (sawtooth)
ld hl, $FF30
ld b, 16
ld a, 0
:loop
    ld [hl+], a
    add 16        ; Increment by 16 each sample
    dec b
    jr nz, :loop

; Enable wave channel
ld a, $80
ld [$FF1A], a

; Setup wave channel
ld a, 0          ; Length = 256
ld [$FF1B], a
ld a, $20        ; 100% volume
ld [$FF1C], a
ld a, $00        ; Frequency low
ld [$FF1D], a
ld a, $87        ; Trigger, freq high
ld [$FF1E], a
```

### White Noise
```asm
; Setup noise channel
ld a, 0          ; Length = 64
ld [$FF20], a
ld a, $F3        ; Volume 15, envelope up
ld [$FF21], a
ld a, $50        ; Medium frequency, 15-bit LFSR
ld [$FF22], a
ld a, $80        ; Trigger
ld [$FF23], a
```

## Debugging

### Dump APU State
```cpp
void dumpAPUState(const GBAPU& apu) {
    std::cout << "APU State:\n";
    std::cout << "  Master: " << (apu.isEnabled() ? "ON" : "OFF") << "\n";
    
    uint8_t nr52 = apu.readRegister(0xFF26);
    std::cout << "  Ch1: " << ((nr52 & 0x01) ? "ON" : "OFF") << "\n";
    std::cout << "  Ch2: " << ((nr52 & 0x02) ? "ON" : "OFF") << "\n";
    std::cout << "  Ch3: " << ((nr52 & 0x04) ? "ON" : "OFF") << "\n";
    std::cout << "  Ch4: " << ((nr52 & 0x08) ? "ON" : "OFF") << "\n";
    
    uint8_t nr50 = apu.readRegister(0xFF24);
    std::cout << "  Volume L: " << ((nr50 >> 4) & 0x07) << "\n";
    std::cout << "  Volume R: " << (nr50 & 0x07) << "\n";
    
    uint8_t nr51 = apu.readRegister(0xFF25);
    std::cout << "  Panning: 0x" << std::hex << (int)nr51 << "\n";
}
```

## Future Full Implementation

A complete APU would include:

### Sample Generation
```cpp
class GBAPU {
    // Generate audio samples
    void generateSamples(int16_t* buffer, size_t count);
    
    // Per-channel synthesis
    int16_t generateSquare1();
    int16_t generateSquare2();
    int16_t generateWave();
    int16_t generateNoise();
};
```

### Audio Output
```cpp
// SDL example
SDL_AudioSpec spec;
spec.freq = 44100;
spec.format = AUDIO_S16SYS;
spec.channels = 2;
spec.samples = 512;
spec.callback = audioCallback;

SDL_OpenAudio(&spec, nullptr);
SDL_PauseAudio(0);
```

### Timing
- APU runs at 2 MHz (double CPU speed)
- Sample rate typically 44100 Hz or 48000 Hz
- Requires resampling and buffering

## References
- [Pan Docs - Sound Controller](https://gbdev.io/pandocs/Sound_Controller.html)
- [Game Boy Sound Hardware](https://gbdev.gg8.se/wiki/articles/Gameboy_sound_hardware)
- [GBSoundDemo ROM](https://github.com/gb-archive/gbsound)
- [blargg's test ROMs](https://github.com/retrio/gb-test-roms)
