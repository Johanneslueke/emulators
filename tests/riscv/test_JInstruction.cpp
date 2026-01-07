#include "../catch2/catch_amalgamated.hpp"
#include "../../src/riscv/riscv-instructions/instructions.hpp"
#include "../../src/riscv/vm.hpp"

TEST_CASE("J-type instruction decoding", "[JInstruction]")
{
    SECTION("Decode JAL x1, 100")
    {
        // JAL x1, 100: opcode=0x6F, rd=1, imm=100
        uint32_t instr_word = 0x064000EF;
        JInstruction instr(instr_word);

        REQUIRE(instr.getOpcode() == 0x6F);
        REQUIRE(instr.getRd() == 1);
        REQUIRE(instr.getImm() == 100);
    }

    SECTION("J-type with negative offset")
    {
        // JAL with backward jump
        uint32_t instr_word = 0xFFDFF0EF;
        JInstruction instr(instr_word);

        REQUIRE(instr.getOpcode() == 0x6F);
        REQUIRE(instr.getRd() == 1);
        REQUIRE(instr.getImm() < 0);
    }
}

TEST_CASE("J-type instruction execution", "[JInstruction][Execute]")
{
    SECTION("JAL jumps and saves return address")
    {
        Machine machine;
        machine.setPC(0x1000);

        // JAL x1, 100
        uint32_t instr_word = 0x064000EF;
        JInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(1) == 0x1004); // Return address
        REQUIRE(machine.getPC() == 0x1064);         // Jump target
    }

    SECTION("JAL to x0 does not save return address")
    {
        Machine machine;
        machine.setPC(0x1000);

        // JAL x0, 8
        uint32_t instr_word = 0x0080006F;
        JInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(0) == 0); // x0 always 0
        REQUIRE(machine.getPC() == 0x1008);
    }
}
