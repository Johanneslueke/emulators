#include "ControlFlowInstructions.hpp"
#include <sstream>
#include <iomanip>

// Helper function to check condition
static bool checkCondition(const GBMachine &machine, GBCondition condition)
{
    switch (condition)
    {
    case GBCondition::NONE:
        return true;
    case GBCondition::NZ:
        return !machine.getZeroFlag();
    case GBCondition::Z:
        return machine.getZeroFlag();
    case GBCondition::NC:
        return !machine.getCarryFlag();
    case GBCondition::C:
        return machine.getCarryFlag();
    default:
        return false;
    }
}

// Helper function to get condition name
static std::string getConditionName(GBCondition condition)
{
    switch (condition)
    {
    case GBCondition::NZ:
        return "NZ";
    case GBCondition::Z:
        return "Z";
    case GBCondition::NC:
        return "NC";
    case GBCondition::C:
        return "C";
    default:
        return "";
    }
}

// ===== JP =====

uint8_t JP_NN::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    machine.setPC(address);
    return cycles();
}

std::string JP_NN::mnemonic() const
{
    std::stringstream ss;
    ss << "JP $" << std::hex << std::setw(4) << std::setfill('0') << address;
    return ss.str();
}

uint8_t JP_CC_NN::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    if (checkCondition(machine, condition))
    {
        machine.setPC(address);
        return 16;
    }
    return 12;
}

std::string JP_CC_NN::mnemonic() const
{
    std::stringstream ss;
    ss << "JP " << getConditionName(condition) << ",$" << std::hex << std::setw(4) << std::setfill('0') << address;
    return ss.str();
}

uint8_t JP_HL::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    machine.setPC(machine.getHL());
    return cycles();
}

// ===== JR =====

uint8_t JR_E::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    // Offset is relative to the address AFTER this instruction
    uint16_t pc = machine.getPC();
    machine.setPC(pc + offset);
    return cycles();
}

std::string JR_E::mnemonic() const
{
    std::stringstream ss;
    ss << "JR " << std::dec << static_cast<int>(offset);
    return ss.str();
}

uint8_t JR_CC_E::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    if (checkCondition(machine, condition))
    {
        uint16_t pc = machine.getPC();
        machine.setPC(pc + offset);
        return 12;
    }
    return 8;
}

std::string JR_CC_E::mnemonic() const
{
    std::stringstream ss;
    ss << "JR " << getConditionName(condition) << "," << std::dec << static_cast<int>(offset);
    return ss.str();
}

// ===== CALL =====

uint8_t CALL_NN::execute(GBMachine &machine, GBMemory &memory)
{
    // Push return address (current PC) onto stack
    uint16_t return_addr = machine.getPC();
    machine.setSP(machine.getSP() - 2);
    memory.write(machine.getSP(), static_cast<uint8_t>(return_addr & 0xFF));
    memory.write(machine.getSP() + 1, static_cast<uint8_t>(return_addr >> 8));

    // Jump to target address
    machine.setPC(address);
    return cycles();
}

std::string CALL_NN::mnemonic() const
{
    std::stringstream ss;
    ss << "CALL $" << std::hex << std::setw(4) << std::setfill('0') << address;
    return ss.str();
}

uint8_t CALL_CC_NN::execute(GBMachine &machine, GBMemory &memory)
{
    if (checkCondition(machine, condition))
    {
        // Push return address onto stack
        uint16_t return_addr = machine.getPC();
        machine.setSP(machine.getSP() - 2);
        memory.write(machine.getSP(), static_cast<uint8_t>(return_addr & 0xFF));
        memory.write(machine.getSP() + 1, static_cast<uint8_t>(return_addr >> 8));

        // Jump to target address
        machine.setPC(address);
        return 24;
    }
    return 12;
}

std::string CALL_CC_NN::mnemonic() const
{
    std::stringstream ss;
    ss << "CALL " << getConditionName(condition) << ",$" << std::hex << std::setw(4) << std::setfill('0') << address;
    return ss.str();
}

// ===== RET =====

uint8_t RET::execute(GBMachine &machine, GBMemory &memory)
{
    // Pop return address from stack
    uint8_t low = memory.read(machine.getSP());
    uint8_t high = memory.read(machine.getSP() + 1);
    uint16_t return_addr = (static_cast<uint16_t>(high) << 8) | low;
    machine.setSP(machine.getSP() + 2);

    machine.setPC(return_addr);
    return cycles();
}

uint8_t RET_CC::execute(GBMachine &machine, GBMemory &memory)
{
    if (checkCondition(machine, condition))
    {
        // Pop return address from stack
        uint8_t low = memory.read(machine.getSP());
        uint8_t high = memory.read(machine.getSP() + 1);
        uint16_t return_addr = (static_cast<uint16_t>(high) << 8) | low;
        machine.setSP(machine.getSP() + 2);

        machine.setPC(return_addr);
        return 20;
    }
    return 8;
}

std::string RET_CC::mnemonic() const
{
    return "RET " + getConditionName(condition);
}

uint8_t RETI::execute(GBMachine &machine, GBMemory &memory)
{
    // Pop return address from stack
    uint8_t low = memory.read(machine.getSP());
    uint8_t high = memory.read(machine.getSP() + 1);
    uint16_t return_addr = (static_cast<uint16_t>(high) << 8) | low;
    machine.setSP(machine.getSP() + 2);

    machine.setPC(return_addr);

    // Enable interrupts
    machine.setIME(true);

    return cycles();
}

// ===== RST =====

uint8_t RST::execute(GBMachine &machine, GBMemory &memory)
{
    // Push current PC onto stack
    uint16_t return_addr = machine.getPC();
    machine.setSP(machine.getSP() - 2);
    memory.write(machine.getSP(), static_cast<uint8_t>(return_addr & 0xFF));
    memory.write(machine.getSP() + 1, static_cast<uint8_t>(return_addr >> 8));

    // Jump to reset vector
    machine.setPC(vector);
    return cycles();
}

std::string RST::mnemonic() const
{
    std::stringstream ss;
    ss << "RST $" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(vector);
    return ss.str();
}

// ===== Miscellaneous =====

uint8_t NOP::execute(GBMachine &machine, GBMemory &memory)
{
    (void)machine;
    (void)memory;
    // Do nothing
    return cycles();
}

uint8_t HALT::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    machine.setHalted(true);
    return cycles();
}

uint8_t STOP::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    machine.setStopped(true);
    return cycles();
}

uint8_t DI::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    machine.setIME(false);
    return cycles();
}

uint8_t EI::execute(GBMachine &machine, GBMemory &memory)
{
    (void)memory;
    machine.setIME(true);
    return cycles();
}
