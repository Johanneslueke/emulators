#include "JInstruction.hpp"
#include "../vm.hpp"
#include <cassert>

#ifdef DEBUG_TRACE
#include <iostream>
#endif

JInstruction::JInstruction() : opcode(0), rd(0), imm(0) {}

JInstruction::JInstruction(uint32_t instr_word)
{
    opcode = instr_word & 0x7F;
    rd = (instr_word >> 7) & 0x1F;
    int32_t imm_20 = (instr_word >> 31) & 0x1;
    int32_t imm_10_1 = (instr_word >> 21) & 0x3FF;
    int32_t imm_11 = (instr_word >> 20) & 0x1;
    int32_t imm_19_12 = (instr_word >> 12) & 0xFF;
    imm = (imm_20 << 20) | (imm_19_12 << 12) | (imm_11 << 11) | (imm_10_1 << 1);
    if (imm & 0x100000)
    {
        imm |= 0xFFE00000;
    }
}

void JInstruction::execute(Machine &machine) const
{
    JOpcode op = static_cast<JOpcode>(opcode);

    switch (op)
    {
    case JOpcode::JAL:
    {
        // JAL: Jump And Link
        // Save return address (PC + 4) to rd, then jump to PC + offset
        uint32_t return_address = machine.getPC() + 4;
        uint32_t target_address = machine.getPC() + imm;

#ifdef DEBUG_TRACE
        std::cout << "J-type (JAL): rd=" << (int)rd
                  << " = 0x" << std::hex << return_address << std::dec
                  << " PC=" << machine.getPC()
                  << " -> 0x" << std::hex << target_address << std::dec
                  << " (offset=" << imm << ")" << std::endl;
#endif

        // Write return address to destination register
        machine.writeRegister(rd, return_address);

        // Update PC to target address
        machine.setPC(target_address);
        break;
    }
    default:
#ifdef DEBUG_TRACE
        std::cout << "Unknown J-type opcode: 0x" << std::hex << (int)opcode << std::dec << std::endl;
#endif
        assert(false && "Invalid opcode for J-type instruction");
        // Update PC: move to next instruction even for unknown opcodes
        machine.setPC(machine.getPC() + 4);
        break;
    }
}

uint8_t JInstruction::getOpcode() const { return opcode; }
uint8_t JInstruction::getRd() const { return rd; }
int32_t JInstruction::getImm() const { return imm; }
