#include "ArithmeticInstructions.hpp"
#include <sstream>
#include <iomanip>

// Helper function to get register name string
static std::string getRegisterName(GBRegister reg)
{
    switch (reg)
    {
    case GBRegister::A:
        return "A";
    case GBRegister::F:
        return "F";
    case GBRegister::B:
        return "B";
    case GBRegister::C:
        return "C";
    case GBRegister::D:
        return "D";
    case GBRegister::E:
        return "E";
    case GBRegister::H:
        return "H";
    case GBRegister::L:
        return "L";
    default:
        return "?";
    }
}

// ===== ADD =====

uint8_t ADD_A_R::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t a = machine.getA();
    uint8_t value = machine.getRegister(src);
    uint16_t result = a + value;

    machine.setZeroFlag((result & 0xFF) == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(((a & 0x0F) + (value & 0x0F)) > 0x0F);
    machine.setCarryFlag(result > 0xFF);

    machine.setA(static_cast<uint8_t>(result));
    return cycles();
}

std::string ADD_A_R::mnemonic() const
{
    return "ADD A," + getRegisterName(src);
}

uint8_t ADD_A_N::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t a = machine.getA();
    uint16_t result = a + value;

    machine.setZeroFlag((result & 0xFF) == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(((a & 0x0F) + (value & 0x0F)) > 0x0F);
    machine.setCarryFlag(result > 0xFF);

    machine.setA(static_cast<uint8_t>(result));
    return cycles();
}

std::string ADD_A_N::mnemonic() const
{
    std::stringstream ss;
    ss << "ADD A,$" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(value);
    return ss.str();
}

uint8_t ADD_A_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t a = machine.getA();
    uint8_t value = memory.read(machine.getHL());
    uint16_t result = a + value;

    machine.setZeroFlag((result & 0xFF) == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(((a & 0x0F) + (value & 0x0F)) > 0x0F);
    machine.setCarryFlag(result > 0xFF);

    machine.setA(static_cast<uint8_t>(result));
    return cycles();
}

// ===== ADC =====

uint8_t ADC_A_R::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t a = machine.getA();
    uint8_t value = machine.getRegister(src);
    uint8_t carry = machine.getCarryFlag() ? 1 : 0;
    uint16_t result = a + value + carry;

    machine.setZeroFlag((result & 0xFF) == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(((a & 0x0F) + (value & 0x0F) + carry) > 0x0F);
    machine.setCarryFlag(result > 0xFF);

    machine.setA(static_cast<uint8_t>(result));
    return cycles();
}

std::string ADC_A_R::mnemonic() const
{
    return "ADC A," + getRegisterName(src);
}

uint8_t ADC_A_N::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t a = machine.getA();
    uint8_t carry = machine.getCarryFlag() ? 1 : 0;
    uint16_t result = a + value + carry;

    machine.setZeroFlag((result & 0xFF) == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(((a & 0x0F) + (value & 0x0F) + carry) > 0x0F);
    machine.setCarryFlag(result > 0xFF);

    machine.setA(static_cast<uint8_t>(result));
    return cycles();
}

std::string ADC_A_N::mnemonic() const
{
    std::stringstream ss;
    ss << "ADC A,$" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(value);
    return ss.str();
}

uint8_t ADC_A_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t a = machine.getA();
    uint8_t value = memory.read(machine.getHL());
    uint8_t carry = machine.getCarryFlag() ? 1 : 0;
    uint16_t result = a + value + carry;

    machine.setZeroFlag((result & 0xFF) == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(((a & 0x0F) + (value & 0x0F) + carry) > 0x0F);
    machine.setCarryFlag(result > 0xFF);

    machine.setA(static_cast<uint8_t>(result));
    return cycles();
}

// ===== SUB =====

uint8_t SUB_A_R::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t a = machine.getA();
    uint8_t value = machine.getRegister(src);
    int16_t result = a - value;

    machine.setZeroFlag((result & 0xFF) == 0);
    machine.setSubtractFlag(true);
    machine.setHalfCarryFlag((a & 0x0F) < (value & 0x0F));
    machine.setCarryFlag(result < 0);

    machine.setA(static_cast<uint8_t>(result));
    return cycles();
}

std::string SUB_A_R::mnemonic() const
{
    return "SUB A," + getRegisterName(src);
}

uint8_t SUB_A_N::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t a = machine.getA();
    int16_t result = a - value;

    machine.setZeroFlag((result & 0xFF) == 0);
    machine.setSubtractFlag(true);
    machine.setHalfCarryFlag((a & 0x0F) < (value & 0x0F));
    machine.setCarryFlag(result < 0);

    machine.setA(static_cast<uint8_t>(result));
    return cycles();
}

std::string SUB_A_N::mnemonic() const
{
    std::stringstream ss;
    ss << "SUB A,$" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(value);
    return ss.str();
}

uint8_t SUB_A_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t a = machine.getA();
    uint8_t value = memory.read(machine.getHL());
    int16_t result = a - value;

    machine.setZeroFlag((result & 0xFF) == 0);
    machine.setSubtractFlag(true);
    machine.setHalfCarryFlag((a & 0x0F) < (value & 0x0F));
    machine.setCarryFlag(result < 0);

    machine.setA(static_cast<uint8_t>(result));
    return cycles();
}

// ===== SBC =====

uint8_t SBC_A_R::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t a = machine.getA();
    uint8_t value = machine.getRegister(src);
    uint8_t carry = machine.getCarryFlag() ? 1 : 0;
    int16_t result = a - value - carry;

    machine.setZeroFlag((result & 0xFF) == 0);
    machine.setSubtractFlag(true);
    machine.setHalfCarryFlag((a & 0x0F) < ((value & 0x0F) + carry));
    machine.setCarryFlag(result < 0);

    machine.setA(static_cast<uint8_t>(result));
    return cycles();
}

std::string SBC_A_R::mnemonic() const
{
    return "SBC A," + getRegisterName(src);
}

uint8_t SBC_A_N::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t a = machine.getA();
    uint8_t carry = machine.getCarryFlag() ? 1 : 0;
    int16_t result = a - value - carry;

    machine.setZeroFlag((result & 0xFF) == 0);
    machine.setSubtractFlag(true);
    machine.setHalfCarryFlag((a & 0x0F) < ((value & 0x0F) + carry));
    machine.setCarryFlag(result < 0);

    machine.setA(static_cast<uint8_t>(result));
    return cycles();
}

std::string SBC_A_N::mnemonic() const
{
    std::stringstream ss;
    ss << "SBC A,$" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(value);
    return ss.str();
}

uint8_t SBC_A_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t a = machine.getA();
    uint8_t value = memory.read(machine.getHL());
    uint8_t carry = machine.getCarryFlag() ? 1 : 0;
    int16_t result = a - value - carry;

    machine.setZeroFlag((result & 0xFF) == 0);
    machine.setSubtractFlag(true);
    machine.setHalfCarryFlag((a & 0x0F) < ((value & 0x0F) + carry));
    machine.setCarryFlag(result < 0);

    machine.setA(static_cast<uint8_t>(result));
    return cycles();
}

// ===== AND =====

uint8_t AND_A_R::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t result = machine.getA() & machine.getRegister(src);

    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(true);
    machine.setCarryFlag(false);

    machine.setA(result);
    return cycles();
}

std::string AND_A_R::mnemonic() const
{
    return "AND A," + getRegisterName(src);
}

uint8_t AND_A_N::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t result = machine.getA() & value;

    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(true);
    machine.setCarryFlag(false);

    machine.setA(result);
    return cycles();
}

std::string AND_A_N::mnemonic() const
{
    std::stringstream ss;
    ss << "AND A,$" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(value);
    return ss.str();
}

uint8_t AND_A_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t result = machine.getA() & memory.read(machine.getHL());

    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(true);
    machine.setCarryFlag(false);

    machine.setA(result);
    return cycles();
}

// ===== OR =====

uint8_t OR_A_R::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t result = machine.getA() | machine.getRegister(src);

    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(false);

    machine.setA(result);
    return cycles();
}

std::string OR_A_R::mnemonic() const
{
    return "OR A," + getRegisterName(src);
}

uint8_t OR_A_N::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t result = machine.getA() | value;

    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(false);

    machine.setA(result);
    return cycles();
}

std::string OR_A_N::mnemonic() const
{
    std::stringstream ss;
    ss << "OR A,$" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(value);
    return ss.str();
}

uint8_t OR_A_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t result = machine.getA() | memory.read(machine.getHL());

    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(false);

    machine.setA(result);
    return cycles();
}

// ===== XOR =====

uint8_t XOR_A_R::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t result = machine.getA() ^ machine.getRegister(src);

    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(false);

    machine.setA(result);
    return cycles();
}

std::string XOR_A_R::mnemonic() const
{
    return "XOR A," + getRegisterName(src);
}

uint8_t XOR_A_N::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t result = machine.getA() ^ value;

    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(false);

    machine.setA(result);
    return cycles();
}

std::string XOR_A_N::mnemonic() const
{
    std::stringstream ss;
    ss << "XOR A,$" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(value);
    return ss.str();
}

uint8_t XOR_A_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t result = machine.getA() ^ memory.read(machine.getHL());

    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(false);

    machine.setA(result);
    return cycles();
}

// ===== CP =====

uint8_t CP_A_R::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t a = machine.getA();
    uint8_t value = machine.getRegister(src);
    int16_t result = a - value;

    machine.setZeroFlag((result & 0xFF) == 0);
    machine.setSubtractFlag(true);
    machine.setHalfCarryFlag((a & 0x0F) < (value & 0x0F));
    machine.setCarryFlag(result < 0);

    // CP doesn't modify A
    return cycles();
}

std::string CP_A_R::mnemonic() const
{
    return "CP A," + getRegisterName(src);
}

uint8_t CP_A_N::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t a = machine.getA();
    int16_t result = a - value;

    machine.setZeroFlag((result & 0xFF) == 0);
    machine.setSubtractFlag(true);
    machine.setHalfCarryFlag((a & 0x0F) < (value & 0x0F));
    machine.setCarryFlag(result < 0);

    return cycles();
}

std::string CP_A_N::mnemonic() const
{
    std::stringstream ss;
    ss << "CP A,$" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(value);
    return ss.str();
}

uint8_t CP_A_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t a = machine.getA();
    uint8_t value = memory.read(machine.getHL());
    int16_t result = a - value;

    machine.setZeroFlag((result & 0xFF) == 0);
    machine.setSubtractFlag(true);
    machine.setHalfCarryFlag((a & 0x0F) < (value & 0x0F));
    machine.setCarryFlag(result < 0);

    return cycles();
}

// ===== INC/DEC 8-bit =====

uint8_t INC_R::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t value = machine.getRegister(reg);
    uint8_t result = value + 1;

    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag((value & 0x0F) == 0x0F);
    // Carry flag not affected

    machine.setRegister(reg, result);
    return cycles();
}

std::string INC_R::mnemonic() const
{
    return "INC " + getRegisterName(reg);
}

uint8_t INC_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint16_t addr = machine.getHL();
    uint8_t value = memory.read(addr);
    uint8_t result = value + 1;

    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag((value & 0x0F) == 0x0F);

    memory.write(addr, result);
    return cycles();
}

uint8_t DEC_R::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t value = machine.getRegister(reg);
    uint8_t result = value - 1;

    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(true);
    machine.setHalfCarryFlag((value & 0x0F) == 0x00);
    // Carry flag not affected

    machine.setRegister(reg, result);
    return cycles();
}

std::string DEC_R::mnemonic() const
{
    return "DEC " + getRegisterName(reg);
}

uint8_t DEC_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint16_t addr = machine.getHL();
    uint8_t value = memory.read(addr);
    uint8_t result = value - 1;

    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(true);
    machine.setHalfCarryFlag((value & 0x0F) == 0x00);

    memory.write(addr, result);
    return cycles();
}

// ===== 16-bit Arithmetic =====

uint8_t ADD_HL_RR::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint16_t hl = machine.getHL();
    uint16_t value;

    switch (src)
    {
    case RegisterPair::BC:
        value = machine.getBC();
        break;
    case RegisterPair::DE:
        value = machine.getDE();
        break;
    case RegisterPair::HL:
        value = machine.getHL();
        break;
    case RegisterPair::SP:
        value = machine.getSP();
        break;
    }

    uint32_t result = hl + value;

    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(((hl & 0x0FFF) + (value & 0x0FFF)) > 0x0FFF);
    machine.setCarryFlag(result > 0xFFFF);

    machine.setHL(static_cast<uint16_t>(result));
    return cycles();
}

std::string ADD_HL_RR::mnemonic() const
{
    std::string reg;
    switch (src)
    {
    case RegisterPair::BC:
        reg = "BC";
        break;
    case RegisterPair::DE:
        reg = "DE";
        break;
    case RegisterPair::HL:
        reg = "HL";
        break;
    case RegisterPair::SP:
        reg = "SP";
        break;
    }
    return "ADD HL," + reg;
}

uint8_t INC_RR::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    switch (reg)
    {
    case RegisterPair::BC:
        machine.setBC(machine.getBC() + 1);
        break;
    case RegisterPair::DE:
        machine.setDE(machine.getDE() + 1);
        break;
    case RegisterPair::HL:
        machine.setHL(machine.getHL() + 1);
        break;
    case RegisterPair::SP:
        machine.setSP(machine.getSP() + 1);
        break;
    }
    // No flags affected
    return cycles();
}

std::string INC_RR::mnemonic() const
{
    std::string regname;
    switch (reg)
    {
    case RegisterPair::BC:
        regname = "BC";
        break;
    case RegisterPair::DE:
        regname = "DE";
        break;
    case RegisterPair::HL:
        regname = "HL";
        break;
    case RegisterPair::SP:
        regname = "SP";
        break;
    }
    return "INC " + regname;
}

uint8_t DEC_RR::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    switch (reg)
    {
    case RegisterPair::BC:
        machine.setBC(machine.getBC() - 1);
        break;
    case RegisterPair::DE:
        machine.setDE(machine.getDE() - 1);
        break;
    case RegisterPair::HL:
        machine.setHL(machine.getHL() - 1);
        break;
    case RegisterPair::SP:
        machine.setSP(machine.getSP() - 1);
        break;
    }
    // No flags affected
    return cycles();
}

std::string DEC_RR::mnemonic() const
{
    std::string regname;
    switch (reg)
    {
    case RegisterPair::BC:
        regname = "BC";
        break;
    case RegisterPair::DE:
        regname = "DE";
        break;
    case RegisterPair::HL:
        regname = "HL";
        break;
    case RegisterPair::SP:
        regname = "SP";
        break;
    }
    return "DEC " + regname;
}

uint8_t ADD_SP_E::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint16_t sp = machine.getSP();
    uint16_t result = sp + offset;

    machine.setZeroFlag(false);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(((sp & 0x0F) + (offset & 0x0F)) > 0x0F);
    machine.setCarryFlag(((sp & 0xFF) + (offset & 0xFF)) > 0xFF);

    machine.setSP(result);
    return cycles();
}

std::string ADD_SP_E::mnemonic() const
{
    std::stringstream ss;
    ss << "ADD SP," << std::dec << static_cast<int>(offset);
    return ss.str();
}

uint8_t LD_HL_SP_E::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint16_t sp = machine.getSP();
    uint16_t result = sp + offset;

    machine.setZeroFlag(false);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(((sp & 0x0F) + (offset & 0x0F)) > 0x0F);
    machine.setCarryFlag(((sp & 0xFF) + (offset & 0xFF)) > 0xFF);

    machine.setHL(result);
    return cycles();
}

std::string LD_HL_SP_E::mnemonic() const
{
    std::stringstream ss;
    ss << "LD HL,SP+" << std::dec << static_cast<int>(offset);
    return ss.str();
}

// ===== Special =====

uint8_t DAA::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t a = machine.getA();
    uint8_t correction = 0;

    if (machine.getSubtractFlag())
    {
        // After subtraction
        if (machine.getCarryFlag())
        {
            correction |= 0x60;
        }
        if (machine.getHalfCarryFlag())
        {
            correction |= 0x06;
        }
        a -= correction;
    }
    else
    {
        // After addition
        if (machine.getCarryFlag() || a > 0x99)
        {
            correction |= 0x60;
            machine.setCarryFlag(true);
        }
        if (machine.getHalfCarryFlag() || (a & 0x0F) > 0x09)
        {
            correction |= 0x06;
        }
        a += correction;
    }

    machine.setA(a);
    machine.setZeroFlag(a == 0);
    machine.setHalfCarryFlag(false);

    return cycles();
}

uint8_t CPL::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    machine.setA(~machine.getA());
    machine.setSubtractFlag(true);
    machine.setHalfCarryFlag(true);
    return cycles();
}

uint8_t CCF::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    machine.setCarryFlag(!machine.getCarryFlag());
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    return cycles();
}

uint8_t SCF::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    machine.setCarryFlag(true);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    return cycles();
}
// RLCA - Rotate Left Circular A
uint8_t RLCA::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t a = machine.getA();
    bool bit7 = (a & 0x80) != 0;

    a = (a << 1) | (bit7 ? 1 : 0);
    machine.setA(a);

    // Flags: Z=0, N=0, H=0, C=bit7
    machine.setZeroFlag(false); // RLCA always clears Zero flag
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(bit7);

    return cycles();
}

// RRCA - Rotate Right Circular A
uint8_t RRCA::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t a = machine.getA();
    bool bit0 = (a & 0x01) != 0;

    a = (a >> 1) | (bit0 ? 0x80 : 0);
    machine.setA(a);

    // Flags: Z=0, N=0, H=0, C=bit0
    machine.setZeroFlag(false); // RRCA always clears Zero flag
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(bit0);

    return cycles();
}

// RLA - Rotate Left through Carry A
uint8_t RLA::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t a = machine.getA();
    bool bit7 = (a & 0x80) != 0;
    bool carry = machine.getCarryFlag();

    a = (a << 1) | (carry ? 1 : 0);
    machine.setA(a);

    // Flags: Z=0, N=0, H=0, C=bit7
    machine.setZeroFlag(false); // RLA always clears Zero flag
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(bit7);

    return cycles();
}

// RRA - Rotate Right through Carry A
uint8_t RRA::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    uint8_t a = machine.getA();
    bool bit0 = (a & 0x01) != 0;
    bool carry = machine.getCarryFlag();

    a = (a >> 1) | (carry ? 0x80 : 0);
    machine.setA(a);

    // Flags: Z=0, N=0, H=0, C=bit0
    machine.setZeroFlag(false); // RRA always clears Zero flag
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(bit0);

    return cycles();
}