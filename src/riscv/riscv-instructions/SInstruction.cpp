#include "SInstruction.hpp"
#include "../vm.hpp"
#include <cassert>

#ifdef DEBUG_TRACE
#include <iostream>
#endif

// Enum for S-type opcodes
enum class SOpcode : uint8_t
{
    STORE = 0x23
};

// Enum for S-type funct3 values
enum class SFunct3 : uint8_t
{
    SB = 0x0, // Store Byte
    SH = 0x1, // Store Halfword
    SW = 0x2  // Store Word
};

SInstruction::SInstruction()
    : opcode(0), rs1(0), rs2(0), funct3(0), imm(0) {}

SInstruction::SInstruction(uint32_t instr_word)
{
    opcode = instr_word & 0x7F;
    funct3 = (instr_word >> 12) & 0x07;
    rs1 = (instr_word >> 15) & 0x1F;
    rs2 = (instr_word >> 20) & 0x1F;
    int32_t imm_11_5 = (instr_word >> 25) & 0x7F;
    int32_t imm_4_0 = (instr_word >> 7) & 0x1F;
    imm = (imm_11_5 << 5) | imm_4_0;
    if (imm & 0x800)
    {
        imm |= 0xFFFFF000;
    }
}

void SInstruction::execute(Machine &machine) const
{
    SOpcode op = static_cast<SOpcode>(opcode);

    if (op != SOpcode::STORE)
    {
#ifdef DEBUG_TRACE
        std::cout << "Unknown S-type opcode: 0x" << std::hex << (int)opcode << std::dec << std::endl;
#endif
        assert(false && "Invalid opcode for S-type instruction");
        machine.setPC(machine.getPC() + 4);
        return;
    }

    // Get source register value and base address
    uint32_t rs1_val = machine.readRegister(rs1);
    uint32_t rs2_val = machine.readRegister(rs2);
    uint32_t address = rs1_val + imm;

    SFunct3 funct3_val = static_cast<SFunct3>(funct3);

    switch (funct3_val)
    {
    case SFunct3::SB: // Store Byte
    {
        if (address >= 65536)
        {
#ifdef DEBUG_TRACE
            std::cout << "S-type (SB): Memory access out of bounds at address 0x"
                      << std::hex << address << std::dec << std::endl;
#endif
            machine.setPC(machine.getPC() + 4);
            return;
        }
        machine.writeMemoryByte(address, static_cast<uint8_t>(rs2_val & 0xFF));
#ifdef DEBUG_TRACE
        std::cout << "S-type (SB): MEM[0x" << std::hex << address << std::dec
                  << "] = 0x" << std::hex << (rs2_val & 0xFF) << std::dec
                  << " (rs1=" << (int)rs1 << " + imm=" << imm << ")" << std::endl;
#endif
        break;
    }
    case SFunct3::SH: // Store Halfword
    {
        if (address + 1 >= 65536)
        {
#ifdef DEBUG_TRACE
            std::cout << "S-type (SH): Memory access out of bounds at address 0x"
                      << std::hex << address << std::dec << std::endl;
#endif
            machine.setPC(machine.getPC() + 4);
            return;
        }
        // Little-endian store
        machine.writeMemoryByte(address, static_cast<uint8_t>(rs2_val & 0xFF));
        machine.writeMemoryByte(address + 1, static_cast<uint8_t>((rs2_val >> 8) & 0xFF));
#ifdef DEBUG_TRACE
        std::cout << "S-type (SH): MEM[0x" << std::hex << address << std::dec
                  << "] = 0x" << std::hex << (rs2_val & 0xFFFF) << std::dec
                  << " (rs1=" << (int)rs1 << " + imm=" << imm << ")" << std::endl;
#endif
        break;
    }
    case SFunct3::SW: // Store Word
    {
        if (address + 3 >= 65536)
        {
#ifdef DEBUG_TRACE
            std::cout << "S-type (SW): Memory access out of bounds at address 0x"
                      << std::hex << address << std::dec << std::endl;
#endif
            machine.setPC(machine.getPC() + 4);
            return;
        }
        // Little-endian store
        machine.writeMemoryByte(address, static_cast<uint8_t>(rs2_val & 0xFF));
        machine.writeMemoryByte(address + 1, static_cast<uint8_t>((rs2_val >> 8) & 0xFF));
        machine.writeMemoryByte(address + 2, static_cast<uint8_t>((rs2_val >> 16) & 0xFF));
        machine.writeMemoryByte(address + 3, static_cast<uint8_t>((rs2_val >> 24) & 0xFF));
#ifdef DEBUG_TRACE
        std::cout << "S-type (SW): MEM[0x" << std::hex << address << std::dec
                  << "] = 0x" << std::hex << rs2_val << std::dec
                  << " (rs1=" << (int)rs1 << " + imm=" << imm << ")" << std::endl;
#endif
        break;
    }
    default:
#ifdef DEBUG_TRACE
        std::cout << "Unknown S-type funct3: 0x" << std::hex << (int)funct3 << std::dec << std::endl;
#endif
        assert(false && "Invalid Funct3 for S-type instruction");
        break;
    }

    // Update PC: move to next instruction
    machine.setPC(machine.getPC() + 4);
}

uint8_t SInstruction::getOpcode() const { return opcode; }
uint8_t SInstruction::getRs1() const { return rs1; }
uint8_t SInstruction::getRs2() const { return rs2; }
uint8_t SInstruction::getFunct3() const { return funct3; }
int32_t SInstruction::getImm() const { return imm; }
