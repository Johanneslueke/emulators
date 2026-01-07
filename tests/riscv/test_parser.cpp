#include "../catch2/catch_amalgamated.hpp"
#include "../../src/riscv/riscv-instructions/instructions.hpp"
#include "../../src/riscv/parser.hpp"

TEST_CASE("ByteCodeParser basic functionality", "[ByteCodeParser]")
{
    SECTION("Parse empty bytecode")
    {
        std::vector<uint8_t> bytecode = {};
        ByteCodeParser parser(bytecode);
        auto instructions = parser.parse();

        REQUIRE(instructions.size() == 0);
    }

    SECTION("Parse single R-type instruction")
    {
        std::vector<uint8_t> bytecode = {0x33, 0x00, 0x00, 0x00};
        ByteCodeParser parser(bytecode);
        auto instructions = parser.parse();

        REQUIRE(instructions.size() == 1);
        REQUIRE(std::holds_alternative<RInstruction>(instructions[0]));
    }

    SECTION("Parse single I-type instruction")
    {
        std::vector<uint8_t> bytecode = {0x13, 0x00, 0x00, 0x00};
        ByteCodeParser parser(bytecode);
        auto instructions = parser.parse();

        REQUIRE(instructions.size() == 1);
        REQUIRE(std::holds_alternative<IInstruction>(instructions[0]));
    }

    SECTION("Parse multiple instructions")
    {
        std::vector<uint8_t> bytecode = {
            0x33, 0x00, 0x00, 0x00, // R-type
            0x13, 0x00, 0x00, 0x00, // I-type
            0x23, 0x00, 0x00, 0x00, // S-type
            0x63, 0x00, 0x00, 0x00, // B-type
            0x37, 0x00, 0x00, 0x00, // U-type
            0x6F, 0x00, 0x00, 0x00  // J-type
        };
        ByteCodeParser parser(bytecode);
        auto instructions = parser.parse();

        REQUIRE(instructions.size() == 6);
        REQUIRE(std::holds_alternative<RInstruction>(instructions[0]));
        REQUIRE(std::holds_alternative<IInstruction>(instructions[1]));
        REQUIRE(std::holds_alternative<SInstruction>(instructions[2]));
        REQUIRE(std::holds_alternative<BInstruction>(instructions[3]));
        REQUIRE(std::holds_alternative<UInstruction>(instructions[4]));
        REQUIRE(std::holds_alternative<JInstruction>(instructions[5]));
    }

    SECTION("Parse with incomplete instruction")
    {
        // Only 3 bytes, should not parse
        std::vector<uint8_t> bytecode = {0x33, 0x00, 0x00};
        ByteCodeParser parser(bytecode);
        auto instructions = parser.parse();

        REQUIRE(instructions.size() == 0);
    }

    SECTION("Parse with unknown opcode")
    {
        // Invalid opcode
        std::vector<uint8_t> bytecode = {0xFF, 0x00, 0x00, 0x00};
        ByteCodeParser parser(bytecode);
        auto instructions = parser.parse();

        // Should skip unknown opcodes
        REQUIRE(instructions.size() == 0);
    }
}

TEST_CASE("ByteCodeParser opcode routing", "[ByteCodeParser]")
{
    SECTION("LOAD opcode creates I-type")
    {
        std::vector<uint8_t> bytecode = {0x03, 0x00, 0x00, 0x00};
        ByteCodeParser parser(bytecode);
        auto instructions = parser.parse();

        REQUIRE(instructions.size() == 1);
        REQUIRE(std::holds_alternative<IInstruction>(instructions[0]));
    }

    SECTION("JALR opcode creates I-type")
    {
        std::vector<uint8_t> bytecode = {0x67, 0x00, 0x00, 0x00};
        ByteCodeParser parser(bytecode);
        auto instructions = parser.parse();

        REQUIRE(instructions.size() == 1);
        REQUIRE(std::holds_alternative<IInstruction>(instructions[0]));
    }

    SECTION("AUIPC opcode creates U-type")
    {
        std::vector<uint8_t> bytecode = {0x17, 0x00, 0x00, 0x00};
        ByteCodeParser parser(bytecode);
        auto instructions = parser.parse();

        REQUIRE(instructions.size() == 1);
        REQUIRE(std::holds_alternative<UInstruction>(instructions[0]));
    }
}

TEST_CASE("Edge cases and boundary conditions", "[EdgeCases]")
{
    SECTION("Maximum register values")
    {
        // All register fields set to max (31)
        uint32_t instr_word = 0xFFFFF033; // R-type with all registers = 31
        RInstruction instr(instr_word);

        REQUIRE(instr.getRd() <= 31);
        REQUIRE(instr.getRs1() <= 31);
        REQUIRE(instr.getRs2() <= 31);
    }

    SECTION("Sign extension for I-type")
    {
        // Maximum negative immediate (-1)
        uint32_t instr_word = 0xFFF00013;
        IInstruction instr(instr_word);

        REQUIRE(instr.getImm() == -1);
    }

    SECTION("Bytecode with extra bytes")
    {
        // 7 bytes (one full instruction + 3 extra bytes)
        std::vector<uint8_t> bytecode = {
            0x33, 0x00, 0x00, 0x00,
            0x13, 0x00, 0x00 // incomplete
        };
        ByteCodeParser parser(bytecode);
        auto instructions = parser.parse();

        // Should only parse first complete instruction
        REQUIRE(instructions.size() == 1);
    }
}
