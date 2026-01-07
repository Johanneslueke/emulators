#include "Instruction.hpp"
#include "Memory.hpp"
#include "Machine.hpp"
#include "instructions/LoadInstructions.hpp"
#include "instructions/ArithmeticInstructions.hpp"
#include "instructions/ControlFlowInstructions.hpp"
#include "instructions/CBInstructions.hpp"
#include <stdexcept>

// Cycle timing table for all opcodes (0x00-0xFF)
// Indexed by opcode value (row = high nibble, col = low nibble)
// clang-format off
static const uint8_t CYCLE_TABLE[256] = {
    // 0x0X
    1,3,2,2,1,1,2,1,5,2,2,2,1,1,2,1,
    // 0x1X
    0,3,2,2,1,1,2,1,3,2,2,2,1,1,2,1,
    // 0x2X
    2,3,2,2,1,1,2,1,2,2,2,2,1,1,2,1,
    // 0x3X
    2,3,2,2,3,3,3,1,2,2,2,2,1,1,2,1,
    // 0x4X
    1,1,1,1,1,1,2,1,1,1,1,1,1,1,2,1,
    // 0x5X
    1,1,1,1,1,1,2,1,1,1,1,1,1,1,2,1,
    // 0x6X
    1,1,1,1,1,1,2,1,1,1,1,1,1,1,2,1,
    // 0x7X
    2,2,2,2,2,2,0,2,1,1,1,1,1,1,2,1,
    // 0x8X
    1,1,1,1,1,1,2,1,1,1,1,1,1,1,2,1,
    // 0x9X
    1,1,1,1,1,1,2,1,1,1,1,1,1,1,2,1,
    // 0xAX
    1,1,1,1,1,1,2,1,1,1,1,1,1,1,2,1,
    // 0xBX
    1,1,1,1,1,1,2,1,1,1,1,1,1,1,2,1,
    // 0xCX
    2,3,3,4,3,4,2,4,2,4,3,0,3,6,2,4,
    // 0xDX
    2,3,3,0,3,4,2,4,2,4,3,0,3,0,2,4,
    // 0xEX
    3,3,2,0,0,4,2,4,4,1,4,0,0,0,2,4,
    // 0xFX
    3,3,2,1,0,4,2,4,3,2,4,1,0,0,2,4,
};
// clang-format on

// Helper function to get cycle count from opcode
inline uint8_t getCycleCount(uint8_t opcode)
{
    return CYCLE_TABLE[opcode];
}

std::unique_ptr<GBInstruction> GBInstructionFactory::create(GBMemory &memory, uint16_t address)
{
    uint8_t opcode = memory.read(address);
    uint8_t operand1 = memory.read(address + 1);
    uint8_t operand2 = memory.read(address + 2);

    auto instr = create(opcode, operand1, operand2);
    if (instr)
    {
        instr->overrideCycles(getCycleCount(opcode));
    }
    return instr;
}

std::unique_ptr<GBInstruction> GBInstructionFactory::create(uint8_t opcode, uint8_t operand1, uint8_t operand2)
{
    // CB-prefixed instructions
    if (opcode == 0xCB)
    {
        return createCBInstruction(operand1);
    }

    // Helper lambda to combine two bytes into a 16-bit value
    auto makeWord = [](uint8_t low, uint8_t high) -> uint16_t
    {
        return static_cast<uint16_t>(low) | (static_cast<uint16_t>(high) << 8);
    };

    // Decode standard instructions (0x00-0xFF, excluding 0xCB)
    switch (opcode)
    {
    // NOP
    case 0x00:
        return std::make_unique<NOP>();

    // 16-bit loads: LD rr,nn
    case 0x01:
        return std::make_unique<LD_RR_NN>(LD_RR_NN::RegisterPair::BC, makeWord(operand1, operand2));
    case 0x11:
        return std::make_unique<LD_RR_NN>(LD_RR_NN::RegisterPair::DE, makeWord(operand1, operand2));
    case 0x21:
        return std::make_unique<LD_RR_NN>(LD_RR_NN::RegisterPair::HL, makeWord(operand1, operand2));
    case 0x31:
        return std::make_unique<LD_RR_NN>(LD_RR_NN::RegisterPair::SP, makeWord(operand1, operand2));

    // LD (BC/DE),A
    case 0x02:
        return std::make_unique<LD_BC_A>();
    case 0x12:
        return std::make_unique<LD_DE_A>();

    // INC rr
    case 0x03:
        return std::make_unique<INC_RR>(INC_RR::RegisterPair::BC);
    case 0x13:
        return std::make_unique<INC_RR>(INC_RR::RegisterPair::DE);
    case 0x23:
        return std::make_unique<INC_RR>(INC_RR::RegisterPair::HL);
    case 0x33:
        return std::make_unique<INC_RR>(INC_RR::RegisterPair::SP);

    // INC r
    case 0x04:
        return std::make_unique<INC_R>(GBRegister::B);
    case 0x0C:
        return std::make_unique<INC_R>(GBRegister::C);
    case 0x14:
        return std::make_unique<INC_R>(GBRegister::D);
    case 0x1C:
        return std::make_unique<INC_R>(GBRegister::E);
    case 0x24:
        return std::make_unique<INC_R>(GBRegister::H);
    case 0x2C:
        return std::make_unique<INC_R>(GBRegister::L);
    case 0x34:
        return std::make_unique<INC_HL>();
    case 0x3C:
        return std::make_unique<INC_R>(GBRegister::A);

    // DEC r
    case 0x05:
        return std::make_unique<DEC_R>(GBRegister::B);
    case 0x0D:
        return std::make_unique<DEC_R>(GBRegister::C);
    case 0x15:
        return std::make_unique<DEC_R>(GBRegister::D);
    case 0x1D:
        return std::make_unique<DEC_R>(GBRegister::E);
    case 0x25:
        return std::make_unique<DEC_R>(GBRegister::H);
    case 0x2D:
        return std::make_unique<DEC_R>(GBRegister::L);
    case 0x35:
        return std::make_unique<DEC_HL>();
    case 0x3D:
        return std::make_unique<DEC_R>(GBRegister::A);

    // LD r,n
    case 0x06:
        return std::make_unique<LD_R_N>(GBRegister::B, operand1);
    case 0x0E:
        return std::make_unique<LD_R_N>(GBRegister::C, operand1);
    case 0x16:
        return std::make_unique<LD_R_N>(GBRegister::D, operand1);
    case 0x1E:
        return std::make_unique<LD_R_N>(GBRegister::E, operand1);
    case 0x26:
        return std::make_unique<LD_R_N>(GBRegister::H, operand1);
    case 0x2E:
        return std::make_unique<LD_R_N>(GBRegister::L, operand1);
    case 0x36:
        return std::make_unique<LD_HL_N>(operand1);
    case 0x3E:
        return std::make_unique<LD_R_N>(GBRegister::A, operand1);

    // Rotate A instructions (non-prefixed, single byte)
    case 0x07:          // RLCA
        return std::make_unique<RLCA>();
    case 0x0F:          // RRCA
        return std::make_unique<RRCA>();
    case 0x17:          // RLA
        return std::make_unique<RLA>();
    case 0x1F:          // RRA
        return std::make_unique<RRA>();

    // JR e / JR cc,e
    case 0x18:
        return std::make_unique<JR_E>(static_cast<int8_t>(operand1));
    case 0x20:
        return std::make_unique<JR_CC_E>(GBCondition::NZ, static_cast<int8_t>(operand1));
    case 0x28:
        return std::make_unique<JR_CC_E>(GBCondition::Z, static_cast<int8_t>(operand1));
    case 0x30:
        return std::make_unique<JR_CC_E>(GBCondition::NC, static_cast<int8_t>(operand1));
    case 0x38:
        return std::make_unique<JR_CC_E>(GBCondition::C, static_cast<int8_t>(operand1));

    // LD A,(BC/DE)
    case 0x0A:
        return std::make_unique<LD_A_BC>();
    case 0x1A:
        return std::make_unique<LD_A_DE>();

    // DEC_RR
    case 0x0B:
        return std::make_unique<DEC_RR>(DEC_RR::RegisterPair::BC);
    case 0x1B:
        return std::make_unique<DEC_RR>(DEC_RR::RegisterPair::DE);
    case 0x2B:
        return std::make_unique<DEC_RR>(DEC_RR::RegisterPair::HL);
    case 0x3B:
        return std::make_unique<DEC_RR>(DEC_RR::RegisterPair::SP);

    // ADD HL,rr
    case 0x09:
        return std::make_unique<ADD_HL_RR>(ADD_HL_RR::RegisterPair::BC);
    case 0x19:
        return std::make_unique<ADD_HL_RR>(ADD_HL_RR::RegisterPair::DE);
    case 0x29:
        return std::make_unique<ADD_HL_RR>(ADD_HL_RR::RegisterPair::HL);
    case 0x39:
        return std::make_unique<ADD_HL_RR>(ADD_HL_RR::RegisterPair::SP);

    // STOP and special instructions
    case 0x10:
        return std::make_unique<STOP>();

    // DAA, CPL, SCF, CCF
    case 0x27:
        return std::make_unique<DAA>();
    case 0x2F:
        return std::make_unique<CPL>();
    case 0x37:
        return std::make_unique<SCF>();
    case 0x3F:
        return std::make_unique<CCF>();

    // LDI/LDD (HL),A and A,(HL)
    case 0x22:
        return std::make_unique<LDI_HL_A>();
    case 0x2A:
        return std::make_unique<LDI_A_HL>();
    case 0x32:
        return std::make_unique<LDD_HL_A>();
    case 0x3A:
        return std::make_unique<LDD_A_HL>();

    // LD r,r' (register to register transfers) - Rows 4-7
    // Row 4: LD B,r'
    case 0x40:
        return std::make_unique<LD_R_R>(GBRegister::B, GBRegister::B);
    case 0x41:
        return std::make_unique<LD_R_R>(GBRegister::B, GBRegister::C);
    case 0x42:
        return std::make_unique<LD_R_R>(GBRegister::B, GBRegister::D);
    case 0x43:
        return std::make_unique<LD_R_R>(GBRegister::B, GBRegister::E);
    case 0x44:
        return std::make_unique<LD_R_R>(GBRegister::B, GBRegister::H);
    case 0x45:
        return std::make_unique<LD_R_R>(GBRegister::B, GBRegister::L);
    case 0x46:
        return std::make_unique<LD_R_HL>(GBRegister::B);
    case 0x47:
        return std::make_unique<LD_R_R>(GBRegister::B, GBRegister::A);

    // Row 4: LD C,r'
    case 0x48:
        return std::make_unique<LD_R_R>(GBRegister::C, GBRegister::B);
    case 0x49:
        return std::make_unique<LD_R_R>(GBRegister::C, GBRegister::C);
    case 0x4A:
        return std::make_unique<LD_R_R>(GBRegister::C, GBRegister::D);
    case 0x4B:
        return std::make_unique<LD_R_R>(GBRegister::C, GBRegister::E);
    case 0x4C:
        return std::make_unique<LD_R_R>(GBRegister::C, GBRegister::H);
    case 0x4D:
        return std::make_unique<LD_R_R>(GBRegister::C, GBRegister::L);
    case 0x4E:
        return std::make_unique<LD_R_HL>(GBRegister::C);
    case 0x4F:
        return std::make_unique<LD_R_R>(GBRegister::C, GBRegister::A);

    // Row 5: LD D,r'
    case 0x50:
        return std::make_unique<LD_R_R>(GBRegister::D, GBRegister::B);
    case 0x51:
        return std::make_unique<LD_R_R>(GBRegister::D, GBRegister::C);
    case 0x52:
        return std::make_unique<LD_R_R>(GBRegister::D, GBRegister::D);
    case 0x53:
        return std::make_unique<LD_R_R>(GBRegister::D, GBRegister::E);
    case 0x54:
        return std::make_unique<LD_R_R>(GBRegister::D, GBRegister::H);
    case 0x55:
        return std::make_unique<LD_R_R>(GBRegister::D, GBRegister::L);
    case 0x56:
        return std::make_unique<LD_R_HL>(GBRegister::D);
    case 0x57:
        return std::make_unique<LD_R_R>(GBRegister::D, GBRegister::A);

    // Row 5: LD E,r'
    case 0x58:
        return std::make_unique<LD_R_R>(GBRegister::E, GBRegister::B);
    case 0x59:
        return std::make_unique<LD_R_R>(GBRegister::E, GBRegister::C);
    case 0x5A:
        return std::make_unique<LD_R_R>(GBRegister::E, GBRegister::D);
    case 0x5B:
        return std::make_unique<LD_R_R>(GBRegister::E, GBRegister::E);
    case 0x5C:
        return std::make_unique<LD_R_R>(GBRegister::E, GBRegister::H);
    case 0x5D:
        return std::make_unique<LD_R_R>(GBRegister::E, GBRegister::L);
    case 0x5E:
        return std::make_unique<LD_R_HL>(GBRegister::E);
    case 0x5F:
        return std::make_unique<LD_R_R>(GBRegister::E, GBRegister::A);

    // Row 6: LD H,r'
    case 0x60:
        return std::make_unique<LD_R_R>(GBRegister::H, GBRegister::B);
    case 0x61:
        return std::make_unique<LD_R_R>(GBRegister::H, GBRegister::C);
    case 0x62:
        return std::make_unique<LD_R_R>(GBRegister::H, GBRegister::D);
    case 0x63:
        return std::make_unique<LD_R_R>(GBRegister::H, GBRegister::E);
    case 0x64:
        return std::make_unique<LD_R_R>(GBRegister::H, GBRegister::H);
    case 0x65:
        return std::make_unique<LD_R_R>(GBRegister::H, GBRegister::L);
    case 0x66:
        return std::make_unique<LD_R_HL>(GBRegister::H);
    case 0x67:
        return std::make_unique<LD_R_R>(GBRegister::H, GBRegister::A);

    // Row 6: LD L,r'
    case 0x68:
        return std::make_unique<LD_R_R>(GBRegister::L, GBRegister::B);
    case 0x69:
        return std::make_unique<LD_R_R>(GBRegister::L, GBRegister::C);
    case 0x6A:
        return std::make_unique<LD_R_R>(GBRegister::L, GBRegister::D);
    case 0x6B:
        return std::make_unique<LD_R_R>(GBRegister::L, GBRegister::E);
    case 0x6C:
        return std::make_unique<LD_R_R>(GBRegister::L, GBRegister::H);
    case 0x6D:
        return std::make_unique<LD_R_R>(GBRegister::L, GBRegister::L);
    case 0x6E:
        return std::make_unique<LD_R_HL>(GBRegister::L);
    case 0x6F:
        return std::make_unique<LD_R_R>(GBRegister::L, GBRegister::A);

    // Row 7: LD (HL),r'
    case 0x70:
        return std::make_unique<LD_HL_R>(GBRegister::B);
    case 0x71:
        return std::make_unique<LD_HL_R>(GBRegister::C);
    case 0x72:
        return std::make_unique<LD_HL_R>(GBRegister::D);
    case 0x73:
        return std::make_unique<LD_HL_R>(GBRegister::E);
    case 0x74:
        return std::make_unique<LD_HL_R>(GBRegister::H);
    case 0x75:
        return std::make_unique<LD_HL_R>(GBRegister::L);
    case 0x76:
        return std::make_unique<HALT>(); // HALT
    case 0x77:
        return std::make_unique<LD_HL_R>(GBRegister::A);

    // Row 7: LD A,r'
    case 0x78:
        return std::make_unique<LD_R_R>(GBRegister::A, GBRegister::B);
    case 0x79:
        return std::make_unique<LD_R_R>(GBRegister::A, GBRegister::C);
    case 0x7A:
        return std::make_unique<LD_R_R>(GBRegister::A, GBRegister::D);
    case 0x7B:
        return std::make_unique<LD_R_R>(GBRegister::A, GBRegister::E);
    case 0x7C:
        return std::make_unique<LD_R_R>(GBRegister::A, GBRegister::H);
    case 0x7D:
        return std::make_unique<LD_R_R>(GBRegister::A, GBRegister::L);
    case 0x7E:
        return std::make_unique<LD_R_HL>(GBRegister::A);
    case 0x7F:
        return std::make_unique<LD_R_R>(GBRegister::A, GBRegister::A);

    // ADD A,r
    case 0x80:
        return std::make_unique<ADD_A_R>(GBRegister::B);
    case 0x81:
        return std::make_unique<ADD_A_R>(GBRegister::C);
    case 0x82:
        return std::make_unique<ADD_A_R>(GBRegister::D);
    case 0x83:
        return std::make_unique<ADD_A_R>(GBRegister::E);
    case 0x84:
        return std::make_unique<ADD_A_R>(GBRegister::H);
    case 0x85:
        return std::make_unique<ADD_A_R>(GBRegister::L);
    case 0x86:
        return std::make_unique<ADD_A_HL>();
    case 0x87:
        return std::make_unique<ADD_A_R>(GBRegister::A);

    // ADC A,r
    case 0x88:
        return std::make_unique<ADC_A_R>(GBRegister::B);
    case 0x89:
        return std::make_unique<ADC_A_R>(GBRegister::C);
    case 0x8A:
        return std::make_unique<ADC_A_R>(GBRegister::D);
    case 0x8B:
        return std::make_unique<ADC_A_R>(GBRegister::E);
    case 0x8C:
        return std::make_unique<ADC_A_R>(GBRegister::H);
    case 0x8D:
        return std::make_unique<ADC_A_R>(GBRegister::L);
    case 0x8E:
        return std::make_unique<ADC_A_HL>();
    case 0x8F:
        return std::make_unique<ADC_A_R>(GBRegister::A);

    // SUB A,r
    case 0x90:
        return std::make_unique<SUB_A_R>(GBRegister::B);
    case 0x91:
        return std::make_unique<SUB_A_R>(GBRegister::C);
    case 0x92:
        return std::make_unique<SUB_A_R>(GBRegister::D);
    case 0x93:
        return std::make_unique<SUB_A_R>(GBRegister::E);
    case 0x94:
        return std::make_unique<SUB_A_R>(GBRegister::H);
    case 0x95:
        return std::make_unique<SUB_A_R>(GBRegister::L);
    case 0x96:
        return std::make_unique<SUB_A_HL>();
    case 0x97:
        return std::make_unique<SUB_A_R>(GBRegister::A);

    // SBC A,r
    case 0x98:
        return std::make_unique<SBC_A_R>(GBRegister::B);
    case 0x99:
        return std::make_unique<SBC_A_R>(GBRegister::C);
    case 0x9A:
        return std::make_unique<SBC_A_R>(GBRegister::D);
    case 0x9B:
        return std::make_unique<SBC_A_R>(GBRegister::E);
    case 0x9C:
        return std::make_unique<SBC_A_R>(GBRegister::H);
    case 0x9D:
        return std::make_unique<SBC_A_R>(GBRegister::L);
    case 0x9E:
        return std::make_unique<SBC_A_HL>();
    case 0x9F:
        return std::make_unique<SBC_A_R>(GBRegister::A);

    // AND A,r
    case 0xA0:
        return std::make_unique<AND_A_R>(GBRegister::B);
    case 0xA1:
        return std::make_unique<AND_A_R>(GBRegister::C);
    case 0xA2:
        return std::make_unique<AND_A_R>(GBRegister::D);
    case 0xA3:
        return std::make_unique<AND_A_R>(GBRegister::E);
    case 0xA4:
        return std::make_unique<AND_A_R>(GBRegister::H);
    case 0xA5:
        return std::make_unique<AND_A_R>(GBRegister::L);
    case 0xA6:
        return std::make_unique<AND_A_HL>();
    case 0xA7:
        return std::make_unique<AND_A_R>(GBRegister::A);

    // XOR A,r
    case 0xA8:
        return std::make_unique<XOR_A_R>(GBRegister::B);
    case 0xA9:
        return std::make_unique<XOR_A_R>(GBRegister::C);
    case 0xAA:
        return std::make_unique<XOR_A_R>(GBRegister::D);
    case 0xAB:
        return std::make_unique<XOR_A_R>(GBRegister::E);
    case 0xAC:
        return std::make_unique<XOR_A_R>(GBRegister::H);
    case 0xAD:
        return std::make_unique<XOR_A_R>(GBRegister::L);
    case 0xAE:
        return std::make_unique<XOR_A_HL>();
    case 0xAF:
        return std::make_unique<XOR_A_R>(GBRegister::A);

    // OR A,r
    case 0xB0:
        return std::make_unique<OR_A_R>(GBRegister::B);
    case 0xB1:
        return std::make_unique<OR_A_R>(GBRegister::C);
    case 0xB2:
        return std::make_unique<OR_A_R>(GBRegister::D);
    case 0xB3:
        return std::make_unique<OR_A_R>(GBRegister::E);
    case 0xB4:
        return std::make_unique<OR_A_R>(GBRegister::H);
    case 0xB5:
        return std::make_unique<OR_A_R>(GBRegister::L);
    case 0xB6:
        return std::make_unique<OR_A_HL>();
    case 0xB7:
        return std::make_unique<OR_A_R>(GBRegister::A);

    // CP A,r
    case 0xB8:
        return std::make_unique<CP_A_R>(GBRegister::B);
    case 0xB9:
        return std::make_unique<CP_A_R>(GBRegister::C);
    case 0xBA:
        return std::make_unique<CP_A_R>(GBRegister::D);
    case 0xBB:
        return std::make_unique<CP_A_R>(GBRegister::E);
    case 0xBC:
        return std::make_unique<CP_A_R>(GBRegister::H);
    case 0xBD:
        return std::make_unique<CP_A_R>(GBRegister::L);
    case 0xBE:
        return std::make_unique<CP_A_HL>();
    case 0xBF:
        return std::make_unique<CP_A_R>(GBRegister::A);

    // RET cc
    case 0xC0:
        return std::make_unique<RET_CC>(GBCondition::NZ);
    case 0xC8:
        return std::make_unique<RET_CC>(GBCondition::Z);
    case 0xD0:
        return std::make_unique<RET_CC>(GBCondition::NC);
    case 0xD8:
        return std::make_unique<RET_CC>(GBCondition::C);

    // POP rr
    case 0xC1:
        return std::make_unique<POP_RR>(POP_RR::RegisterPair::BC);
    case 0xD1:
        return std::make_unique<POP_RR>(POP_RR::RegisterPair::DE);
    case 0xE1:
        return std::make_unique<POP_RR>(POP_RR::RegisterPair::HL);
    case 0xF1:
        return std::make_unique<POP_RR>(POP_RR::RegisterPair::AF);

    // JP cc,nn
    case 0xC2:
        return std::make_unique<JP_CC_NN>(GBCondition::NZ, makeWord(operand1, operand2));
    case 0xCA:
        return std::make_unique<JP_CC_NN>(GBCondition::Z, makeWord(operand1, operand2));
    case 0xD2:
        return std::make_unique<JP_CC_NN>(GBCondition::NC, makeWord(operand1, operand2));
    case 0xDA:
        return std::make_unique<JP_CC_NN>(GBCondition::C, makeWord(operand1, operand2));

    // JP nn
    case 0xC3:
        return std::make_unique<JP_NN>(makeWord(operand1, operand2));

    // CALL cc,nn
    case 0xC4:
        return std::make_unique<CALL_CC_NN>(GBCondition::NZ, makeWord(operand1, operand2));
    case 0xCC:
        return std::make_unique<CALL_CC_NN>(GBCondition::Z, makeWord(operand1, operand2));
    case 0xD4:
        return std::make_unique<CALL_CC_NN>(GBCondition::NC, makeWord(operand1, operand2));
    case 0xDC:
        return std::make_unique<CALL_CC_NN>(GBCondition::C, makeWord(operand1, operand2));

    // PUSH rr
    case 0xC5:
        return std::make_unique<PUSH_RR>(PUSH_RR::RegisterPair::BC);
    case 0xD5:
        return std::make_unique<PUSH_RR>(PUSH_RR::RegisterPair::DE);
    case 0xE5:
        return std::make_unique<PUSH_RR>(PUSH_RR::RegisterPair::HL);
    case 0xF5:
        return std::make_unique<PUSH_RR>(PUSH_RR::RegisterPair::AF);

    // Arithmetic immediate operations
    case 0xC6:
        return std::make_unique<ADD_A_N>(operand1);
    case 0xCE:
        return std::make_unique<ADC_A_N>(operand1);
    case 0xD6:
        return std::make_unique<SUB_A_N>(operand1);
    case 0xDE:
        return std::make_unique<SBC_A_N>(operand1);
    case 0xE6:
        return std::make_unique<AND_A_N>(operand1);
    case 0xEE:
        return std::make_unique<XOR_A_N>(operand1);
    case 0xF6:
        return std::make_unique<OR_A_N>(operand1);
    case 0xFE:
        return std::make_unique<CP_A_N>(operand1);

    // RST vectors
    case 0xC7:
        return std::make_unique<RST>(0x00);
    case 0xCF:
        return std::make_unique<RST>(0x08);
    case 0xD7:
        return std::make_unique<RST>(0x10);
    case 0xDF:
        return std::make_unique<RST>(0x18);
    case 0xE7:
        return std::make_unique<RST>(0x20);
    case 0xEF:
        return std::make_unique<RST>(0x28);
    case 0xF7:
        return std::make_unique<RST>(0x30);
    case 0xFF:
        return std::make_unique<RST>(0x38);

    // RET
    case 0xC9:
        return std::make_unique<RET>();

    // CALL nn
    case 0xCD:
        return std::make_unique<CALL_NN>(makeWord(operand1, operand2));

    // RETI
    case 0xD9:
        return std::make_unique<RETI>();

    // JP HL
    case 0xE9:
        return std::make_unique<JP_HL>();

    // LD (nn),SP
    case 0x08:
        return std::make_unique<LD_NN_SP>(makeWord(operand1, operand2));

    // LD SP,HL
    case 0xF9:
        return std::make_unique<LD_SP_HL>();

    // LD A,(nn) and LD (nn),A
    case 0xFA:
        return std::make_unique<LD_A_NN>(makeWord(operand1, operand2));
    case 0xEA:
        return std::make_unique<LD_NN_A>(makeWord(operand1, operand2));

    // LDH operations (high memory I/O)
    case 0xE0:
        return std::make_unique<LDH_N_A>(operand1);
    case 0xF0:
        return std::make_unique<LDH_A_N>(operand1);
    case 0xE2:
        return std::make_unique<LDH_C_A>();
    case 0xF2:
        return std::make_unique<LDH_A_C>();

    // DI / EI (interrupt control)
    case 0xF3:
        return std::make_unique<DI>();
    case 0xFB:
        return std::make_unique<EI>();

    // ADD SP,e and LD HL,SP+e
    case 0xE8:
        return std::make_unique<ADD_SP_E>(static_cast<int8_t>(operand1));
    case 0xF8:
        return std::make_unique<LD_HL_SP_E>(static_cast<int8_t>(operand1));

    // Invalid/undefined opcodes
    default:
        return nullptr;
    }
}

bool GBInstructionFactory::isCBPrefixed(uint8_t opcode)
{
    return opcode == 0xCB;
}
std::unique_ptr<GBInstruction> GBInstructionFactory::createCBInstruction(uint8_t cb_opcode)
{
    // CB instruction format: GGRRROOO where GG=group, RRR=reg, OOO=operation
    // Group 0 (0x00-0x3F): Rotate and Shift
    // Group 1 (0x40-0x7F): BIT
    // Group 2 (0x80-0xBF): SET
    // Group 3 (0xC0-0xFF): RES

    uint8_t register_bits = cb_opcode & 0x07;    // Bits 0-2
    uint8_t operation = (cb_opcode >> 3) & 0x07; // Bits 3-5
    uint8_t group = (cb_opcode >> 6) & 0x03;     // Bits 6-7

    // Convert register bits to GBRegister enum
    auto getReg = [](uint8_t bits) -> GBRegister
    {
        switch (bits)
        {
        case 0:
            return GBRegister::B;
        case 1:
            return GBRegister::C;
        case 2:
            return GBRegister::D;
        case 3:
            return GBRegister::E;
        case 4:
            return GBRegister::H;
        case 5:
            return GBRegister::L;
        case 6:
            return GBRegister::A; // Will be handled as (HL)
        case 7:
            return GBRegister::A; // Will be handled as (HL)
        default:
            return GBRegister::A;
        }
    };

    bool is_hl = (register_bits == 6);

    // Group 0: Rotate and Shift (0x00-0x3F)
    if (group == 0)
    {
        if (is_hl)
        {
            switch (operation)
            {
            case 0:
                return std::make_unique<RLC_HL>();
            case 1:
                return std::make_unique<RRC_HL>();
            case 2:
                return std::make_unique<RL_HL>();
            case 3:
                return std::make_unique<RR_HL>();
            case 4:
                return std::make_unique<SLA_HL>();
            case 5:
                return std::make_unique<SRA_HL>();
            case 6:
                return std::make_unique<SRL_HL>(); // SRL is operation 6
            case 7:
                return std::make_unique<SWAP_HL>(); // SWAP is operation 7
            default:
                return nullptr;
            }
        }
        else
        {
            GBRegister reg = getReg(register_bits);
            switch (operation)
            {
            case 0:
                return std::make_unique<RLC_R>(reg);
            case 1:
                return std::make_unique<RRC_R>(reg);
            case 2:
                return std::make_unique<RL_R>(reg);
            case 3:
                return std::make_unique<RR_R>(reg);
            case 4:
                return std::make_unique<SLA_R>(reg);
            case 5:
                return std::make_unique<SRA_R>(reg);
            case 6:
                return std::make_unique<SRL_R>(reg); // SRL is operation 6
            case 7:
                return std::make_unique<SWAP_R>(reg); // SWAP is operation 7
            default:
                return nullptr;
            }
        }
    }

    // Group 1: BIT n,r (0x40-0x7F)
    if (group == 1)
    {
        if (is_hl)
        {
            return std::make_unique<BIT_HL>(operation);
        }
        else
        {
            return std::make_unique<BIT_R>(operation, getReg(register_bits));
        }
    }

    // Group 2: RES n,r (0x80-0xBF)
    if (group == 2)
    {
        if (is_hl)
        {
            return std::make_unique<RES_HL>(operation);
        }
        else
        {
            return std::make_unique<RES_R>(operation, getReg(register_bits));
        }
    }

    // Group 3: SET n,r (0xC0-0xFF)
    if (group == 3)
    {
        if (is_hl)
        {
            return std::make_unique<SET_HL>(operation);
        }
        else
        {
            return std::make_unique<SET_R>(operation, getReg(register_bits));
        }
    }

    return nullptr;
}