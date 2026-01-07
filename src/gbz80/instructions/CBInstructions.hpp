#pragma once

#include "../Instruction.hpp"
#include "../Machine.hpp"
#include "../Memory.hpp"

/// ===== ROTATE INSTRUCTIONS (CB 0x00-0x1F) =====

/// @brief RLC r - Rotate Left Circular (1 byte, 8 cycles for register, 16 for memory)
class RLC_R : public GBInstruction
{
private:
    GBRegister reg;

public:
    RLC_R(GBRegister reg) : reg(reg) {}
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief RRC r - Rotate Right Circular (1 byte, 8 cycles)
class RRC_R : public GBInstruction
{
private:
    GBRegister reg;

public:
    RRC_R(GBRegister reg) : reg(reg) {}
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief RL r - Rotate Left through Carry (1 byte, 8 cycles)
class RL_R : public GBInstruction
{
private:
    GBRegister reg;

public:
    RL_R(GBRegister reg) : reg(reg) {}
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief RR r - Rotate Right through Carry (1 byte, 8 cycles)
class RR_R : public GBInstruction
{
private:
    GBRegister reg;

public:
    RR_R(GBRegister reg) : reg(reg) {}
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// ===== SHIFT INSTRUCTIONS (CB 0x20-0x3F) =====

/// @brief SLA r - Shift Left Arithmetic (1 byte, 8 cycles)
class SLA_R : public GBInstruction
{
private:
    GBRegister reg;

public:
    SLA_R(GBRegister reg) : reg(reg) {}
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief SRA r - Shift Right Arithmetic (1 byte, 8 cycles)
class SRA_R : public GBInstruction
{
private:
    GBRegister reg;

public:
    SRA_R(GBRegister reg) : reg(reg) {}
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief SRL r - Shift Right Logical (1 byte, 8 cycles)
class SRL_R : public GBInstruction
{
private:
    GBRegister reg;

public:
    SRL_R(GBRegister reg) : reg(reg) {}
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief SWAP r - Swap Nibbles (1 byte, 8 cycles)
class SWAP_R : public GBInstruction
{
private:
    GBRegister reg;

public:
    SWAP_R(GBRegister reg) : reg(reg) {}
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// ===== BIT TEST INSTRUCTIONS (CB 0x40-0x7F) =====

/// @brief BIT n,r - Test Bit (1 byte, 8 cycles)
class BIT_R : public GBInstruction
{
private:
    uint8_t bit; // 0-7
    GBRegister reg;

public:
    BIT_R(uint8_t bit, GBRegister reg) : bit(bit), reg(reg) {}
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// ===== BIT SET INSTRUCTIONS (CB 0x80-0xBF) =====

/// @brief SET n,r - Set Bit (1 byte, 8 cycles)
class SET_R : public GBInstruction
{
private:
    uint8_t bit; // 0-7
    GBRegister reg;

public:
    SET_R(uint8_t bit, GBRegister reg) : bit(bit), reg(reg) {}
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// ===== BIT RESET INSTRUCTIONS (CB 0xC0-0xFF) =====

/// @brief RES n,r - Reset Bit (1 byte, 8 cycles)
class RES_R : public GBInstruction
{
private:
    uint8_t bit; // 0-7
    GBRegister reg;

public:
    RES_R(uint8_t bit, GBRegister reg) : bit(bit), reg(reg) {}
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// ===== MEMORY VARIANTS (HL) =====

/// @brief RLC (HL) - Rotate Left Circular at Memory (1 byte, 16 cycles)
class RLC_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "RLC (HL)"; }
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief RRC (HL) - Rotate Right Circular at Memory (1 byte, 16 cycles)
class RRC_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "RRC (HL)"; }
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief RL (HL) - Rotate Left through Carry at Memory (1 byte, 16 cycles)
class RL_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "RL (HL)"; }
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief RR (HL) - Rotate Right through Carry at Memory (1 byte, 16 cycles)
class RR_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "RR (HL)"; }
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief SLA (HL) - Shift Left Arithmetic at Memory (1 byte, 16 cycles)
class SLA_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "SLA (HL)"; }
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief SRA (HL) - Shift Right Arithmetic at Memory (1 byte, 16 cycles)
class SRA_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "SRA (HL)"; }
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief SRL (HL) - Shift Right Logical at Memory (1 byte, 16 cycles)
class SRL_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "SRL (HL)"; }
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief SWAP (HL) - Swap Nibbles at Memory (1 byte, 16 cycles)
class SWAP_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "SWAP (HL)"; }
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief BIT n,(HL) - Test Bit at Memory (1 byte, 12 cycles)
class BIT_HL : public GBInstruction
{
private:
    uint8_t bit; // 0-7

public:
    BIT_HL(uint8_t bit) : bit(bit) {}
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 12; }
};

/// @brief SET n,(HL) - Set Bit at Memory (1 byte, 16 cycles)
class SET_HL : public GBInstruction
{
private:
    uint8_t bit; // 0-7

public:
    SET_HL(uint8_t bit) : bit(bit) {}
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief RES n,(HL) - Reset Bit at Memory (1 byte, 16 cycles)
class RES_HL : public GBInstruction
{
private:
    uint8_t bit; // 0-7

public:
    RES_HL(uint8_t bit) : bit(bit) {}
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 16; }
};
