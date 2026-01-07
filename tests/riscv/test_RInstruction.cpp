#include "../catch2/catch_amalgamated.hpp"
#include "../../src/riscv/riscv-instructions/instructions.hpp"
#include "../../src/riscv/vm.hpp"

TEST_CASE("R-type instruction decoding", "[RInstruction]")
{
    SECTION("Decode ADD x5, x10, x20")
    {
        // ADD x5, x10, x20: opcode=0x33, rd=5, rs1=10, rs2=20, funct3=0, funct7=0
        uint32_t instr_word = 0x014502B3;
        RInstruction instr(instr_word);

        REQUIRE(instr.getOpcode() == 0x33);
        REQUIRE(instr.getRd() == 5);
        REQUIRE(instr.getRs1() == 10);
        REQUIRE(instr.getRs2() == 20);
        REQUIRE(instr.getFunct3() == 0);
        REQUIRE(instr.getFunct7() == 0);
    }

    SECTION("Decode SUB x7, x15, x8")
    {
        // SUB x7, x15, x8: funct7=0x20 for SUB
        uint32_t instr_word = 0x408783B3;
        RInstruction instr(instr_word);

        REQUIRE(instr.getOpcode() == 0x33);
        REQUIRE(instr.getRd() == 7);
        REQUIRE(instr.getRs1() == 15);
        REQUIRE(instr.getRs2() == 8);
        REQUIRE(instr.getFunct3() == 0);
        REQUIRE(instr.getFunct7() == 0x20);
    }

    SECTION("Default constructor")
    {
        RInstruction instr;

        REQUIRE(instr.getOpcode() == 0);
        REQUIRE(instr.getRd() == 0);
        REQUIRE(instr.getRs1() == 0);
        REQUIRE(instr.getRs2() == 0);
        REQUIRE(instr.getFunct3() == 0);
        REQUIRE(instr.getFunct7() == 0);
    }
}

TEST_CASE("R-type instruction execution", "[RInstruction][Execute]")
{
    SECTION("ADD instruction updates register and PC")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);
        machine.writeRegister(11, 3);

        // ADD x5, x10, x11
        uint32_t instr_word = 0x00B502B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 8);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SUB instruction")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 10);
        machine.writeRegister(11, 3);

        // SUB x5, x10, x11
        uint32_t instr_word = 0x40B502B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 7);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("XOR instruction")
    {
        Machine machine;
        machine.setPC(0x2000);
        machine.writeRegister(10, 0xFF);
        machine.writeRegister(11, 0x0F);

        // XOR x5, x10, x11
        uint32_t instr_word = 0x00B542B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xF0);
        REQUIRE(machine.getPC() == 0x2004);
    }

    SECTION("Write to x0 does not modify register")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);
        machine.writeRegister(11, 3);

        // ADD x0, x10, x11 (writing to x0)
        uint32_t instr_word = 0x00B50033;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(0) == 0);
        REQUIRE(machine.getPC() == 0x1004);
    }
}
