#include "CBInstructions.hpp"

/// ===== ROTATE INSTRUCTIONS =====

uint8_t RLC_R::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t value = machine.getRegister(reg);
    uint8_t carry_out = (value >> 7) & 1;      // MSB goes to carry
    uint8_t result = (value << 1) | carry_out; // LSB gets old carry

    machine.setRegister(reg, result);
    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(carry_out != 0);

    return cycles();
}

std::string RLC_R::mnemonic() const
{
    std::string regName;
    switch (reg)
    {
    case GBRegister::A:
        regName = "A";
        break;
    case GBRegister::B:
        regName = "B";
        break;
    case GBRegister::C:
        regName = "C";
        break;
    case GBRegister::D:
        regName = "D";
        break;
    case GBRegister::E:
        regName = "E";
        break;
    case GBRegister::H:
        regName = "H";
        break;
    case GBRegister::L:
        regName = "L";
        break;
    default:
        regName = "?";
        break;
    }
    return "RLC " + regName;
}

uint8_t RRC_R::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t value = machine.getRegister(reg);
    uint8_t carry_out = value & 1;                    // LSB goes to carry
    uint8_t result = (value >> 1) | (carry_out << 7); // MSB gets old carry

    machine.setRegister(reg, result);
    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(carry_out != 0);

    return cycles();
}

std::string RRC_R::mnemonic() const
{
    std::string regName;
    switch (reg)
    {
    case GBRegister::A:
        regName = "A";
        break;
    case GBRegister::B:
        regName = "B";
        break;
    case GBRegister::C:
        regName = "C";
        break;
    case GBRegister::D:
        regName = "D";
        break;
    case GBRegister::E:
        regName = "E";
        break;
    case GBRegister::H:
        regName = "H";
        break;
    case GBRegister::L:
        regName = "L";
        break;
    default:
        regName = "?";
        break;
    }
    return "RRC " + regName;
}

uint8_t RL_R::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t value = machine.getRegister(reg);
    uint8_t carry_in = machine.getCarryFlag() ? 1 : 0;
    uint8_t carry_out = (value >> 7) & 1;     // MSB goes to carry
    uint8_t result = (value << 1) | carry_in; // LSB gets old carry

    machine.setRegister(reg, result);
    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(carry_out != 0);

    return cycles();
}

std::string RL_R::mnemonic() const
{
    std::string regName;
    switch (reg)
    {
    case GBRegister::A:
        regName = "A";
        break;
    case GBRegister::B:
        regName = "B";
        break;
    case GBRegister::C:
        regName = "C";
        break;
    case GBRegister::D:
        regName = "D";
        break;
    case GBRegister::E:
        regName = "E";
        break;
    case GBRegister::H:
        regName = "H";
        break;
    case GBRegister::L:
        regName = "L";
        break;
    default:
        regName = "?";
        break;
    }
    return "RL " + regName;
}

uint8_t RR_R::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t value = machine.getRegister(reg);
    uint8_t carry_in = machine.getCarryFlag() ? 1 : 0;
    uint8_t carry_out = value & 1;                   // LSB goes to carry
    uint8_t result = (value >> 1) | (carry_in << 7); // MSB gets old carry

    machine.setRegister(reg, result);
    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(carry_out != 0);

    return cycles();
}

std::string RR_R::mnemonic() const
{
    std::string regName;
    switch (reg)
    {
    case GBRegister::A:
        regName = "A";
        break;
    case GBRegister::B:
        regName = "B";
        break;
    case GBRegister::C:
        regName = "C";
        break;
    case GBRegister::D:
        regName = "D";
        break;
    case GBRegister::E:
        regName = "E";
        break;
    case GBRegister::H:
        regName = "H";
        break;
    case GBRegister::L:
        regName = "L";
        break;
    default:
        regName = "?";
        break;
    }
    return "RR " + regName;
}

/// ===== SHIFT INSTRUCTIONS =====

uint8_t SLA_R::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t value = machine.getRegister(reg);
    uint8_t carry_out = (value >> 7) & 1; // MSB goes to carry
    uint8_t result = value << 1;          // Shift left, LSB becomes 0

    machine.setRegister(reg, result);
    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(carry_out != 0);

    return cycles();
}

std::string SLA_R::mnemonic() const
{
    std::string regName;
    switch (reg)
    {
    case GBRegister::A:
        regName = "A";
        break;
    case GBRegister::B:
        regName = "B";
        break;
    case GBRegister::C:
        regName = "C";
        break;
    case GBRegister::D:
        regName = "D";
        break;
    case GBRegister::E:
        regName = "E";
        break;
    case GBRegister::H:
        regName = "H";
        break;
    case GBRegister::L:
        regName = "L";
        break;
    default:
        regName = "?";
        break;
    }
    return "SLA " + regName;
}

uint8_t SRA_R::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t value = machine.getRegister(reg);
    uint8_t carry_out = value & 1;       // LSB goes to carry
    uint8_t msb = value & 0x80;          // Preserve MSB (sign bit)
    uint8_t result = (value >> 1) | msb; // Shift right, MSB stays

    machine.setRegister(reg, result);
    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(carry_out != 0);

    return cycles();
}

std::string SRA_R::mnemonic() const
{
    std::string regName;
    switch (reg)
    {
    case GBRegister::A:
        regName = "A";
        break;
    case GBRegister::B:
        regName = "B";
        break;
    case GBRegister::C:
        regName = "C";
        break;
    case GBRegister::D:
        regName = "D";
        break;
    case GBRegister::E:
        regName = "E";
        break;
    case GBRegister::H:
        regName = "H";
        break;
    case GBRegister::L:
        regName = "L";
        break;
    default:
        regName = "?";
        break;
    }
    return "SRA " + regName;
}

uint8_t SRL_R::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t value = machine.getRegister(reg);
    uint8_t carry_out = value & 1; // LSB goes to carry
    uint8_t result = value >> 1;   // Shift right, MSB becomes 0

    machine.setRegister(reg, result);
    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(carry_out != 0);

    return cycles();
}

std::string SRL_R::mnemonic() const
{
    std::string regName;
    switch (reg)
    {
    case GBRegister::A:
        regName = "A";
        break;
    case GBRegister::B:
        regName = "B";
        break;
    case GBRegister::C:
        regName = "C";
        break;
    case GBRegister::D:
        regName = "D";
        break;
    case GBRegister::E:
        regName = "E";
        break;
    case GBRegister::H:
        regName = "H";
        break;
    case GBRegister::L:
        regName = "L";
        break;
    default:
        regName = "?";
        break;
    }
    return "SRL " + regName;
}

uint8_t SWAP_R::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t value = machine.getRegister(reg);
    uint8_t result = ((value & 0x0F) << 4) | ((value & 0xF0) >> 4); // Swap nibbles

    machine.setRegister(reg, result);
    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(false);

    return cycles();
}

std::string SWAP_R::mnemonic() const
{
    std::string regName;
    switch (reg)
    {
    case GBRegister::A:
        regName = "A";
        break;
    case GBRegister::B:
        regName = "B";
        break;
    case GBRegister::C:
        regName = "C";
        break;
    case GBRegister::D:
        regName = "D";
        break;
    case GBRegister::E:
        regName = "E";
        break;
    case GBRegister::H:
        regName = "H";
        break;
    case GBRegister::L:
        regName = "L";
        break;
    default:
        regName = "?";
        break;
    }
    return "SWAP " + regName;
}

/// ===== BIT TEST INSTRUCTIONS =====

uint8_t BIT_R::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t value = machine.getRegister(reg);
    uint8_t bit_value = (value >> bit) & 1;

    machine.setZeroFlag(bit_value == 0); // Z = 1 if bit is 0
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(true);
    // Carry unchanged

    return cycles();
}

std::string BIT_R::mnemonic() const
{
    std::string regName;
    switch (reg)
    {
    case GBRegister::A:
        regName = "A";
        break;
    case GBRegister::B:
        regName = "B";
        break;
    case GBRegister::C:
        regName = "C";
        break;
    case GBRegister::D:
        regName = "D";
        break;
    case GBRegister::E:
        regName = "E";
        break;
    case GBRegister::H:
        regName = "H";
        break;
    case GBRegister::L:
        regName = "L";
        break;
    default:
        regName = "?";
        break;
    }
    return "BIT " + std::to_string(bit) + "," + regName;
}

/// ===== BIT SET INSTRUCTIONS =====

uint8_t SET_R::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t value = machine.getRegister(reg);
    uint8_t result = value | (1 << bit); // Set bit

    machine.setRegister(reg, result);

    return cycles();
}

std::string SET_R::mnemonic() const
{
    std::string regName;
    switch (reg)
    {
    case GBRegister::A:
        regName = "A";
        break;
    case GBRegister::B:
        regName = "B";
        break;
    case GBRegister::C:
        regName = "C";
        break;
    case GBRegister::D:
        regName = "D";
        break;
    case GBRegister::E:
        regName = "E";
        break;
    case GBRegister::H:
        regName = "H";
        break;
    case GBRegister::L:
        regName = "L";
        break;
    default:
        regName = "?";
        break;
    }
    return "SET " + std::to_string(bit) + "," + regName;
}

/// ===== BIT RESET INSTRUCTIONS =====

uint8_t RES_R::execute(GBMachine &machine, GBMemory &memory)
{
    uint8_t value = machine.getRegister(reg);
    uint8_t result = value & ~(1 << bit); // Reset bit

    machine.setRegister(reg, result);

    return cycles();
}

std::string RES_R::mnemonic() const
{
    std::string regName;
    switch (reg)
    {
    case GBRegister::A:
        regName = "A";
        break;
    case GBRegister::B:
        regName = "B";
        break;
    case GBRegister::C:
        regName = "C";
        break;
    case GBRegister::D:
        regName = "D";
        break;
    case GBRegister::E:
        regName = "E";
        break;
    case GBRegister::H:
        regName = "H";
        break;
    case GBRegister::L:
        regName = "L";
        break;
    default:
        regName = "?";
        break;
    }
    return "RES " + std::to_string(bit) + "," + regName;
}

/// ===== MEMORY VARIANTS (HL) =====

uint8_t RLC_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint16_t addr = machine.getHL();
    uint8_t value = memory.read(addr);
    uint8_t carry_out = (value >> 7) & 1;
    uint8_t result = (value << 1) | carry_out;

    memory.write(addr, result);
    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(carry_out != 0);

    return cycles();
}

uint8_t RRC_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint16_t addr = machine.getHL();
    uint8_t value = memory.read(addr);
    uint8_t carry_out = value & 1;
    uint8_t result = (value >> 1) | (carry_out << 7);

    memory.write(addr, result);
    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(carry_out != 0);

    return cycles();
}

uint8_t RL_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint16_t addr = machine.getHL();
    uint8_t value = memory.read(addr);
    uint8_t carry_in = machine.getCarryFlag() ? 1 : 0;
    uint8_t carry_out = (value >> 7) & 1;
    uint8_t result = (value << 1) | carry_in;

    memory.write(addr, result);
    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(carry_out != 0);

    return cycles();
}

uint8_t RR_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint16_t addr = machine.getHL();
    uint8_t value = memory.read(addr);
    uint8_t carry_in = machine.getCarryFlag() ? 1 : 0;
    uint8_t carry_out = value & 1;
    uint8_t result = (value >> 1) | (carry_in << 7);

    memory.write(addr, result);
    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(carry_out != 0);

    return cycles();
}

uint8_t SLA_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint16_t addr = machine.getHL();
    uint8_t value = memory.read(addr);
    uint8_t carry_out = (value >> 7) & 1;
    uint8_t result = value << 1;

    memory.write(addr, result);
    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(carry_out != 0);

    return cycles();
}

uint8_t SRA_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint16_t addr = machine.getHL();
    uint8_t value = memory.read(addr);
    uint8_t carry_out = value & 1;
    uint8_t msb = value & 0x80;
    uint8_t result = (value >> 1) | msb;

    memory.write(addr, result);
    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(carry_out != 0);

    return cycles();
}

uint8_t SRL_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint16_t addr = machine.getHL();
    uint8_t value = memory.read(addr);
    uint8_t carry_out = value & 1;
    uint8_t result = value >> 1;

    memory.write(addr, result);
    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(carry_out != 0);

    return cycles();
}

uint8_t SWAP_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint16_t addr = machine.getHL();
    uint8_t value = memory.read(addr);
    uint8_t result = ((value & 0x0F) << 4) | ((value & 0xF0) >> 4);

    memory.write(addr, result);
    machine.setZeroFlag(result == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(false);
    machine.setCarryFlag(false);

    return cycles();
}

uint8_t BIT_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint16_t addr = machine.getHL();
    uint8_t value = memory.read(addr);
    uint8_t bit_value = (value >> bit) & 1;

    machine.setZeroFlag(bit_value == 0);
    machine.setSubtractFlag(false);
    machine.setHalfCarryFlag(true);

    return cycles();
}

std::string BIT_HL::mnemonic() const
{
    return "BIT " + std::to_string(bit) + ",(HL)";
}

uint8_t SET_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint16_t addr = machine.getHL();
    uint8_t value = memory.read(addr);
    uint8_t result = value | (1 << bit);

    memory.write(addr, result);

    return cycles();
}

std::string SET_HL::mnemonic() const
{
    return "SET " + std::to_string(bit) + ",(HL)";
}

uint8_t RES_HL::execute(GBMachine &machine, GBMemory &memory)
{
    uint16_t addr = machine.getHL();
    uint8_t value = memory.read(addr);
    uint8_t result = value & ~(1 << bit);

    memory.write(addr, result);

    return cycles();
}

std::string RES_HL::mnemonic() const
{
    return "RES " + std::to_string(bit) + ",(HL)";
}
