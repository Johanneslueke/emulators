# Serial Module

**File**: [src/gbz80/GBSerial.hpp](../../src/gbz80/GBSerial.hpp)

## Overview
The Serial class (GBSerial) implements the Game Boy's serial communication port (link cable). It handles data transmission between two Game Boys or with external devices, supporting both internal and external clock modes. The serial port can transfer 8 bits of data over two wires (data and clock).

## Serial Registers

### SB (0xFF01) - Serial Transfer Data
- **Read**: Returns current data byte
- **Write**: Sets data to transmit
- **Transfer**: During transfer, bits shift out MSB-first while incoming bits shift in LSB-first

### SC (0xFF02) - Serial Transfer Control
```
Bit 7: Transfer Start Flag
  0 = No transfer
  1 = Start transfer (auto-cleared when complete)
Bit 1: Clock Speed (CGB only)
  0 = Normal (8192 Hz, 1024 cycles/bit)
  1 = Fast (262144 Hz, 32 cycles/bit) - CGB only
Bit 0: Shift Clock
  0 = External clock (slave)
  1 = Internal clock (master)
Bits 2-6: Unused
```

## Transfer Modes

### Internal Clock (Master)
- Game Boy generates clock signal
- Transfers at fixed rate (8192 Hz or 262144 Hz on CGB)
- SC bit 0 = 1
- Typical use: Controlling another device or initiating link

### External Clock (Slave)
- Clock provided by external device
- Transfer rate determined by external clock
- SC bit 0 = 0
- Typical use: Responding to another Game Boy's transfer

## Key Methods

### Lifecycle
```cpp
GBSerial();
void reset();
void step(uint32_t cycles);
```

### Register Access
```cpp
uint8_t readSB() const;       // Read SB (0xFF01)
void writeSB(uint8_t value);  // Write SB

uint8_t readSC() const;       // Read SC (0xFF02)
void writeSC(uint8_t value);  // Write SC, start transfer if bit 7 set
```

### Interrupt Handling
```cpp
bool isInterruptPending() const;
void clearInterruptPending();
```

## Implementation Details

### Internal State
```cpp
private:
    uint8_t sb_;                 // SB register (data)
    uint8_t sc_;                 // SC register (control)
    bool transfer_active_;       // Transfer in progress
    uint16_t transfer_counter_;  // Cycle counter for transfer
    uint8_t bits_transferred_;   // Number of bits sent (0-8)
    bool interrupt_pending_;     // Interrupt requested
    bool use_internal_clock_;    // Internal vs external clock
    SerialSpeed speed_;          // Normal vs Fast (CGB)
```

### Transfer Timing

**Normal Speed (DMG/CGB)**:
- Frequency: 8192 Hz
- Cycles per bit: 1024 (4096 T-states)
- Full byte: 8192 cycles (~2ms)

**Fast Speed (CGB only)**:
- Frequency: 262144 Hz
- Cycles per bit: 32 (128 T-states)
- Full byte: 256 cycles (~61μs)

### Transfer Process
```cpp
void writeSC(uint8_t value) {
    sc_ = value & 0x83;  // Only bits 7, 1, 0 used
    
    if (sc_ & 0x80) {  // Bit 7: Start transfer
        transfer_active_ = true;
        bits_transferred_ = 0;
        transfer_counter_ = 0;
        use_internal_clock_ = (sc_ & 0x01);
        speed_ = (sc_ & 0x02) ? SerialSpeed::Fast : SerialSpeed::Normal;
    }
}

void step(uint32_t cycles) {
    if (!transfer_active_ || !use_internal_clock_) return;
    
    transfer_counter_ += cycles;
    uint16_t threshold = getTransferThreshold();
    
    while (transfer_counter_ >= threshold) {
        transfer_counter_ -= threshold;
        bits_transferred_++;
        
        // Shift bit out/in
        sb_ = (sb_ << 1) | 0x01;  // Simplified: incoming bit always 1
        
        if (bits_transferred_ >= 8) {
            // Transfer complete
            transfer_active_ = false;
            sc_ &= ~0x80;  // Clear start flag
            interrupt_pending_ = true;
            break;
        }
    }
}
```

### Incoming Data
In this stub implementation, incoming bits are always 1 (0xFF received if nothing connected):
```cpp
sb_ = (sb_ << 1) | 0x01;
```

A full implementation would read from an external device or another emulator instance.

## Usage Examples

### Simple Transfer (Master)
```cpp
GBSerial serial;

// Send byte 0x42
serial.writeSB(0x42);
serial.writeSC(0x81);  // Start transfer, internal clock

// Wait for completion
while (serial.readSC() & 0x80) {
    serial.step(100);  // Step simulation
}

// Check received data
uint8_t received = serial.readSB();  // 0xFF if nothing connected

// Handle interrupt
if (serial.isInterruptPending()) {
    std::cout << "Transfer complete\n";
    serial.clearInterruptPending();
}
```

### Assembly Example
```asm
; Send byte via serial
ld a, $42        ; Data to send
ld [$FF01], a    ; Write to SB
ld a, $81        ; Start transfer, internal clock
ld [$FF02], a    ; Write to SC

; Wait for transfer complete
:wait
    ld a, [$FF02]
    bit 7, a
    jr nz, :wait

; Read received data
ld a, [$FF01]
```

### Link Cable Communication
```asm
; Master sends, slave responds

; Master side:
ld a, $01        ; Send ID byte
ld [$FF01], a
ld a, $81        ; Internal clock
ld [$FF02], a

; Slave side:
ld a, $02        ; Prepare response
ld [$FF01], a
; (Wait for master's clock to start transfer)
; SC bit 7 will auto-set when external clock detected
```

## Integration with VM

### Memory Callbacks
```cpp
memory.registerIOReadCallback(0xFF01, [&serial](uint16_t) {
    return serial.readSB();
});

memory.registerIOWriteCallback(0xFF01, [&serial](uint16_t, uint8_t val) {
    serial.writeSB(val);
});

memory.registerIOReadCallback(0xFF02, [&serial](uint16_t) {
    return serial.readSC();
});

memory.registerIOWriteCallback(0xFF02, [&serial](uint16_t, uint8_t val) {
    serial.writeSC(val);
});
```

### Interrupt Handling
```cpp
void GBVM::step() {
    uint8_t cycles = machine.executeInstruction(memory);
    
    serial.step(cycles);
    
    if (serial.isInterruptPending()) {
        uint8_t if_reg = memory.read(0xFF0F);
        memory.write(0xFF0F, if_reg | 0x08);  // Set serial interrupt bit
        serial.clearInterruptPending();
    }
}
```

## Common Use Cases

### 1. Two-Player Link Cable Games
- Pokémon trading/battling
- Tetris multiplayer
- Two-player racing games

### 2. Printer Communication
- Game Boy Camera → Printer
- Special protocol for image data

### 3. Mobile Adapter GB
- Internet connectivity via mobile phone
- HTTP-like protocol over serial

### 4. Debugging/Development
- Send debug data to PC
- Homebrew data logging

## External Clock Mode (Slave)

Current implementation is simplified - external clock mode doesn't simulate receiving actual clock pulses:

```cpp
void step(uint32_t cycles) {
    if (!transfer_active_ || use_internal_clock_) return;
    
    // External clock: transfer controlled by external device
    // Simplified: auto-complete after expected time
    transfer_counter_ += cycles;
    if (transfer_counter_ >= 8192) {  // Approximate completion time
        transfer_active_ = false;
        sc_ &= ~0x80;
        interrupt_pending_ = true;
    }
}
```

Full implementation would:
- Respond to external clock edges
- Synchronize with actual link cable timing
- Handle bit-by-bit data exchange

## Link Cable Protocol Example

### Simple Ping-Pong
```cpp
// Master
void masterSendReceive(uint8_t send_byte) {
    serial.writeSB(send_byte);
    serial.writeSC(0x81);  // Start as master
    
    while (serial.readSC() & 0x80) {
        serial.step(100);
    }
    
    uint8_t received = serial.readSB();
    return received;
}

// Slave
void slaveRespond(uint8_t response_byte) {
    serial.writeSB(response_byte);
    serial.writeSC(0x80);  // Ready, external clock
    
    // Wait for master to initiate
    while (!(serial.readSC() & 0x80)) {
        // Master hasn't started yet
    }
    
    // Wait for completion
    while (serial.readSC() & 0x80) {
        serial.step(100);
    }
    
    uint8_t received = serial.readSB();
    return received;
}
```

## Timing Diagrams

### Internal Clock Transfer
```
Clock:  _|-|_|-|_|-|_|-|_|-|_|-|_|-|_|-|_
Bit:     0   1   2   3   4   5   6   7
Time:    0   1   2   3   4   5   6   7   8ms
```
Each bit takes 1024 cycles (1ms at 1.048 MHz M-cycles).

### Data Shifting
```
Initial: SB = 0b10110010
Bit 0:   SB = 0b01100101 (shifted left, bit 0 = incoming)
Bit 1:   SB = 0b11001011
...
Bit 7:   SB = 0b01011111 (all bits received)
```

## Implementation Status

Current implementation is a **stub**:
- ✓ Register read/write
- ✓ Transfer timing simulation
- ✓ Interrupt generation
- ✗ Actual data exchange with external device
- ✗ Link cable emulation between two instances
- ✗ External clock mode bit-accurate simulation

Games expecting serial communication will:
- Always receive 0xFF (no device connected)
- Complete transfers successfully (no errors)
- Trigger interrupts correctly

## Future Enhancements

### Link Cable Emulation
- Socket-based communication between two emulator instances
- TCP server/client for networked play
- Shared memory for local two-player

### Device Emulation
- Game Boy Printer protocol
- Mobile Adapter GB
- Custom peripherals

### Testing
- Loopback mode (connect SB to itself)
- Traffic logging for protocol analysis
- Timing accuracy tests

## References
- [Pan Docs - Serial Data Transfer](https://gbdev.io/pandocs/Serial_Data_Transfer_(Link_Cable).html)
- [Game Boy Printer Protocol](http://furrtek.free.fr/index.php?a=gbprinter&ss=5)
- [Mobile Adapter GB](https://emulation.gametechwiki.com/index.php/Mobile_Adapter_GB)
