#include "../catch2/catch_amalgamated.hpp"
#include "../../src/riscv/riscv-instructions/instructions.hpp"
#include "../../src/riscv/vm.hpp"

TEST_CASE("U-type instruction decoding", "[UInstruction]")
{
    SECTION("Decode LUI x5, 0x12345")
    {
        // LUI x5, 0x12345: opcode=0x37, rd=5, imm=0x12345000
        uint32_t instr_word = 0x123452B7;
        UInstruction instr(instr_word);

        REQUIRE(instr.getOpcode() == 0x37);
        REQUIRE(instr.getRd() == 5);
        REQUIRE(instr.getImm() == 0x12345000);
    }

    SECTION("Decode AUIPC x10, 0x1000")
    {
        // AUIPC x10, 0x1000: opcode=0x17
        uint32_t instr_word = 0x01000517;
        UInstruction instr(instr_word);

        REQUIRE(instr.getOpcode() == 0x17);
        REQUIRE(instr.getRd() == 10);
        REQUIRE(instr.getImm() == 0x01000000);
    }
}

TEST_CASE("U-type instruction execution", "[UInstruction][Execute]")
{
    SECTION("LUI loads upper immediate")
    {
        Machine machine;
        machine.setPC(0x1000);

        // LUI x5, 0x12345
        uint32_t instr_word = 0x123452B7;
        UInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0x12345000);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("AUIPC adds to PC")
    {
        Machine machine;
        machine.setPC(0x1000);

        // AUIPC x5, 0x1000
        uint32_t instr_word = 0x01000297;
        UInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0x01001000);
        REQUIRE(machine.getPC() == 0x1004);
    }
}
