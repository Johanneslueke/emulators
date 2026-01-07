/**
 * @file RInstruction.hpp
 * @brief RISC-V R-type instruction implementation
 *
 * R-type instructions are responsible for register-register arithmetic
 * and logical operations. They utilize two source registers and one
 * destination register. The R-type format is used for instructions such
 * as ADD (Add), SUB (Subtract), SLL (Shift Left Logical), SLT
 * (Set Less Than), SLTU (Set Less Than Unsigned), XOR (Exclusive OR),
 * SRL (Shift Right Logical), SRA (Shift Right Arithmetic), OR (Logical OR),
 * and AND (Logical AND).
 *
 * Instruction format:
 * - funct7 (7 bits): Function code
 * - rs2 (5 bits): Source register 2
 * - rs1 (5 bits): Source register 1
 * - funct3 (3 bits): Function code
 * - rd (5 bits): Destination register
 * - opcode (7 bits): Operation code (0x33 for R-type instructions)
 *
 * Bit layout (32 bits):
 * 31        25 24    20 19    15 14  12 11     7 6           0
 * +-----------+--------+--------+------+--------+-------------+
 * |  funct7   |  rs2   |  rs1   |funct3|   rd   |   opcode    |
 * +-----------+--------+--------+------+--------+-------------+
 *      7          5        5        3       5          7
 */
#ifndef RINSTRUCTION_HPP
#define RINSTRUCTION_HPP

#include <cstdint>

class Machine;

// RISC-V R-type instruction enums
enum class ROpcode : uint8_t
{
    OP = 0x33
};

enum class Funct3 : uint8_t
{
    ADD_SUB = 0x0,
    SLL = 0x1,
    SLT = 0x2,
    SLTU = 0x3,
    XOR = 0x4,
    SRL_SRA = 0x5,
    OR = 0x6,
    AND = 0x7
};

enum class Funct7 : uint8_t
{
    ADD_SRL = 0x00,
    SUB_SRA = 0x20
};

class RInstruction
{
public:
    RInstruction();
    RInstruction(uint32_t instr_word);
    ~RInstruction() = default;

    // Delete copy constructor and copy assignment
    RInstruction(const RInstruction &) = delete;
    RInstruction &operator=(const RInstruction &) = delete;

    // Define move constructor and move assignment
    RInstruction(RInstruction &&) noexcept = default;
    RInstruction &operator=(RInstruction &&) noexcept = default;

    void execute(Machine &machine) const;

    // Getters for testing
    uint8_t getOpcode() const;
    uint8_t getRd() const;
    uint8_t getRs1() const;
    uint8_t getRs2() const;
    uint8_t getFunct3() const;
    uint8_t getFunct7() const;

private:
    uint8_t opcode;
    uint8_t rd;
    uint8_t rs1;
    uint8_t rs2;
    uint8_t funct3;
    uint8_t funct7;
};

#endif // RINSTRUCTION_HPP
