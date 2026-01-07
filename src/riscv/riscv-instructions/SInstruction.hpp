/**
 * @file SInstruction.hpp
 * @brief RISC-V S-type instruction implementation
 *
 * S-type instructions are responsible for store operations to memory.
 * They encode a 12-bit immediate value used to calculate the memory
 * address by adding it to the value in a base register. The S-type format
 * is utilized for instructions such as SB (Store Byte), SH (Store Halfword),
 * and SW (Store Word).
 *
 * Instruction format:
 * - imm[11:5|4:0] (12 bits): Signed immediate value
 * - rs2 (5 bits): Source register 2 (data to store)
 * - rs1 (5 bits): Base register 1 (address base)
 * - funct3 (3 bits): Function code
 * - opcode (7 bits): Operation code (0x23 for store instructions)
 *
 * Bit layout (32 bits):
 * 31        25 24    20 19    15 14  12 11     7 6        0
 * +-----------+--------+--------+------+--------+---------+
 * |  imm[11:5]|  rs2   |  rs1   |funct3|imm[4:0]| opcode  |
 * +-----------+--------+--------+------+--------+---------+
 *      7          5        5        3       5         7
 */
#ifndef SINSTRUCTION_HPP
#define SINSTRUCTION_HPP

#include <cstdint>

class Machine;

class SInstruction
{
public:
    SInstruction();
    SInstruction(uint32_t instr_word);
    ~SInstruction() = default;

    // Delete copy constructor and copy assignment
    SInstruction(const SInstruction &) = delete;
    SInstruction &operator=(const SInstruction &) = delete;

    // Define move constructor and move assignment
    SInstruction(SInstruction &&) noexcept = default;
    SInstruction &operator=(SInstruction &&) noexcept = default;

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

#endif // SINSTRUCTION_HPP
