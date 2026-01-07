/**
 * @file UInstruction.hpp
 * @brief RISC-V U-type instruction implementation
 *
 * U-type instructions are responsible for loading upper immediate values
 * into registers and performing PC-relative address calculations. They
 * encode a 20-bit immediate value that is used to set the upper 20 bits
 * of a register or to compute addresses relative to the program counter (PC).
 * The U-type format is utilized for instructions such as LUI (Load Upper Immediate)
 * and AUIPC (Add Upper Immediate to PC).
 *
 * Instruction format:
 * - imm[31:12] (20 bits): Immediate value (upper 20 bits)
 * - rd (5 bits): Destination register
 * - opcode (7 bits): Operation code (0x37 for LUI, 0x17 for AUIPC)
 *
 * Bit layout (32 bits):
 * 31            12 11     7 6        0
 * +---------------+--------+---------+
 * |   imm[31:12]  |   rd   | opcode  |
 * +---------------+--------+---------+
 *        20          5        7
 */

#ifndef UINSTRUCTION_HPP
#define UINSTRUCTION_HPP

#include <cstdint>

class Machine;

// RISC-V U-type instruction enums
enum class UOpcode : uint8_t
{
    LUI = 0x37,  // Load Upper Immediate
    AUIPC = 0x17 // Add Upper Immediate to PC
};

class UInstruction
{
public:
    UInstruction();
    UInstruction(uint32_t instr_word);
    ~UInstruction() = default;

    // Delete copy operations
    UInstruction(const UInstruction &) = delete;
    UInstruction &operator=(const UInstruction &) = delete;

    // Move operations
    UInstruction(UInstruction &&) noexcept = default;
    UInstruction &operator=(UInstruction &&) noexcept = default;

    void execute(Machine &machine) const;

    // Getters for testing
    uint8_t getOpcode() const;
    uint8_t getRd() const;
    int32_t getImm() const;

private:
    uint8_t opcode;
    uint8_t rd;
    int32_t imm;
};

#endif // UINSTRUCTION_HPP
