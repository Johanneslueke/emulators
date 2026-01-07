/**
 * @file IInstruction.hpp
 * @brief RISC-V I-type instruction implementation
 *
 * I-type instructions are responsible for immediate operations, loads,
 * jumps, and system calls. They encode a 12-bit immediate value used in
 * various arithmetic and logical operations, as well as memory load
 * addresses and jump offsets. The I-type format is utilized for
 * instructions such as ADDI (Add Immediate), LOAD (Load from Memory),
 * JALR (Jump And Link Register), and SYSTEM calls (ECALL, EBREAK).
 */
#ifndef IINSTRUCTION_HPP
#define IINSTRUCTION_HPP

#include <cstdint>

class Machine;

// RISC-V I-type instruction enums
enum class IOpcode : uint8_t
{
    OP_IMM = 0x13, // Immediate arithmetic operations
    LOAD = 0x03,   // Load operations
    JALR = 0x67,   // Jump and link register
    SYSTEM = 0x73  // System operations (ECALL, EBREAK)
};

enum class IFunct3 : uint8_t
{
    // OP_IMM operations
    ADDI = 0x0,
    SLTI = 0x2,
    SLTIU = 0x3,
    XORI = 0x4,
    ORI = 0x6,
    ANDI = 0x7,
    SLLI = 0x1,
    SRLI_SRAI = 0x5,

    // LOAD operations
    LB = 0x0,
    LH = 0x1,
    LW = 0x2,
    LBU = 0x4,
    LHU = 0x5,

    // JALR operation
    JALR_F3 = 0x0,

    // SYSTEM operations
    PRIV = 0x0,
    CSRRW = 0x1,
    CSRRS = 0x2,
    CSRRC = 0x3,
    CSRRWI = 0x5,
    CSRRSI = 0x6,
    CSRRCI = 0x7
};

/**
 * @brief Class representing a RISC-V I-type instruction.
 *
 * Instruction format:
 * - imm[11:0] (12 bits): Signed immediate value
 * - rs1 (5 bits): Source register 1
 * - funct3 (3 bits): Function code
 * - rd (5 bits): Destination register
 * - opcode (7 bits): Operation code
 *
 * Bit layout (32 bits):
 * 31                    20 19    15 14   12 11     7 6      0
 * +-----------------------+---------+--------+--------+---------+
 * |      imm[11:0]        |   rs1   | funct3 |   rd   | opcode  |
 * +-----------------------+---------+--------+--------+---------+
 *          12                 5         3        5         7
 */
class IInstruction
{
public:
    IInstruction();
    IInstruction(uint32_t instr_word);
    ~IInstruction() = default;

    // Delete copy constructor and copy assignment
    IInstruction(const IInstruction &) = delete;
    IInstruction &operator=(const IInstruction &) = delete;

    // Define move constructor and move assignment
    IInstruction(IInstruction &&) noexcept = default;
    IInstruction &operator=(IInstruction &&) noexcept = default;

    void execute(Machine &machine) const;

    // Getters for testing
    uint8_t getOpcode() const;
    uint8_t getRd() const;
    uint8_t getRs1() const;
    uint8_t getFunct3() const;
    int32_t getImm() const;

private:
    uint8_t opcode;
    uint8_t rd;
    uint8_t rs1;
    uint8_t funct3;
    int32_t imm;
};

#endif // IINSTRUCTION_HPP
