#include "../catch2/catch_amalgamated.hpp"
#include "../../src/riscv/riscv-instructions/instructions.hpp"
#include "../../src/riscv/vm.hpp"

TEST_CASE("S-type instruction decoding", "[SInstruction]")
{
    SECTION("Decode SW x20, 8(x10)")
    {
        // SW x20, 8(x10): opcode=0x23, rs1=10, rs2=20, funct3=2, imm=8
        uint32_t instr_word = 0x01452423;
        SInstruction instr(instr_word);

        REQUIRE(instr.getOpcode() == 0x23);
        REQUIRE(instr.getRs1() == 10);
        REQUIRE(instr.getRs2() == 20);
        REQUIRE(instr.getFunct3() == 2);
        REQUIRE(instr.getImm() == 8);
    }

    SECTION("S-type with negative offset")
    {
        // SW with negative offset, imm=-4
        uint32_t instr_word = 0xFE052E23;
        SInstruction instr(instr_word);

        REQUIRE(instr.getOpcode() == 0x23);
        REQUIRE(instr.getImm() == -4);
    }
}

TEST_CASE("S-type instruction execution", "[SInstruction][Execute]")
{
    SECTION("SB instruction stores byte to memory")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 100); // Base address
        machine.writeRegister(20, 0x12345678);

        // SB x20, 0(x10)
        uint32_t instr_word = 0x01450023;
        SInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readMemoryByte(100) == 0x78);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SH instruction stores halfword to memory")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 200);
        machine.writeRegister(20, 0x12345678);

        // SH x20, 0(x10)
        uint32_t instr_word = 0x01451023;
        SInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readMemoryByte(200) == 0x78);
        REQUIRE(machine.readMemoryByte(201) == 0x56);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SW instruction stores word to memory")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 300);
        machine.writeRegister(20, 0x12345678);

        // SW x20, 0(x10)
        uint32_t instr_word = 0x01452023;
        SInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readMemoryByte(300) == 0x78);
        REQUIRE(machine.readMemoryByte(301) == 0x56);
        REQUIRE(machine.readMemoryByte(302) == 0x34);
        REQUIRE(machine.readMemoryByte(303) == 0x12);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("Store with offset")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 100);
        machine.writeRegister(20, 0xABCD);

        // SW x20, 8(x10)
        uint32_t instr_word = 0x01452423;
        SInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readMemoryByte(108) == 0xCD);
        REQUIRE(machine.readMemoryByte(109) == 0xAB);
        REQUIRE(machine.getPC() == 0x1004);
    }
}
