/**
 * @file JInstruction.hpp
 * @brief RISC-V J-type instruction implementation
 *
 * J-type instructions are responsible for unconditional jumps with large offsets.
 * They encode a 20-bit immediate value used as a PC-relative jump offset and a
 * destination register to store the return address (PC+4). The J-type format is
 * primarily used for the JAL (Jump And Link) instruction, which implements function
 * calls and long-range unconditional branches in RISC-V architecture.
 *
 * Instruction format:
 * - imm[20|10:1|11|19:12] (20 bits): Signed offset in multiples of 2 bytes
 * - rd (5 bits): Destination register for return address
 * - opcode (7 bits): Operation code (0x6F for JAL)
 *
 * Bit layout (32 bits):
 * 31    30-21  20    19-12   11-7   6-0
 * +-----+------+-----+-------+------+-------+
 * |imm  | imm  | imm | imm   |  rd  |opcode |
 * |[20] |[10:1]|[11] |[19:12]|      |       |
 * +-----+------+-----+-------+------+-------+
 *   1     10     1      8       5       7
 */
#ifndef JINSTRUCTION_HPP
#define JINSTRUCTION_HPP

#include <cstdint>

class Machine;

// RISC-V J-type instruction enums
enum class JOpcode : uint8_t
{
    JAL = 0x6F // Jump And Link
};

/**
 * @brief Class representing a RISC-V J-type instruction.
 *
 */
class JInstruction
{
public:
    JInstruction();
    JInstruction(uint32_t instr_word);
    ~JInstruction() = default;

    // Delete copy operations
    JInstruction(const JInstruction &) = delete;
    JInstruction &operator=(const JInstruction &) = delete;

    // Move operations
    JInstruction(JInstruction &&) noexcept = default;
    JInstruction &operator=(JInstruction &&) noexcept = default;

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

#endif // JINSTRUCTION_HPP
