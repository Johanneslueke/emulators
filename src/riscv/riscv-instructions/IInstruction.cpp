#include "IInstruction.hpp"
#include "../vm.hpp"
#include <cassert>

#ifdef DEBUG_TRACE
#include <iostream>
#endif

IInstruction::IInstruction()
    : opcode(0), rd(0), rs1(0), funct3(0), imm(0) {}

IInstruction::IInstruction(uint32_t instr_word)
{
    opcode = instr_word & 0x7F;
    rd = (instr_word >> 7) & 0x1F;
    funct3 = (instr_word >> 12) & 0x07;
    rs1 = (instr_word >> 15) & 0x1F;
    imm = static_cast<int32_t>(instr_word) >> 20;
}

void IInstruction::execute(Machine &machine) const
{
    // I-type instructions: immediate operations
    uint32_t rs1_val = machine.readRegister(rs1);
    uint32_t result = 0;

    constexpr uint32_t SHIFT_MASK = 0x1F;
    constexpr uint32_t SRAI_BIT = 0x400; // Bit 10 of immediate for SRAI

    switch (static_cast<IOpcode>(opcode))
    {
    case IOpcode::OP_IMM:
        switch (static_cast<IFunct3>(funct3))
        {
        case IFunct3::ADDI:
            result = rs1_val + imm; // ADDI
            break;

        case IFunct3::SLTI:
            result = (int32_t)rs1_val < imm ? 1 : 0; // SLTI
            break;

        case IFunct3::SLTIU:
            result = rs1_val < (uint32_t)imm ? 1 : 0; // SLTIU
            break;

        case IFunct3::XORI:
            result = rs1_val ^ imm; // XORI
            break;

        case IFunct3::ORI:
            result = rs1_val | imm; // ORI
            break;

        case IFunct3::ANDI:
            result = rs1_val & imm; // ANDI
            break;

        case IFunct3::SLLI:
            result = rs1_val << (imm & SHIFT_MASK); // SLLI
            break;

        case IFunct3::SRLI_SRAI:
            if (imm & SRAI_BIT)
            {
                result = (int32_t)rs1_val >> (imm & SHIFT_MASK); // SRAI
            }
            else
            {
                result = rs1_val >> (imm & SHIFT_MASK); // SRLI
            }
            break;

        default:
            assert(false && "Invalid Funct3 for OP_IMM");
            break;
        }

        // Write result to destination register
        machine.writeRegister(rd, result);

#ifdef DEBUG_TRACE
        std::cout << "I-type (OP_IMM): rd=" << (int)rd << " = " << result << std::endl;
#endif

        // Update PC: move to next instruction
        machine.setPC(machine.getPC() + 4);
        break;

    case IOpcode::LOAD:
    {
        // Load instructions: LB, LH, LW, LBU, LHU
        // Calculate memory address: base (rs1) + offset (imm)
        uint32_t address = rs1_val + imm;
        IFunct3 load_type = static_cast<IFunct3>(funct3);
        uint32_t loaded_value = 0;
#ifdef DEBUG_TRACE
        const char *load_name = "";
#endif

        // Check if address is within memory bounds (memory size is 64KB)
        if (address >= 65536)
        {
#ifdef DEBUG_TRACE
            std::cout << "I-type (LOAD): Memory access out of bounds at address 0x"
                      << std::hex << address << std::dec << std::endl;
#endif
            machine.setPC(machine.getPC() + 4);
            break;
        }

        switch (load_type)
        {
        case IFunct3::LB: // Load Byte (sign-extended)
        {
            int8_t byte = static_cast<int8_t>(machine.readMemoryByte(address));
            loaded_value = static_cast<uint32_t>(static_cast<int32_t>(byte));
#ifdef DEBUG_TRACE
            load_name = "LB";
#endif
            break;
        }
        case IFunct3::LH: // Load Halfword (sign-extended)
        {
            if (address + 1 >= 65536)
            {
#ifdef DEBUG_TRACE
                std::cout << "I-type (LH): Memory access out of bounds" << std::endl;
#endif
                machine.setPC(machine.getPC() + 4);
                break;
            }
            // Little-endian: low byte at low address
            uint16_t halfword = machine.readMemoryByte(address) | (machine.readMemoryByte(address + 1) << 8);
            int16_t signed_halfword = static_cast<int16_t>(halfword);
            loaded_value = static_cast<uint32_t>(static_cast<int32_t>(signed_halfword));
#ifdef DEBUG_TRACE
            load_name = "LH";
#endif
            break;
        }
        case IFunct3::LW: // Load Word
        {
            if (address + 3 >= 65536)
            {
#ifdef DEBUG_TRACE
                std::cout << "I-type (LW): Memory access out of bounds" << std::endl;
#endif
                machine.setPC(machine.getPC() + 4);
                break;
            }
            // Little-endian: low byte at low address
            loaded_value = machine.readMemoryByte(address) |
                           (machine.readMemoryByte(address + 1) << 8) |
                           (machine.readMemoryByte(address + 2) << 16) |
                           (machine.readMemoryByte(address + 3) << 24);
#ifdef DEBUG_TRACE
            load_name = "LW";
#endif
            break;
        }
        case IFunct3::LBU: // Load Byte Unsigned (zero-extended)
        {
            loaded_value = static_cast<uint32_t>(machine.readMemoryByte(address));
#ifdef DEBUG_TRACE
            load_name = "LBU";
#endif
            break;
        }
        case IFunct3::LHU: // Load Halfword Unsigned (zero-extended)
        {
            if (address + 1 >= 65536)
            {
#ifdef DEBUG_TRACE
                std::cout << "I-type (LHU): Memory access out of bounds" << std::endl;
#endif
                machine.setPC(machine.getPC() + 4);
                break;
            }
            // Little-endian: low byte at low address
            loaded_value = machine.readMemoryByte(address) | (machine.readMemoryByte(address + 1) << 8);
#ifdef DEBUG_TRACE
            load_name = "LHU";
#endif
            break;
        }
        default:
#ifdef DEBUG_TRACE
            std::cout << "I-type (LOAD): Unknown funct3=" << (int)funct3 << std::endl;
#endif
            assert(false && "Invalid Funct3 for LOAD");
            machine.setPC(machine.getPC() + 4);
            break;
        }

        // Write loaded value to destination register
        machine.writeRegister(rd, loaded_value);

#ifdef DEBUG_TRACE
        std::cout << "I-type (" << load_name << "): rd=" << (int)rd
                  << " = 0x" << std::hex << loaded_value << std::dec
                  << " from [rs1=" << (int)rs1
                  << " + offset=" << imm
                  << " = 0x" << std::hex << address << std::dec << "]" << std::endl;
#endif

        // Update PC: move to next instruction
        machine.setPC(machine.getPC() + 4);
        break;
    }

    case IOpcode::JALR:
    {
        // JALR: Jump And Link Register
        // Save return address (PC + 4) to rd, then jump to (rs1 + imm) with LSB cleared
        uint32_t return_address = machine.getPC() + 4;
        uint32_t target_address = (rs1_val + imm) & ~1; // Clear LSB

#ifdef DEBUG_TRACE
        std::cout << "I-type (JALR): rd=" << (int)rd
                  << " = 0x" << std::hex << return_address << std::dec
                  << " PC=" << machine.getPC()
                  << " -> 0x" << std::hex << target_address << std::dec << std::endl;
#endif

        // Write return address to destination register
        machine.writeRegister(rd, return_address);

        // Update PC to target address
        machine.setPC(target_address);
        break;
    }

    case IOpcode::SYSTEM:
    {
        // SYSTEM instructions: ECALL, EBREAK, and CSR operations
        IFunct3 system_type = static_cast<IFunct3>(funct3);

        switch (system_type)
        {
        case IFunct3::PRIV:
        {
            // ECALL/EBREAK/MRET/SRET
            // Distinguish by imm field value
            if (imm == 0)
            {
                // ECALL - Environment call
#ifdef DEBUG_TRACE
                std::cout << "I-type (ECALL)" << std::endl;
#endif
                // Trigger environment call exception (cause = 8 + privilege_mode)
                uint32_t cause = 8 + static_cast<uint32_t>(machine.getPrivilegeMode());
                machine.takeTrap(cause, 0);
                return; // PC already updated by takeTrap
            }
            else if (imm == 1)
            {
                // EBREAK - Breakpoint
#ifdef DEBUG_TRACE
                std::cout << "I-type (EBREAK)" << std::endl;
#endif
                // Trigger breakpoint exception (cause = 3)
                machine.takeTrap(3, machine.getPC());
                return; // PC already updated by takeTrap
            }
            else if (imm == 0x302)
            {
                // MRET - Machine return (imm[11:0] = 0x302)
#ifdef DEBUG_TRACE
                std::cout << "I-type (MRET)" << std::endl;
#endif
                machine.returnFromTrap();
                return; // PC already updated by returnFromTrap
            }
            else if (imm == 0x102)
            {
                // SRET - Supervisor return (imm[11:0] = 0x102)
#ifdef DEBUG_TRACE
                std::cout << "I-type (SRET)" << std::endl;
#endif
                // For now, treat SRET same as MRET (simplified)
                machine.returnFromTrap();
                return; // PC already updated by returnFromTrap
            }
            else if (imm == 0x105)
            {
                // WFI - Wait For Interrupt (imm[11:0] = 0x105)
#ifdef DEBUG_TRACE
                std::cout << "I-type (WFI)" << std::endl;
#endif
                // In an emulator, WFI just advances PC and continues
                // A real implementation would stall until an interrupt is pending
                // We simply check for interrupts and continue
                machine.checkAndHandleInterrupts();
                // Continue execution (PC will be incremented at end)
            }
#ifdef DEBUG_TRACE
            else
            {
                std::cout << "I-type (SYSTEM): Unknown PRIV imm=" << imm << std::endl;
            }
#endif
            break;
        }

        case IFunct3::CSRRW:
        {
            // CSRRW: Atomic Read/Write CSR
            // t = CSRs[csr]; CSRs[csr] = rs1; rd = t
            uint16_t csr_addr = static_cast<uint16_t>(imm & 0xFFF);
            uint32_t old_value = machine.readCSR(csr_addr);
            machine.writeCSR(csr_addr, rs1_val);
            machine.writeRegister(rd, old_value);
#ifdef DEBUG_TRACE
            std::cout << "I-type (CSRRW): CSR[0x" << std::hex << csr_addr << "] "
                      << "old=0x" << old_value << " new=0x" << rs1_val << std::dec << std::endl;
#endif
            break;
        }

        case IFunct3::CSRRS:
        {
            // CSRRS: Atomic Read and Set Bits in CSR
            // t = CSRs[csr]; CSRs[csr] = t | rs1; rd = t
            uint16_t csr_addr = static_cast<uint16_t>(imm & 0xFFF);
            uint32_t old_value = machine.setCSRBits(csr_addr, rs1_val);
            machine.writeRegister(rd, old_value);
#ifdef DEBUG_TRACE
            std::cout << "I-type (CSRRS): CSR[0x" << std::hex << csr_addr << "] "
                      << "old=0x" << old_value << " mask=0x" << rs1_val << std::dec << std::endl;
#endif
            break;
        }

        case IFunct3::CSRRC:
        {
            // CSRRC: Atomic Read and Clear Bits in CSR
            // t = CSRs[csr]; CSRs[csr] = t & ~rs1; rd = t
            uint16_t csr_addr = static_cast<uint16_t>(imm & 0xFFF);
            uint32_t old_value = machine.clearCSRBits(csr_addr, rs1_val);
            machine.writeRegister(rd, old_value);
#ifdef DEBUG_TRACE
            std::cout << "I-type (CSRRC): CSR[0x" << std::hex << csr_addr << "] "
                      << "old=0x" << old_value << " mask=0x" << rs1_val << std::dec << std::endl;
#endif
            break;
        }

        case IFunct3::CSRRWI:
        {
            // CSRRWI: Atomic Read/Write CSR Immediate
            // rd = CSRs[csr]; CSRs[csr] = zimm
            uint16_t csr_addr = static_cast<uint16_t>(imm & 0xFFF);
            uint32_t zimm = rs1; // rs1 field is used as 5-bit zero-extended immediate
            uint32_t old_value = machine.readCSR(csr_addr);
            machine.writeCSR(csr_addr, zimm);
            machine.writeRegister(rd, old_value);
#ifdef DEBUG_TRACE
            std::cout << "I-type (CSRRWI): CSR[0x" << std::hex << csr_addr << "] "
                      << "old=0x" << old_value << " new=0x" << zimm << std::dec << std::endl;
#endif
            break;
        }

        case IFunct3::CSRRSI:
        {
            // CSRRSI: Atomic Read and Set Bits in CSR Immediate
            // rd = CSRs[csr]; CSRs[csr] = CSRs[csr] | zimm
            uint16_t csr_addr = static_cast<uint16_t>(imm & 0xFFF);
            uint32_t zimm = rs1; // rs1 field is used as 5-bit zero-extended immediate
            uint32_t old_value = machine.setCSRBits(csr_addr, zimm);
            machine.writeRegister(rd, old_value);
#ifdef DEBUG_TRACE
            std::cout << "I-type (CSRRSI): CSR[0x" << std::hex << csr_addr << "] "
                      << "old=0x" << old_value << " mask=0x" << zimm << std::dec << std::endl;
#endif
            break;
        }

        case IFunct3::CSRRCI:
        {
            // CSRRCI: Atomic Read and Clear Bits in CSR Immediate
            // rd = CSRs[csr]; CSRs[csr] = CSRs[csr] & ~zimm
            uint16_t csr_addr = static_cast<uint16_t>(imm & 0xFFF);
            uint32_t zimm = rs1; // rs1 field is used as 5-bit zero-extended immediate
            uint32_t old_value = machine.clearCSRBits(csr_addr, zimm);
            machine.writeRegister(rd, old_value);
#ifdef DEBUG_TRACE
            std::cout << "I-type (CSRRCI): CSR[0x" << std::hex << csr_addr << "] "
                      << "old=0x" << old_value << " mask=0x" << zimm << std::dec << std::endl;
#endif
            break;
        }

        default:
#ifdef DEBUG_TRACE
            std::cout << "I-type (SYSTEM): Unknown funct3=" << (int)funct3 << std::endl;
#endif
            break;
        }

        // Update PC: move to next instruction
        machine.setPC(machine.getPC() + 4);
        break;
    }

    default:
#ifdef DEBUG_TRACE
        std::cout << "I-type: Unknown opcode=" << (int)opcode << std::endl;
#endif
        assert(false && "Invalid opcode for I-type instruction");
        // Update PC: move to next instruction even for unknown opcodes
        machine.setPC(machine.getPC() + 4);
        break;
    }
}

uint8_t IInstruction::getOpcode() const { return opcode; }
uint8_t IInstruction::getRd() const { return rd; }
uint8_t IInstruction::getRs1() const { return rs1; }
uint8_t IInstruction::getFunct3() const { return funct3; }
int32_t IInstruction::getImm() const { return imm; }
