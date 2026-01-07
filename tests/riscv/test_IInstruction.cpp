#include "../catch2/catch_amalgamated.hpp"
#include "../../src/riscv/riscv-instructions/instructions.hpp"
#include "../../src/riscv/vm.hpp"

TEST_CASE("I-type instruction decoding", "[IInstruction]")
{
    SECTION("Decode ADDI x5, x10, 100")
    {
        // ADDI x5, x10, 100: opcode=0x13, rd=5, rs1=10, funct3=0, imm=100
        uint32_t instr_word = 0x06450293;
        IInstruction instr(instr_word);

        REQUIRE(instr.getOpcode() == 0x13);
        REQUIRE(instr.getRd() == 5);
        REQUIRE(instr.getRs1() == 10);
        REQUIRE(instr.getFunct3() == 0);
        REQUIRE(instr.getImm() == 100);
    }

    SECTION("Decode ADDI with negative immediate")
    {
        // ADDI x5, x10, -1: immediate should be sign-extended
        uint32_t instr_word = 0xFFF50293;
        IInstruction instr(instr_word);

        REQUIRE(instr.getOpcode() == 0x13);
        REQUIRE(instr.getRd() == 5);
        REQUIRE(instr.getRs1() == 10);
        REQUIRE(instr.getImm() == -1);
    }

    SECTION("Decode ADDI with large negative immediate")
    {
        // ADDI x5, x10, -100
        uint32_t instr_word = 0xF9C50293;
        IInstruction instr(instr_word);

        REQUIRE(instr.getOpcode() == 0x13);
        REQUIRE(instr.getImm() == -100);
    }
}

TEST_CASE("I-type instruction execution", "[IInstruction][Execute]")
{
    SECTION("ADDI instruction updates register and PC")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);

        // ADDI x5, x10, 10
        uint32_t instr_word = 0x00A50293;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 15);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("ADDI with negative immediate")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 10);

        // ADDI x5, x10, -5
        uint32_t instr_word = 0xFFB50293;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 5);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("LW instruction loads from memory")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 100);

        // Write test data to memory at address 100 (little-endian)
        machine.writeMemoryByte(100, 0x34);
        machine.writeMemoryByte(101, 0x12);
        machine.writeMemoryByte(102, 0x00);
        machine.writeMemoryByte(103, 0x00);

        // LW x5, 0(x10)
        uint32_t instr_word = 0x00052283;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0x1234);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("LB instruction with sign extension")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 50);

        // Write negative byte to memory
        machine.writeMemoryByte(50, 0xFF);

        // LB x5, 0(x10)
        uint32_t instr_word = 0x00050283;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xFFFFFFFF); // Sign-extended
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("LBU instruction without sign extension")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 50);

        machine.writeMemoryByte(50, 0xFF);

        // LBU x5, 0(x10)
        uint32_t instr_word = 0x00054283;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xFF); // Zero-extended
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("JALR instruction updates PC and saves return address")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0x2000);

        // JALR x5, 8(x10) - opcode=0x67, rd=5, rs1=10, imm=8
        uint32_t instr_word = 0x008502E7;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0x1004); // Return address
        REQUIRE(machine.getPC() == 0x2008);         // Jump target
    }
}
