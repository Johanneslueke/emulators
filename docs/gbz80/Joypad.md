# Joypad Module

**File**: [src/gbz80/GBJoypad.hpp](../../src/gbz80/GBJoypad.hpp)

## Overview
The Joypad class (GBJoypad) implements the Game Boy's button matrix input system. It manages the P1 register (0xFF00), which uses a multiplexed design to read 8 buttons through a 4-bit interface, and generates joypad interrupts on button presses.

## Hardware Design

### Button Matrix
The Game Boy has 8 buttons organized into two groups:

| Group | Bit | Button |
|-------|-----|--------|
| **Direction** | 0 | Right |
| | 1 | Left |
| | 2 | Up |
| | 3 | Down |
| **Action** | 4 | A |
| | 5 | B |
| | 6 | Select |
| | 7 | Start |

### P1 Register (0xFF00)
```
Bit 7-6: Not used (read as 1)
Bit 5:   P15 Select Action buttons    (0=Select)
Bit 4:   P14 Select Direction buttons (0=Select)
Bit 3:   P13 Input: Down  or Start    (0=Pressed)
Bit 2:   P12 Input: Up    or Select   (0=Pressed)
Bit 1:   P11 Input: Left  or B        (0=Pressed)
Bit 0:   P10 Input: Right or A        (0=Pressed)

Note: All signals are active low (0 = pressed/selected)
```

### Reading Buttons
To read buttons, software must:
1. Write to P1 to select button group (bit 4 or 5 set to 0)
2. Read lower 4 bits of P1 for button states
3. Multiple groups can be selected simultaneously (both bits 4 and 5 = 0)

## Key Methods

### Lifecycle
```cpp
GBJoypad();
void reset();
```

### Register Access
```cpp
uint8_t readP1() const;
void writeP1(uint8_t value);
```
**P1 Read**: Returns current button states for selected group(s).
**P1 Write**: Selects which button group(s) to read (bits 4-5).

### Button State Management
```cpp
void pressButton(JoypadButton button);
void releaseButton(JoypadButton button);
bool isButtonPressed(JoypadButton button) const;
```

### Interrupt Handling
```cpp
bool isInterruptPending() const;
void clearInterruptPending();
```
Joypad interrupt (bit 4 of IF) is requested when any button transitions from released to pressed.

## Button Enum
```cpp
enum class JoypadButton : uint8_t {
    Right  = 0x01,
    Left   = 0x02,
    Up     = 0x04,
    Down   = 0x08,
    A      = 0x10,
    B      = 0x20,
    Select = 0x40,
    Start  = 0x80
};
```

## Reading Pattern

### Standard Button Read
```asm
; Read direction buttons
ld a, $20        ; Select direction group (bit 5 = 0)
ld [$FF00], a    ; Write to P1
ld a, [$FF00]    ; Read button states
ld a, [$FF00]    ; Read again (required for stability)
cpl              ; Invert (now 1 = pressed)
and $0F          ; Mask to lower 4 bits
ld b, a          ; Store direction state

; Read action buttons  
ld a, $10        ; Select action group (bit 4 = 0)
ld [$FF00], a    ; Write to P1
ld a, [$FF00]    ; Read button states
ld a, [$FF00]    ; Read again
cpl              ; Invert
and $0F          ; Mask
ld c, a          ; Store action state

; Reset P1
ld a, $30        ; Deselect both groups
ld [$FF00], a
```

### C++ Equivalent
```cpp
// Read directions
memory.write(0xFF00, 0x20);  // Select directions
uint8_t dir = memory.read(0xFF00);
dir = ~dir & 0x0F;  // Invert and mask

// Read actions
memory.write(0xFF00, 0x10);  // Select actions
uint8_t act = memory.read(0xFF00);
act = ~act & 0x0F;  // Invert and mask

// Check specific button
bool right_pressed = dir & 0x01;
bool a_pressed = act & 0x01;
```

## Implementation Details

### Internal State
```cpp
private:
    uint8_t button_state_;       // Bitmap: 1=not pressed, 0=pressed
    uint8_t p1_;                 // Current P1 register value
    bool select_buttons_;        // Bit 5: select action buttons
    bool select_directions_;     // Bit 4: select direction buttons
    bool interrupt_pending_;     // Interrupt requested
```

### State Updates
When button is pressed:
1. Clear corresponding bit in `button_state_`
2. Call `updateP1()` to recalculate P1 value
3. Set `interrupt_pending_` flag
4. VM polls interrupt flag and requests joypad interrupt if needed

### P1 Calculation
```cpp
void updateP1() {
    p1_ = 0xCF;  // Bits 7-6 always 1, 5-4 from selection, 3-0 calculated
    
    // Set selection bits
    if (!select_buttons_)   p1_ &= ~0x20;  // Clear bit 5
    if (!select_directions_) p1_ &= ~0x10;  // Clear bit 4
    
    // Calculate input bits based on selection
    uint8_t input = 0x0F;  // Default: all released (1)
    
    if (!select_directions_) {
        // Direction buttons
        if (button_state_ & JoypadButton::Right) input &= ~0x01;
        if (button_state_ & JoypadButton::Left)  input &= ~0x02;
        if (button_state_ & JoypadButton::Up)    input &= ~0x04;
        if (button_state_ & JoypadButton::Down)  input &= ~0x08;
    }
    
    if (!select_buttons_) {
        // Action buttons
        if (button_state_ & JoypadButton::A)      input &= ~0x01;
        if (button_state_ & JoypadButton::B)      input &= ~0x02;
        if (button_state_ & JoypadButton::Select) input &= ~0x04;
        if (button_state_ & JoypadButton::Start)  input &= ~0x08;
    }
    
    p1_ = (p1_ & 0xF0) | input;
}
```

## Interrupt Generation

### When Interrupt is Generated
- Any button press (transition from 1 to 0)
- Not on button release
- Not on repeated reads while held
- Interrupt bit set immediately when button pressed

### Interrupt Handling Flow
```mermaid
sequenceDiagram
    participant Input as InputDriver
    participant Joypad as GBJoypad
    participant VM as GBVM
    participant CPU as Machine
    
    Input->>Joypad: pressButton(A)
    Joypad->>Joypad: Set interrupt_pending_
    VM->>Joypad: isInterruptPending()
    Joypad-->>VM: true
    VM->>VM: Request interrupt (bit 4 of IF)
    VM->>Joypad: clearInterruptPending()
    VM->>CPU: Check interrupts
    alt IE & IF & 0x10 (joypad enabled)
        CPU->>CPU: Push PC
        CPU->>CPU: Jump to 0x0060
    end
```

### STOP Mode Wake-up
- Pressing any button while in STOP mode wakes the CPU
- STOP mode halts CPU and LCD until joypad interrupt
- Used for power saving in games

## Usage Examples

### Basic Input Handling
```cpp
GBJoypad joypad;

// Press button
joypad.pressButton(JoypadButton::A);

// Check state
if (joypad.isButtonPressed(JoypadButton::A)) {
    std::cout << "A is pressed\n";
}

// Release button
joypad.releaseButton(JoypadButton::A);
```

### Integration with InputDriver
```cpp
void InputDriver::handleKey(char key, GBJoypad& joypad) {
    switch (key) {
        case 'z': joypad.pressButton(JoypadButton::A); break;
        case 'x': joypad.pressButton(JoypadButton::B); break;
        // ... more keys
    }
    
    pressed_keys_ |= getMaskForKey(key);
}

void InputDriver::releaseAllKeys(GBJoypad& joypad) {
    if (pressed_keys_ & MASK_A) joypad.releaseButton(JoypadButton::A);
    if (pressed_keys_ & MASK_B) joypad.releaseButton(JoypadButton::B);
    // ... more buttons
    
    pressed_keys_ = 0;
}
```

### Memory Integration
```cpp
// VM wires joypad to memory
memory.registerIOReadCallback(0xFF00, [&joypad](uint16_t) {
    return joypad.readP1();
});

memory.registerIOWriteCallback(0xFF00, [&joypad](uint16_t, uint8_t val) {
    joypad.writeP1(val);
});

// VM checks for interrupt
if (joypad.isInterruptPending()) {
    uint8_t if_reg = memory.read(0xFF0F);
    memory.write(0xFF0F, if_reg | 0x10);  // Set bit 4
    joypad.clearInterruptPending();
}
```

## Testing

### Button Matrix Test
```cpp
void testButtonMatrix() {
    GBJoypad joypad;
    GBMemory memory;
    
    // Wire up
    memory.registerIOReadCallback(0xFF00, [&](uint16_t) {
        return joypad.readP1();
    });
    memory.registerIOWriteCallback(0xFF00, [&](uint16_t, uint8_t v) {
        joypad.writeP1(v);
    });
    
    // Press Right
    joypad.pressButton(JoypadButton::Right);
    
    // Select directions
    memory.write(0xFF00, 0x20);
    uint8_t p1 = memory.read(0xFF00);
    
    assert((p1 & 0x01) == 0);  // Right pressed (bit 0 = 0)
    assert((p1 & 0x0E) == 0x0E);  // Others not pressed
    
    // Select actions (Right shouldn't appear)
    memory.write(0xFF00, 0x10);
    p1 = memory.read(0xFF00);
    assert((p1 & 0x0F) == 0x0F);  // No actions pressed
}
```

## Common Patterns in Games

### Button Debouncing
```asm
; Wait for button release
:wait_release
    ld a, $10        ; Select action group
    ld [$FF00], a
    ld a, [$FF00]
    ld a, [$FF00]
    and $01          ; Check A button
    jr z, :wait_release  ; Loop while pressed
```

### Detect New Press (Not Held)
```asm
; Compare current state with previous
ld a, [old_buttons]
cpl
and b            ; b = current buttons
; a now has only newly pressed buttons
```

### Simultaneous Reads
```asm
; Read both groups at once
ld a, $00        ; Select both groups
ld [$FF00], a
ld a, [$FF00]
ld a, [$FF00]
; Lower 4 bits now show OR of all pressed buttons
```

## Timing Considerations

### Settling Time
- Reading P1 immediately after writing may return incorrect value
- Hardware needs ~1 cycle for signals to settle
- Games typically read twice: discard first, use second
- Emulator should handle this correctly (no delay simulation usually needed)

### Interrupt Latency
- Interrupt set immediately on button press
- CPU services interrupt based on IME and IE settings
- Typical latency: 5-20 cycles

## Debugging

### Dump Joypad State
```cpp
void dumpJoypadState(const GBJoypad& joypad) {
    std::cout << "Joypad State:\n";
    std::cout << "  Right:  " << joypad.isButtonPressed(JoypadButton::Right) << "\n";
    std::cout << "  Left:   " << joypad.isButtonPressed(JoypadButton::Left) << "\n";
    std::cout << "  Up:     " << joypad.isButtonPressed(JoypadButton::Up) << "\n";
    std::cout << "  Down:   " << joypad.isButtonPressed(JoypadButton::Down) << "\n";
    std::cout << "  A:      " << joypad.isButtonPressed(JoypadButton::A) << "\n";
    std::cout << "  B:      " << joypad.isButtonPressed(JoypadButton::B) << "\n";
    std::cout << "  Select: " << joypad.isButtonPressed(JoypadButton::Select) << "\n";
    std::cout << "  Start:  " << joypad.isButtonPressed(JoypadButton::Start) << "\n";
    std::cout << "  P1: 0x" << std::hex << (int)joypad.readP1() << "\n";
    std::cout << "  Interrupt: " << joypad.isInterruptPending() << "\n";
}
```

### Monitor P1 Writes
```cpp
memory.registerIOWriteCallback(0xFF00, [&](uint16_t, uint8_t val) {
    std::cout << "P1 write: 0x" << std::hex << (int)val;
    std::cout << " [" << ((val & 0x20) ? "Actions" : "") 
              << " " << ((val & 0x10) ? "Directions" : "") << "]\n";
    joypad.writeP1(val);
});
```

## References
- [Pan Docs - Joypad Input](https://gbdev.io/pandocs/Joypad_Input.html)
- [Game Boy Programming Manual - Input](http://www.codeslinger.co.uk/pages/projects/gameboy/beginning.html)
