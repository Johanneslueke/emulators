#include "../catch2/catch_amalgamated.hpp"
#include "../../src/riscv/riscv-instructions/instructions.hpp"
#include "../../src/riscv/vm.hpp"

TEST_CASE("B-type instruction decoding", "[BInstruction]")
{
    SECTION("Decode BEQ x10, x11, 8")
    {
        // BEQ x10, x11, 8: opcode=0x63, rs1=10, rs2=11, funct3=0, imm=8
        uint32_t instr_word = 0x00B50463;
        BInstruction instr(instr_word);

        REQUIRE(instr.getOpcode() == 0x63);
        REQUIRE(instr.getRs1() == 10);
        REQUIRE(instr.getRs2() == 11);
        REQUIRE(instr.getFunct3() == 0);
        REQUIRE(instr.getImm() == 8);
    }

    SECTION("B-type with negative offset")
    {
        // BNE with backward branch
        uint32_t instr_word = 0xFEB51CE3;
        BInstruction instr(instr_word);

        REQUIRE(instr.getOpcode() == 0x63);
        REQUIRE(instr.getFunct3() == 1); // BNE
        // Immediate should be negative
        REQUIRE(instr.getImm() < 0);
    }
}

TEST_CASE("B-type instruction execution", "[BInstruction][Execute]")
{
    SECTION("BEQ takes branch when equal")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);
        machine.writeRegister(11, 5);

        // BEQ x10, x11, 8
        uint32_t instr_word = 0x00B50463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1008); // Branch taken
    }

    SECTION("BEQ does not take branch when not equal")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);
        machine.writeRegister(11, 6);

        // BEQ x10, x11, 8
        uint32_t instr_word = 0x00B50463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1004); // Branch not taken
    }

    SECTION("BNE takes branch when not equal")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);
        machine.writeRegister(11, 6);

        // BNE x10, x11, 12
        uint32_t instr_word = 0x00B51663;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x100C); // Branch taken
    }

    SECTION("BLT signed comparison")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, -5); // Signed
        machine.writeRegister(11, 10);

        // BLT x10, x11, 8
        uint32_t instr_word = 0x00B54463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1008); // Branch taken
    }

    SECTION("BLTU unsigned comparison")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);
        machine.writeRegister(11, 10);

        // BLTU x10, x11, 8
        uint32_t instr_word = 0x00B56463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1008); // Branch taken
    }
}
