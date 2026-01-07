#pragma once

#include "../Instruction.hpp"
#include "../Machine.hpp"
#include "../Memory.hpp"

/// @brief ADD A,r - Add register to A (1 byte, 4 cycles)
class ADD_A_R : public GBInstruction
{
private:
    GBRegister src;

public:
    ADD_A_R(GBRegister src) : src(src) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief ADD A,n - Add immediate to A (2 bytes, 8 cycles)
class ADD_A_N : public GBInstruction
{
private:
    uint8_t value;

public:
    ADD_A_N(uint8_t value) : value(value) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief ADD A,(HL) - Add memory at HL to A (1 byte, 8 cycles)
class ADD_A_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "ADD A,(HL)"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief ADC A,r - Add register + carry to A (1 byte, 4 cycles)
class ADC_A_R : public GBInstruction
{
private:
    GBRegister src;

public:
    ADC_A_R(GBRegister src) : src(src) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief ADC A,n - Add immediate + carry to A (2 bytes, 8 cycles)
class ADC_A_N : public GBInstruction
{
private:
    uint8_t value;

public:
    ADC_A_N(uint8_t value) : value(value) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief ADC A,(HL) - Add memory at HL + carry to A (1 byte, 8 cycles)
class ADC_A_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "ADC A,(HL)"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief SUB A,r - Subtract register from A (1 byte, 4 cycles)
class SUB_A_R : public GBInstruction
{
private:
    GBRegister src;

public:
    SUB_A_R(GBRegister src) : src(src) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief SUB A,n - Subtract immediate from A (2 bytes, 8 cycles)
class SUB_A_N : public GBInstruction
{
private:
    uint8_t value;

public:
    SUB_A_N(uint8_t value) : value(value) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief SUB A,(HL) - Subtract memory at HL from A (1 byte, 8 cycles)
class SUB_A_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "SUB A,(HL)"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief SBC A,r - Subtract register + carry from A (1 byte, 4 cycles)
class SBC_A_R : public GBInstruction
{
private:
    GBRegister src;

public:
    SBC_A_R(GBRegister src) : src(src) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief SBC A,n - Subtract immediate + carry from A (2 bytes, 8 cycles)
class SBC_A_N : public GBInstruction
{
private:
    uint8_t value;

public:
    SBC_A_N(uint8_t value) : value(value) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief SBC A,(HL) - Subtract memory at HL + carry from A (1 byte, 8 cycles)
class SBC_A_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "SBC A,(HL)"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief AND A,r - Logical AND register with A (1 byte, 4 cycles)
class AND_A_R : public GBInstruction
{
private:
    GBRegister src;

public:
    AND_A_R(GBRegister src) : src(src) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief AND A,n - Logical AND immediate with A (2 bytes, 8 cycles)
class AND_A_N : public GBInstruction
{
private:
    uint8_t value;

public:
    AND_A_N(uint8_t value) : value(value) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief AND A,(HL) - Logical AND memory at HL with A (1 byte, 8 cycles)
class AND_A_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "AND A,(HL)"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief OR A,r - Logical OR register with A (1 byte, 4 cycles)
class OR_A_R : public GBInstruction
{
private:
    GBRegister src;

public:
    OR_A_R(GBRegister src) : src(src) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief OR A,n - Logical OR immediate with A (2 bytes, 8 cycles)
class OR_A_N : public GBInstruction
{
private:
    uint8_t value;

public:
    OR_A_N(uint8_t value) : value(value) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief OR A,(HL) - Logical OR memory at HL with A (1 byte, 8 cycles)
class OR_A_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "OR A,(HL)"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief XOR A,r - Logical XOR register with A (1 byte, 4 cycles)
class XOR_A_R : public GBInstruction
{
private:
    GBRegister src;

public:
    XOR_A_R(GBRegister src) : src(src) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief XOR A,n - Logical XOR immediate with A (2 bytes, 8 cycles)
class XOR_A_N : public GBInstruction
{
private:
    uint8_t value;

public:
    XOR_A_N(uint8_t value) : value(value) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief XOR A,(HL) - Logical XOR memory at HL with A (1 byte, 8 cycles)
class XOR_A_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "XOR A,(HL)"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief CP A,r - Compare register with A (1 byte, 4 cycles)
class CP_A_R : public GBInstruction
{
private:
    GBRegister src;

public:
    CP_A_R(GBRegister src) : src(src) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief CP A,n - Compare immediate with A (2 bytes, 8 cycles)
class CP_A_N : public GBInstruction
{
private:
    uint8_t value;

public:
    CP_A_N(uint8_t value) : value(value) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief CP A,(HL) - Compare memory at HL with A (1 byte, 8 cycles)
class CP_A_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "CP A,(HL)"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief INC r - Increment register (1 byte, 4 cycles)
class INC_R : public GBInstruction
{
private:
    GBRegister reg;

public:
    INC_R(GBRegister reg) : reg(reg) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief INC (HL) - Increment memory at HL (1 byte, 12 cycles)
class INC_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "INC (HL)"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 12; }
};

/// @brief DEC r - Decrement register (1 byte, 4 cycles)
class DEC_R : public GBInstruction
{
private:
    GBRegister reg;

public:
    DEC_R(GBRegister reg) : reg(reg) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief DEC (HL) - Decrement memory at HL (1 byte, 12 cycles)
class DEC_HL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "DEC (HL)"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 12; }
};

/// @brief ADD HL,rr - Add register pair to HL (1 byte, 8 cycles)
class ADD_HL_RR : public GBInstruction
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
    RegisterPair src;

public:
    ADD_HL_RR(RegisterPair src) : src(src) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief INC rr - Increment register pair (1 byte, 8 cycles)
class INC_RR : public GBInstruction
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
    RegisterPair reg;

public:
    INC_RR(RegisterPair reg) : reg(reg) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief DEC rr - Decrement register pair (1 byte, 8 cycles)
class DEC_RR : public GBInstruction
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
    RegisterPair reg;

public:
    DEC_RR(RegisterPair reg) : reg(reg) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 8; }
};

/// @brief ADD SP,e - Add signed immediate to SP (2 bytes, 16 cycles)
class ADD_SP_E : public GBInstruction
{
private:
    int8_t offset;

public:
    ADD_SP_E(int8_t offset) : offset(offset) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 16; }
};

/// @brief LD HL,SP+e - Load SP + signed immediate to HL (2 bytes, 12 cycles)
class LD_HL_SP_E : public GBInstruction
{
private:
    int8_t offset;

public:
    LD_HL_SP_E(int8_t offset) : offset(offset) {}

    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override;
    uint8_t size() const override { return 2; }
    uint8_t getDefaultCycles() const override { return 12; }
};

/// @brief DAA - Decimal Adjust Accumulator (1 byte, 4 cycles)
class DAA : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "DAA"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief CPL - Complement A (1 byte, 4 cycles)
class CPL : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "CPL"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief CCF - Complement Carry Flag (1 byte, 4 cycles)
class CCF : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "CCF"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief SCF - Set Carry Flag (1 byte, 4 cycles)
class SCF : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "SCF"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};
/// @brief RLCA - Rotate Left Circular A (1 byte, 4 cycles)
class RLCA : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "RLCA"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief RRCA - Rotate Right Circular A (1 byte, 4 cycles)
class RRCA : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "RRCA"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief RLA - Rotate Left through Carry A (1 byte, 4 cycles)
class RLA : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "RLA"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};

/// @brief RRA - Rotate Right through Carry A (1 byte, 4 cycles)
class RRA : public GBInstruction
{
public:
    uint8_t execute(GBMachine &machine, GBMemory &memory) override;
    std::string mnemonic() const override { return "RRA"; }
    uint8_t size() const override { return 1; }
    uint8_t getDefaultCycles() const override { return 4; }
};