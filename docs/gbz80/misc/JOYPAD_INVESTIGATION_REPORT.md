# Pokemon Red Debugging Investigation Report

## Joypad Input System Analysis

### Executive Summary

Pokemon Red successfully initializes but gets stuck in an infinite loop at PC 0x20B4. The game **does read the joypad register during initialization** but then **never reads it again** in the main loop, despite being in what appears to be an input-waiting state.

### Key Findings

#### 1. **Joypad Register Reads - Initialization Phase**

```
[JOYPAD READ #1] P1=0xff | Sel: ---/--- | State: 0xff | Pressed: (none)
[JOYPAD READ #2] P1=0xef | Sel: ---/DIR | State: 0xff | Pressed: (none)
[JOYPAD READ #3] P1=0xef | Sel: ---/DIR | State: 0xff | Pressed: (none)
[JOYPAD READ #4] P1=0xdf | Sel: BTN/--- | State: 0xff | Pressed: (none)
[JOYPAD READ #5] P1=0xdf | Sel: BTN/--- | State: 0xff | Pressed: (none)
[JOYPAD READ #6] P1=0xdf | Sel: BTN/--- | State: 0xff | Pressed: (none)
[JOYPAD READ #7] P1=0xdf | Sel: BTN/--- | State: 0xff | Pressed: (none)
[JOYPAD READ #8] P1=0xdf | Sel: BTN/--- | State: 0xff | Pressed: (none)
[JOYPAD READ #9] P1=0xdf | Sel: BTN/--- | State: 0xff | Pressed: (none)
[JOYPAD READ #10] P1=0xff | Sel: ---/--- | State: 0xff | Pressed: (none)
[JOYPAD READ #11] P1=0xff | Sel: ---/--- | State: 0xff | Pressed: (none)
[JOYPAD READ #12] P1=0xff | Sel: ---/--- | State: 0xff | Pressed: (none)
[JOYPAD READ #13] P1=0xff | Sel: ---/--- | State: 0xff | Pressed: (none)
```

**Observation**: Reads #1-9 test button register (Sel: BTN), reads #10-13 show normal operation. **No more reads after initialization!**

#### 2. **Button Press During Infinite Loop**

When START button is pressed via debugger while game is at 0x20B4:

```
[JOYPAD] Button pressed: START | State: 0x7f
[JOYPAD] Interrupt requested
```

**But**: No new JOYPAD READ entries appear after this. The game's PC remains at 0x20B4 - **the infinite loop is not reading the joypad register**.

#### 3. **PC Behavior**

- Game initializes and reaches PC 0x20B4
- PC does NOT change even after button presses
- PC cycles: `191000000, 192000000, 193000000...` (incrementing cycle count, not PC)
- **This suggests the loop is not progressing forward - possibly stuck in a single instruction loop or waiting on an interrupt**

#### 4. **System State Verification**

- Boot ROM: Properly disabled (0xFF50 = 0x01)
- VRAM: Initialized (10,200 bytes written, cleared then filled)
- Palette: Set to 0x00 (all colors→shade 0)
- LCD: Working (LY incrementing, modes cycling)
- CPU: Executing instructions (PC changes during initialization, cycles tracking)

### Diagnosis

**The Problem**: Pokemon Red is stuck in an infinite loop that is **NOT waiting for joypad input**. The game checks the joypad during initialization but then enters a different kind of wait state at 0x20B4.

**Possible Causes**:

1. **Interrupt Handler**: Game may be waiting for an interrupt (joypad interrupt, timer interrupt, LCD interrupt) that's not being delivered
2. **Halt Instruction**: Game may be in HALT state waiting for an interrupt (`HALT` opcode 0x76)
3. **Different Loop**: PC 0x20B4 might be running a tight loop that doesn't involve joypad - possibly waiting for LCD vsync or timer
4. **Program Flow**: The game might require additional initialization steps that trigger if joypad input is detected during init

### Next Steps for Investigation

#### 1. **Disassemble Code at 0x20B4**

- Determine what instruction sequence is at this address
- Check if it's a HALT instruction, infinite jump, or other pattern
- Correlate with Pokemon Red game ROM documentation if available

#### 2. **Enable CPU Instruction Logging**

- Log every CPU instruction executed to identify the exact loop
- Show instruction at PC, operands, and affected registers
- Match against Pokemon Red memory map/disassembly

#### 3. **Interrupt System Investigation**

- Verify interrupt enable register (IE at 0xFFFF) contains enabled interrupt types
- Monitor interrupt flag register (IF at 0xFF0F) for pending interrupts
- Trace interrupt handler dispatch mechanism
- Confirm joypad interrupt (bit 4) is properly wired

#### 4. **Compare with Tetris**

- Test Tetris with same button input simulation
- Check if Tetris reads joypad during main loop
- Compare interrupt and halt behavior between games
- Verify joypad system works correctly for known-good game

#### 5. **Hardware Cycle Analysis**

- Confirm cycle counter is incrementing correctly
- Check if game is truly executing or just spinning in a halt
- Verify timing of LCD mode 3 (pixel transfer) affects gameplay

### Conclusion

The joypad input simulation **works correctly** - buttons are pressed, states updated, and interrupts requested. However, Pokemon Red **doesn't use the joypad register in its main loop**. The game must be waiting for a different event - most likely an interrupt condition.

**The investigation needs to shift from input simulation to interrupt/halt system investigation.**
