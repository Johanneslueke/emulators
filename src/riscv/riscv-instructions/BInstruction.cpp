#include "BInstruction.hpp"
#include "../vm.hpp"
#include <cassert>

#ifdef DEBUG_TRACE
#include <iostream>
#endif

BInstruction::BInstruction()
    : opcode(0), rs1(0), rs2(0), funct3(0), imm(0) {}

BInstruction::BInstruction(uint32_t instr_word)
{
    opcode = instr_word & 0x7F;
    funct3 = (instr_word >> 12) & 0x07;
    rs1 = (instr_word >> 15) & 0x1F;
    rs2 = (instr_word >> 20) & 0x1F;
    int32_t imm_12 = (instr_word >> 31) & 0x1;
    int32_t imm_11 = (instr_word >> 7) & 0x1;
    int32_t imm_10_5 = (instr_word >> 25) & 0x3F;
    int32_t imm_4_1 = (instr_word >> 8) & 0x0F;
    imm = (imm_12 << 12) | (imm_11 << 11) | (imm_10_5 << 5) | (imm_4_1 << 1);
    if (imm & 0x1000)
    {
        imm |= 0xFFFFE000;
    }
}

void BInstruction::execute(Machine &machine) const
{
    BOpcode op = static_cast<BOpcode>(opcode);

    if (op != BOpcode::BRANCH)
    {
#ifdef DEBUG_TRACE
        std::cout << "Unknown B-type opcode: 0x" << std::hex << (int)opcode << std::dec << std::endl;
#endif
        assert(false && "Invalid opcode for B-type instruction");
        machine.setPC(machine.getPC() + 4);
        return;
    }

    BFunct3 f3 = static_cast<BFunct3>(funct3);

    // Get register values
    uint32_t rs1_val = machine.readRegister(rs1);
    uint32_t rs2_val = machine.readRegister(rs2);

    bool branch_taken = false;
#ifdef DEBUG_TRACE
    const char *branch_name = "";
#endif

    switch (f3)
    {
    case BFunct3::BEQ:
        branch_taken = (rs1_val == rs2_val);
#ifdef DEBUG_TRACE
        branch_name = "BEQ";
#endif
        break;
    case BFunct3::BNE:
        branch_taken = (rs1_val != rs2_val);
#ifdef DEBUG_TRACE
        branch_name = "BNE";
#endif
        break;
    case BFunct3::BLT:
        branch_taken = (static_cast<int32_t>(rs1_val) < static_cast<int32_t>(rs2_val));
#ifdef DEBUG_TRACE
        branch_name = "BLT";
#endif
        break;
    case BFunct3::BGE:
        branch_taken = (static_cast<int32_t>(rs1_val) >= static_cast<int32_t>(rs2_val));
#ifdef DEBUG_TRACE
        branch_name = "BGE";
#endif
        break;
    case BFunct3::BLTU:
        branch_taken = (rs1_val < rs2_val);
#ifdef DEBUG_TRACE
        branch_name = "BLTU";
#endif
        break;
    case BFunct3::BGEU:
        branch_taken = (rs1_val >= rs2_val);
#ifdef DEBUG_TRACE
        branch_name = "BGEU";
#endif
        break;
    default:
#ifdef DEBUG_TRACE
        std::cout << "Unknown B-type funct3: 0x" << std::hex << (int)funct3 << std::dec << std::endl;
#endif
        assert(false && "Invalid Funct3 for B-type instruction");
        machine.setPC(machine.getPC() + 4);
        return;
    }

#ifdef DEBUG_TRACE
    uint32_t current_pc = machine.getPC();
    std::cout << "B-type (" << branch_name << "): rs1=" << (int)rs1
              << " (" << rs1_val << ") " << (branch_taken ? "==" : "!=") << " rs2=" << (int)rs2
              << " (" << rs2_val << ") offset=" << imm
              << " PC=" << current_pc
              << " -> " << (branch_taken ? (current_pc + imm) : (current_pc + 4))
              << " [" << (branch_taken ? "TAKEN" : "NOT TAKEN") << "]" << std::endl;
#endif

    // Update PC based on branch condition
    if (branch_taken)
    {
        // Branch taken: PC = PC + offset (offset is already in bytes)
        machine.setPC(machine.getPC() + imm);
    }
    else
    {
        // Branch not taken: PC = PC + 4 (next instruction)
        machine.setPC(machine.getPC() + 4);
    }
}

uint8_t BInstruction::getOpcode() const { return opcode; }
uint8_t BInstruction::getRs1() const { return rs1; }
uint8_t BInstruction::getRs2() const { return rs2; }
uint8_t BInstruction::getFunct3() const { return funct3; }
int32_t BInstruction::getImm() const { return imm; }
