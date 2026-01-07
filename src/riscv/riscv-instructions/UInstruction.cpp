#include "UInstruction.hpp"
#include "../vm.hpp"
#include <cassert>

#ifdef DEBUG_TRACE
#include <iostream>
#endif

UInstruction::UInstruction() : opcode(0), rd(0), imm(0) {}

UInstruction::UInstruction(uint32_t instr_word)
{
    opcode = instr_word & 0x7F;
    rd = (instr_word >> 7) & 0x1F;
    imm = instr_word & 0xFFFFF000;
}

void UInstruction::execute(Machine &machine) const
{
    UOpcode op = static_cast<UOpcode>(opcode);

    switch (op)
    {
    case UOpcode::LUI:
    {
        // LUI: Load Upper Immediate
        // Loads the 20-bit immediate into the upper 20 bits of rd, filling lower 12 bits with zeros
#ifdef DEBUG_TRACE
        std::cout << "U-type (LUI): rd=" << (int)rd
                  << " = " << imm
                  << " (Load Upper Immediate)" << std::endl;
#endif

        machine.writeRegister(rd, static_cast<uint32_t>(imm));

        // Update PC: move to next instruction
        machine.setPC(machine.getPC() + 4);
        break;
    }
    case UOpcode::AUIPC:
    {
        // AUIPC: Add Upper Immediate to PC
        // Adds the 20-bit immediate (shifted left 12 bits) to the PC
        // rd = PC + imm
        uint32_t result = machine.getPC() + imm;

#ifdef DEBUG_TRACE
        std::cout << "U-type (AUIPC): rd=" << (int)rd
                  << " = 0x" << std::hex << result << std::dec
                  << " (PC=0x" << std::hex << machine.getPC() << std::dec
                  << " + imm=" << imm << ")" << std::endl;
#endif

        machine.writeRegister(rd, result);

        // Update PC: move to next instruction
        machine.setPC(machine.getPC() + 4);
        break;
    }
    default:
#ifdef DEBUG_TRACE
        std::cout << "Unknown U-type opcode: 0x" << std::hex << (int)opcode << std::dec << std::endl;
#endif
        assert(false && "Invalid opcode for U-type instruction");
        // Update PC: move to next instruction even for unknown opcodes
        machine.setPC(machine.getPC() + 4);
        break;
    }
}

uint8_t UInstruction::getOpcode() const { return opcode; }
uint8_t UInstruction::getRd() const { return rd; }
int32_t UInstruction::getImm() const { return imm; }
