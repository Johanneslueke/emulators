/**
 * @file BInstruction.hpp
 * @brief RISC-V B-type instruction implementation
 *
 * B-type instructions are responsible for conditional branches based on
 * comparisons between two registers. They encode a 12-bit immediate value
 * used as a PC-relative branch offset. The B-type format is utilized for
 * instructions such as BEQ (Branch if Equal), BNE (Branch if Not Equal),
 * BLT (Branch if Less Than), BGE (Branch if Greater or Equal), BLTU
 * (Branch if Less Than Unsigned), and BGEU (Branch if Greater or Equal Unsigned).
 *
 *
 * Instruction format:
 * - imm[12|10:5|4:1|11] (12 bits): Signed offset in multiples of 2 bytes
 * - rs1 (5 bits): Source register 1
 * - rs2 (5 bits): Source register 2
 * - funct3 (3 bits): Function code
 * - opcode (7 bits): Operation code (0x63 for branch instructions)
 *
 *
 * Bit layout:
 * 31                                                              0
 * +-------+---------+-----+-----+--------+-----------+-----------+
 * |imm[12]|imm[10:5]| rs2 | rs1 | funct3 |imm[4:1|11]|  opcode   |
 * +-------+---------+-----+-----+--------+-----------+-----------+
 *    1        6       5     5       3          5           7
 *
 */

#ifndef BINSTRUCTION_HPP
#define BINSTRUCTION_HPP

#include <cstdint>

class Machine;

// RISC-V B-type instruction enums
enum class BOpcode : uint8_t
{
    BRANCH = 0x63 // Branch instructions
};

enum class BFunct3 : uint8_t
{
    BEQ = 0x0,  // Branch if Equal
    BNE = 0x1,  // Branch if Not Equal
    BLT = 0x4,  // Branch if Less Than (signed)
    BGE = 0x5,  // Branch if Greater or Equal (signed)
    BLTU = 0x6, // Branch if Less Than (unsigned)
    BGEU = 0x7  // Branch if Greater or Equal (unsigned)
};

class BInstruction
{
public:
    BInstruction();
    BInstruction(uint32_t instr_word);
    ~BInstruction() = default;

    // Delete copy constructor and copy assignment
    BInstruction(const BInstruction &) = delete;
    BInstruction &operator=(const BInstruction &) = delete;

    // Define move constructor and move assignment
    BInstruction(BInstruction &&) noexcept = default;
    BInstruction &operator=(BInstruction &&) noexcept = default;

    void execute(Machine &machine) const;

    // Getters for testing
    uint8_t getOpcode() const;
    uint8_t getRs1() const;
    uint8_t getRs2() const;
    uint8_t getFunct3() const;
    int32_t getImm() const;

private:
    uint8_t opcode;
    uint8_t rs1;
    uint8_t rs2;
    uint8_t funct3;
    int32_t imm;
};

#endif // BINSTRUCTION_HPP
