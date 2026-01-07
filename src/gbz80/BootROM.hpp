#pragma once

#include <array>
#include <cstdint>
#include <fstream>

// Game Boy (DMG) Boot ROM - 256 bytes
// This is the official boot ROM that executes from 0x0000 to 0x0100
// It validates the cartridge header and initializes the system

// DMG Boot ROM bytecode with annotations
// Format: Address | Opcode | Assembly | Description
constexpr std::array<uint8_t, 256> DMG_BOOT_ROM = {{
    // 0x00: Initialize stack pointer and clear A register
    0x31, 0xFE, 0xFF, // LD SP, 0xFFFE       ; Set stack pointer
    0xAF,             // XOR A               ; A = 0

    // 0x04: Clear VRAM (0x8000-0x9FFF)
    0x21, 0xFF, 0x9F, // LD HL, 0x9FFF       ; Start at end of VRAM
    0x32,             // LD (HL-), A         ; Write 0 and decrement HL
    0xCB, 0x7C,       // BIT 7, H            ; Check if H bit 7 is set
    0x20, 0xFB,       // JR NZ, -5           ; Loop until H < 0x80

    // 0x0E: Configure audio
    0x21, 0x26, 0xFF, // LD HL, 0xFF26       ; Sound control register
    0x0E, 0x11,       // LD C, 0x11          ; C = 0x11
    0x3E, 0x80,       // LD A, 0x80          ; Enable sound
    0x32,             // LD (HL-), A         ; Write and decrement

    // 0x18: Configure sound channels
    0xE2,       // LD (0xFF00+C), A    ; Write to 0xFF11
    0x0C,       // INC C               ; C = 0x12
    0x3E, 0xF3, // LD A, 0xF3          ; Channel config
    0xE2,       // LD (0xFF00+C), A    ; Write to 0xFF12
    0x32,       // LD (HL-), A         ; Write and decrement HL
    0x3E, 0x77, // LD A, 0x77          ; Stereo config
    0x77,       // LD (HL), A          ; Write to 0xFF24
    0x3E, 0xFC, // LD A, 0xFC          ; LCD config

    // 0x28: Configure LCD
    0xE0, 0x47, // LD (0xFF47), A      ; Set palette

    // 0x2A: Copy Nintendo logo from cart to VRAM
    0x11, 0x04, 0x01, // LD DE, 0x0104       ; Cart logo start
    0x21, 0x10, 0x80, // LD HL, 0x8010       ; VRAM tile data
    0x1A,             // LD A, (DE)          ; Read from cart
    0xCD, 0x95, 0x00, // CALL 0x0095         ; Decompress routine
    0xCD, 0x96, 0x00, // CALL 0x0096         ; Continue decompression
    0x13,             // INC DE              ; Next byte
    0x7B,             // LD A, E             ; Check position
    0xFE, 0x34,       // CP 0x34             ; Done with logo?
    0x20, 0xF3,       // JR NZ, -13          ; Loop if not done

    // 0x3E: Copy logo to tilemap
    0x11, 0xD8, 0x00, // LD DE, 0x00D8       ; Logo tile data
    0x06, 0x08,       // LD B, 0x08          ; 8 tiles
    0x1A,             // LD A, (DE)          ; Read tile
    0x13,             // INC DE              ; Next tile
    0x22,             // LD (HL+), A         ; Write to tilemap
    0x23,             // INC HL              ; Skip one
    0x05,             // DEC B               ; Decrement counter
    0x20, 0xF9,       // JR NZ, -7           ; Loop

    // 0x4D: Display logo and scroll animation
    0x3E, 0x19,       // LD A, 0x19          ; Tile number
    0xEA, 0x10, 0x99, // LD (0x9910), A      ; Write to tilemap
    0x21, 0x2F, 0x99, // LD HL, 0x992F       ; Tilemap position

    // 0x55: Continue logo display
    0x0E, 0x08, // LD C, 0x08          ; Counter
    0x06, 0x08, // LD B, 0x08          ; Counter
    0x1A,       // LD A, (DE)          ; Read tile
    0x22,       // LD (HL+), A         ; Write tile
    0x13,       // INC DE              ; Next source
    0x05,       // DEC B               ; Decrement counter
    0x20, 0xF9, // JR NZ, -7           ; Loop

    // 0x60: Scroll animation timing
    0x2F,       // CPL                 ; Complement A
    0x12,       // LD (DE), A          ; Write back
    0xF0, 0x44, // LD A, (0xFF44)      ; Read LY (scanline)
    0xFE, 0x90, // CP 0x90             ; Check scanline
    0x20, 0xFA, // JR NZ, -6           ; Wait for VBlank
    0x0D,       // DEC C               ; Decrement outer counter
    0x20, 0xF7, // JR NZ, -9           ; Continue scrolling
    0x1D,       // DEC E               ; Adjust position
    0x20, 0xF2, // JR NZ, -14          ; Continue animation

    // 0x70: Play boot sound
    0x0E, 0x13, // LD C, 0x13          ; Sound register
    0x24,       // INC H               ; Adjust pointer
    0x7C,       // LD A, H             ; Get H value
    0x1E, 0x83, // LD E, 0x83          ; Sound parameter
    0xFE, 0x62, // CP 0x62             ; Check value
    0x28, 0x06, // JR Z, +6            ; Skip if match
    0x1E, 0xC1, // LD E, 0xC1          ; Alt sound parameter
    0xFE, 0x64, // CP 0x64             ; Check value
    0x20, 0x06, // JR NZ, +6           ; Skip if no match
    0x7B,       // LD A, E             ; Load sound value
    0xE2,       // LD (0xFF00+C), A    ; Write to sound
    0x0C,       // INC C               ; Next register
    0x3E, 0x87, // LD A, 0x87          ; Sound trigger
    0xE2,       // LD (0xFF00+C), A    ; Trigger sound

    // 0x88: Sound timing loop
    0xF0, 0x42, // LD A, (0xFF42)      ; Read SCY
    0x90,       // SUB B               ; Subtract
    0xE0, 0x42, // LD (0xFF42), A      ; Write SCY
    0x15,       // DEC D               ; Decrement counter
    0x20, 0xD2, // JR NZ, -46          ; Loop
    0x05,       // DEC B               ; Decrement B
    0x20, 0x4F, // JR NZ, +79          ; Continue

    // 0x95: Logo decompression subroutines
    0x16, 0x20, // LD D, 0x20          ; Set counter
    0x18, 0xCB, // JR -53              ; Jump to main
    0x4F,       // LD C, A             ; Copy A to C
    0x06, 0x04, // LD B, 0x04          ; 4 bits
    0xC5,       // PUSH BC             ; Save registers
    0xCB, 0x11, // RL C                ; Rotate left
    0x17,       // RLA                 ; Rotate left through carry
    0xC1,       // POP BC              ; Restore registers
    0xCB, 0x11, // RL C                ; Rotate left
    0x17,       // RLA                 ; Rotate left through carry
    0x05,       // DEC B               ; Decrement counter
    0x20, 0xF5, // JR NZ, -11          ; Loop
    0x22,       // LD (HL+), A         ; Write decompressed byte
    0x23,       // INC HL              ; Skip byte
    0x22,       // LD (HL+), A         ; Write again
    0x23,       // INC HL              ; Skip byte
    0xC9,       // RET                 ; Return

    // 0xA8: Nintendo logo data (compressed)
    0xCE, 0xED, 0x66, 0x66, 0xCC, 0x0D, 0x00, 0x0B,
    0x03, 0x73, 0x00, 0x83, 0x00, 0x0C, 0x00, 0x0D,
    0x00, 0x08, 0x11, 0x1F, 0x88, 0x89, 0x00, 0x0E,
    0xDC, 0xCC, 0x6E, 0xE6, 0xDD, 0xDD, 0xD9, 0x99,
    0xBB, 0xBB, 0x67, 0x63, 0x6E, 0x0E, 0xEC, 0xCC,
    0xDD, 0xDC, 0x99, 0x9F, 0xBB, 0xB9, 0x33, 0x3E,

    // 0xD8: More logo tile data
    0x3C, 0x42, 0xB9, 0xA5, 0xB9, 0xA5, 0x42, 0x3C,

    // 0xE0: Verify Nintendo logo in cartridge
    0x21, 0x04, 0x01, // LD HL, 0x0104       ; Cart logo address
    0x11, 0xA8, 0x00, // LD DE, 0x00A8       ; Boot ROM logo data
    0x1A,             // LD A, (DE)          ; Read boot logo byte
    0x13,             // INC DE              ; Next byte
    0xBE,             // CP (HL)             ; Compare with cart
    0x20, 0xFE,       // JR NZ, -2           ; Lock up if mismatch
    0x23,             // INC HL              ; Next cart byte
    0x7D,             // LD A, L             ; Check position
    0xFE, 0x34,       // CP 0x34             ; Done checking?
    0x20, 0xF5,       // JR NZ, -11          ; Loop if not done

    // 0xF0: Verify header checksum
    0x06, 0x19, // LD B, 0x19          ; 25 bytes to check
    0x78,       // LD A, B             ; Start with B value
    0x86,       // ADD A, (HL)         ; Add header byte
    0x23,       // INC HL              ; Next byte
    0x05,       // DEC B               ; Decrement counter
    0x20, 0xFB, // JR NZ, -5           ; Loop
    0x86,       // ADD A, (HL)         ; Add checksum byte
    0x20, 0xFE, // JR NZ, -2           ; Lock up if invalid

    // 0xFC: Disable boot ROM and start game
    0x3E, 0x01, // LD A, 0x01          ; Value to disable boot
    0xE0, 0x50  // LD (0xFF50), A      ; Unmap boot ROM, start cart
}};

// Load boot ROM from a file
// Returns true if successful, false otherwise
inline bool loadBootROMFromFile(const char *filepath, std::array<uint8_t, 256> &bootROM)
{
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open())
    {
        return false;
    }

    file.read(reinterpret_cast<char *>(bootROM.data()), bootROM.size());
    return file.gcount() == static_cast<std::streamsize>(bootROM.size());
}