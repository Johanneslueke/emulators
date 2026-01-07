#ifndef GBMACHINE_HPP
#define GBMACHINE_HPP

#include <cstdint>
#include <memory>

// Game Boy CPU (Sharp LR35902) Machine State
// This is similar to Z80 but with some differences:
// - No shadow registers
// - No IX/IY registers
// - Different instruction set

// Register indices for array access
enum class GBRegister : uint8_t
{
    B = 0,
    C = 1,
    D = 2,
    E = 3,
    H = 4,
    L = 5,
    F = 6, // Flags
    A = 7  // Accumulator
};

// Interrupt types for Game Boy
enum class GBInterrupt : uint8_t
{
    VBLANK = 0x01,   // Bit 0 - VBlank
    LCD_STAT = 0x02, // Bit 1 - LCD STAT
    TIMER = 0x04,    // Bit 2 - Timer overflow
    SERIAL = 0x08,   // Bit 3 - Serial transfer complete
    JOYPAD = 0x10    // Bit 4 - Joypad press
};

// Flag register bit positions (in F register)
namespace GBFlags
{
    constexpr uint8_t ZERO = 0x80;       // Bit 7 - Zero flag
    constexpr uint8_t SUBTRACT = 0x40;   // Bit 6 - Subtract flag (BCD)
    constexpr uint8_t HALF_CARRY = 0x20; // Bit 5 - Half Carry flag (BCD)
    constexpr uint8_t CARRY = 0x10;      // Bit 4 - Carry flag
    // Bits 0-3 are always 0
}

// Game Boy Machine class using PIMPL pattern
class GBMachine
{
private:
    // Forward declaration of implementation class
    class Impl;
    std::unique_ptr<Impl> pImpl;

public:
    // Constructor and destructor
    GBMachine();
    ~GBMachine();

    // Copy constructor and assignment
    GBMachine(const GBMachine &other);
    GBMachine &operator=(const GBMachine &other);

    // Move constructor and assignment
    GBMachine(GBMachine &&other) noexcept;
    GBMachine &operator=(GBMachine &&other) noexcept;

    // === 8-bit Register Access ===
    // Generic register access by enum
    uint8_t getRegister(GBRegister reg) const;
    void setRegister(GBRegister reg, uint8_t value);

    // Named accessors for convenience
    uint8_t getA() const;
    void setA(uint8_t value);

    uint8_t getF() const;
    void setF(uint8_t value);

    uint8_t getB() const;
    void setB(uint8_t value);

    uint8_t getC() const;
    void setC(uint8_t value);

    uint8_t getD() const;
    void setD(uint8_t value);

    uint8_t getE() const;
    void setE(uint8_t value);

    uint8_t getH() const;
    void setH(uint8_t value);

    uint8_t getL() const;
    void setL(uint8_t value);

    // === 16-bit Register Pair Access ===
    uint16_t getAF() const;
    void setAF(uint16_t value);

    uint16_t getBC() const;
    void setBC(uint16_t value);

    uint16_t getDE() const;
    void setDE(uint16_t value);

    uint16_t getHL() const;
    void setHL(uint16_t value);

    // === Special Registers ===
    uint16_t getPC() const;
    void setPC(uint16_t value);

    uint16_t getSP() const;
    void setSP(uint16_t value);

    // === Flag Operations ===
    bool getZeroFlag() const;
    void setZeroFlag(bool value);

    bool getSubtractFlag() const;
    void setSubtractFlag(bool value);

    bool getHalfCarryFlag() const;
    void setHalfCarryFlag(bool value);

    bool getCarryFlag() const;
    void setCarryFlag(bool value);

    // === Interrupt Management ===
    bool getIME() const; // Interrupt Master Enable
    void setIME(bool value);

    uint8_t getIE() const; // Interrupt Enable register (0xFFFF)
    void setIE(uint8_t value);

    uint8_t getIF() const; // Interrupt Flag register (0xFF0F)
    void setIF(uint8_t value);

    void requestInterrupt(GBInterrupt interrupt);
    bool hasInterruptPending() const;
    GBInterrupt getHighestPriorityInterrupt() const;

    // === CPU State ===
    bool isHalted() const;
    void setHalted(bool value);

    bool isStopped() const;
    void setStopped(bool value);

    // === Cycle Management ===
    uint64_t getCycles() const;
    void advanceCycles(uint8_t cycles);
    void resetCycles();

    // === GBC Specific ===
    bool isDoubleSpeed() const;
    void setDoubleSpeed(bool value);
    uint8_t getSpeedSwitch() const; // KEY1 register (0xFF4D)
    void setSpeedSwitch(uint8_t value);

    // === Debugging ===
    void printState() const;
};

#endif // GBMACHINE_HPP
