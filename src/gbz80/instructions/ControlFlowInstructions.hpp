#pragma once

#include "../Instruction.hpp"
#include "../Machine.hpp"
#include "../Memory.hpp"

/// @brief Condition codes for conditional jumps/calls/returns
enum class GBCondition
{
    NONE, // Unconditional
    NZ,   // Not Zero
    Z,    // Zero
    NC,   // Not Carry
    C     // Carry
};

/// @brief JP nn - Jump to address (3 bytes, 16 cycles)
class JP_NN : public GBInstruction
{
private:
    uint16_t address;

public:
    JP_NN(uint16_t address) : address(address) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 3; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief JP cc,nn - Conditional jump (3 bytes, 16/12 cycles)
class JP_CC_NN : public GBInstruction
{
private:
    GBCondition condition;
    uint16_t address;

public:
    JP_CC_NN(GBCondition condition, uint16_t address) : condition(condition), address(address) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 3; }
    uint8_t getDefaultCycles() const override { return 16; } // 12 if not taken
};

/// @brief JP HL - Jump to address in HL (1 byte, 4 cycles)
class JP_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "JP HL"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief JR e - Relative jump (2 bytes, 12 cycles)
class JR_E : public GBInstruction
{
private:
    int8_t offset;

public:
    JR_E(int8_t offset) : offset(offset) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 12; }
};

/// @brief JR cc,e - Conditional relative jump (2 bytes, 12/8 cycles)
class JR_CC_E : public GBInstruction
{
private:
    GBCondition condition;
    int8_t offset;

public:
    JR_CC_E(GBCondition condition, int8_t offset) : condition(condition), offset(offset) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 12; } // 8 if not taken
};

/// @brief CALL nn - Call subroutine (3 bytes, 24 cycles)
class CALL_NN : public GBInstruction
{
private:
    uint16_t address;

public:
    CALL_NN(uint16_t address) : address(address) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 3; }
    uint8_t getDefaultCycles() const override { return 24; }
};

/// @brief CALL cc,nn - Conditional call (3 bytes, 24/12 cycles)
class CALL_CC_NN : public GBInstruction
{
private:
    GBCondition condition;
    uint16_t address;

public:
    CALL_CC_NN(GBCondition condition, uint16_t address) : condition(condition), address(address) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 3; }
    uint8_t getDefaultCycles() const override { return 24; } // 12 if not taken
};

/// @brief RET - Return from subroutine (1 byte, 16 cycles)
class RET : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "RET"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief RET cc - Conditional return (1 byte, 20/8 cycles)
class RET_CC : public GBInstruction
{
private:
    GBCondition condition;

public:
    RET_CC(GBCondition condition) : condition(condition) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 20; } // 8 if not taken
};

/// @brief RETI - Return from interrupt (1 byte, 16 cycles)
class RETI : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "RETI"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief RST n - Restart (call to fixed address) (1 byte, 16 cycles)
class RST : public GBInstruction
{
private:
    uint8_t vector; // 0x00, 0x08, 0x10, 0x18, 0x20, 0x28, 0x30, 0x38

public:
    RST(uint8_t vector) : vector(vector) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief NOP - No operation (1 byte, 4 cycles)
class NOP : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "NOP"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief HALT - Halt CPU until interrupt (1 byte, 4 cycles)
class HALT : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "HALT"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief STOP - Stop CPU and LCD (2 bytes, 4 cycles)
class STOP : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "STOP"; }
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief DI - Disable interrupts (1 byte, 4 cycles)
class DI : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "DI"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief EI - Enable interrupts (1 byte, 4 cycles)
class EI : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "EI"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};
