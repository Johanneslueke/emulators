#pragma once

#include "../Instruction.hpp"
#include "../Machine.hpp"
#include "../Memory.hpp"

/// @brief LD r,r' - Load register to register (1 byte, 4 cycles)
class LD_R_R : public GBInstruction
{
private:
    GBRegister dest;
    GBRegister src;

public:
    LD_R_R(GBRegister dest, GBRegister src) : dest(dest), src(src) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief LD r,n - Load immediate byte to register (2 bytes, 8 cycles)
class LD_R_N : public GBInstruction
{
private:
    GBRegister dest;
    uint8_t value;

public:
    LD_R_N(GBRegister dest, uint8_t value) : dest(dest), value(value) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief LD r,(HL) - Load from memory at HL to register (1 byte, 8 cycles)
class LD_R_HL : public GBInstruction
{
private:
    GBRegister dest;

public:
    LD_R_HL(GBRegister dest) : dest(dest) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief LD (HL),r - Load register to memory at HL (1 byte, 8 cycles)
class LD_HL_R : public GBInstruction
{
private:
    GBRegister src;

public:
    LD_HL_R(GBRegister src) : src(src) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief LD (HL),n - Load immediate byte to memory at HL (2 bytes, 12 cycles)
class LD_HL_N : public GBInstruction
{
private:
    uint8_t value;

public:
    LD_HL_N(uint8_t value) : value(value) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 12; }
};

/// @brief LD A,(BC) - Load from memory at BC to A (1 byte, 8 cycles)
class LD_A_BC : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "LD A,(BC)"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief LD A,(DE) - Load from memory at DE to A (1 byte, 8 cycles)
class LD_A_DE : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "LD A,(DE)"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief LD (BC),A - Load A to memory at BC (1 byte, 8 cycles)
class LD_BC_A : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "LD (BC),A"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief LD (DE),A - Load A to memory at DE (1 byte, 8 cycles)
class LD_DE_A : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "LD (DE),A"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief LD A,(nn) - Load from memory at immediate address to A (3 bytes, 16 cycles)
class LD_A_NN : public GBInstruction
{
private:
    uint16_t address;

public:
    LD_A_NN(uint16_t address) : address(address) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 3; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief LD (nn),A - Load A to memory at immediate address (3 bytes, 16 cycles)
class LD_NN_A : public GBInstruction
{
private:
    uint16_t address;

public:
    LD_NN_A(uint16_t address) : address(address) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 3; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief LD A,(FF00+n) - Load from high memory (0xFF00+n) to A (2 bytes, 12 cycles)
class LDH_A_N : public GBInstruction
{
private:
    uint8_t offset;

public:
    LDH_A_N(uint8_t offset) : offset(offset) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 12; }
};

/// @brief LD (FF00+n),A - Load A to high memory (0xFF00+n) (2 bytes, 12 cycles)
class LDH_N_A : public GBInstruction
{
private:
    uint8_t offset;

public:
    LDH_N_A(uint8_t offset) : offset(offset) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 12; }
};

/// @brief LD A,(FF00+C) - Load from high memory (0xFF00+C) to A (1 byte, 8 cycles)
class LDH_A_C : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "LD A,(FF00+C)"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief LD (FF00+C),A - Load A to high memory (0xFF00+C) (1 byte, 8 cycles)
class LDH_C_A : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "LD (FF00+C),A"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief LDI (HL),A - Load A to (HL) and increment HL (1 byte, 8 cycles)
class LDI_HL_A : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "LDI (HL),A"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief LDI A,(HL) - Load (HL) to A and increment HL (1 byte, 8 cycles)
class LDI_A_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "LDI A,(HL)"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief LDD (HL),A - Load A to (HL) and decrement HL (1 byte, 8 cycles)
class LDD_HL_A : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "LDD (HL),A"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief LDD A,(HL) - Load (HL) to A and decrement HL (1 byte, 8 cycles)
class LDD_A_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "LDD A,(HL)"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief LD rr,nn - Load 16-bit immediate to register pair (3 bytes, 12 cycles)
class LD_RR_NN : public GBInstruction
{
public:
    enum class RegisterPair
    {
        BC,
        DE,
        HL,
        SP
    };

private:
    RegisterPair dest;
    uint16_t value;

public:
    LD_RR_NN(RegisterPair dest, uint16_t value) : dest(dest), value(value) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 3; }
    uint8_t getDefaultCycles() const override { return 12; }
};

/// @brief LD (nn),SP - Load SP to memory at immediate address (3 bytes, 20 cycles)
class LD_NN_SP : public GBInstruction
{
private:
    uint16_t address;

public:
    LD_NN_SP(uint16_t address) : address(address) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 3; }
    uint8_t getDefaultCycles() const override { return 20; }
};

/// @brief LD SP,HL - Load HL to SP (1 byte, 8 cycles)
class LD_SP_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "LD SP,HL"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief PUSH rr - Push register pair onto stack (1 byte, 16 cycles)
class PUSH_RR : public GBInstruction
{
public:
    enum class RegisterPair
    {
        BC,
        DE,
        HL,
        AF
    };

private:
    RegisterPair src;

public:
    PUSH_RR(RegisterPair src) : src(src) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief POP rr - Pop from stack to register pair (1 byte, 12 cycles)
class POP_RR : public GBInstruction
{
public:
    enum class RegisterPair
    {
        BC,
        DE,
        HL,
        AF
    };

private:
    RegisterPair dest;

public:
    POP_RR(RegisterPair dest) : dest(dest) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 12; }
};
