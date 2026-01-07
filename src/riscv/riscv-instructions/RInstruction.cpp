#include "RInstruction.hpp"
#include "../vm.hpp"
#include <cassert>

#ifdef DEBUG_TRACE
#include <iostream>
#endif

RInstruction::RInstruction()
    : opcode(0), rd(0), rs1(0), rs2(0), funct3(0), funct7(0) {}

RInstruction::RInstruction(uint32_t instr_word)
{
    opcode = instr_word & 0x7F;
    rd = (instr_word >> 7) & 0x1F;
    funct3 = (instr_word >> 12) & 0x07;
    rs1 = (instr_word >> 15) & 0x1F;
    rs2 = (instr_word >> 20) & 0x1F;
    funct7 = (instr_word >> 25) & 0x7F;
}

uint8_t RInstruction::getOpcode() const { return opcode; }
uint8_t RInstruction::getRd() const { return rd; }
uint8_t RInstruction::getRs1() const { return rs1; }
uint8_t RInstruction::getRs2() const { return rs2; }
uint8_t RInstruction::getFunct3() const { return funct3; }
uint8_t RInstruction::getFunct7() const { return funct7; }

void RInstruction::execute(Machine &machine) const
{
    // R-type instructions: register-register operations
    uint32_t rs1_val = machine.readRegister(rs1);
    uint32_t rs2_val = machine.readRegister(rs2);
    uint32_t result = 0;

    constexpr uint32_t SHIFT_MASK = 0x1F;

    if (opcode == static_cast<uint8_t>(ROpcode::OP))
    {
        switch (static_cast<Funct3>(funct3))
        {
        case Funct3::ADD_SUB:
            switch (static_cast<Funct7>(funct7))
            {
            case Funct7::ADD_SRL:
                result = rs1_val + rs2_val; // ADD
                break;
            case Funct7::SUB_SRA:
                result = rs1_val - rs2_val; // SUB
                break;
            default:
                assert(false && "Invalid Funct7 for ADD_SUB");
                break;
            }
            break;

        case Funct3::SLL:
            result = rs1_val << (rs2_val & SHIFT_MASK); // SLL
            break;

        case Funct3::SLT:
            result = (int32_t)rs1_val < (int32_t)rs2_val ? 1 : 0; // SLT
            break;

        case Funct3::SLTU:
            result = rs1_val < rs2_val ? 1 : 0; // SLTU
            break;

        case Funct3::XOR:
            result = rs1_val ^ rs2_val; // XOR
            break;

        case Funct3::SRL_SRA:
            switch (static_cast<Funct7>(funct7))
            {
            case Funct7::ADD_SRL:
                result = rs1_val >> (rs2_val & SHIFT_MASK); // SRL
                break;
            case Funct7::SUB_SRA:
                result = (int32_t)rs1_val >> (rs2_val & SHIFT_MASK); // SRA
                break;
            default:
                assert(false && "Invalid Funct7 for SRL_SRA");
                break;
            }
            break;

        case Funct3::OR:
            result = rs1_val | rs2_val; // OR
            break;

        case Funct3::AND:
            result = rs1_val & rs2_val; // AND
            break;

        default:
            assert(false && "Invalid Funct3 for R-type instruction");
            break;
        }
    }

    // Write result to destination register
    machine.writeRegister(rd, result);

#ifdef DEBUG_TRACE
    std::cout << "R-type: rd=" << (int)rd << " = " << result << std::endl;
#endif

    // Update PC: move to next instruction
    machine.setPC(machine.getPC() + 4);
}
