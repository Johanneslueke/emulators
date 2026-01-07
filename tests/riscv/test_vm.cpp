#include "../catch2/catch_amalgamated.hpp"
#include "../../src/riscv/riscv-instructions/instructions.hpp"
#include "../../src/riscv/vm.hpp"

TEST_CASE("Virtual Machine execution", "[RiscVVirtualMachine]")
{
    SECTION("Execute with empty memory")
    {
        RiscVVirtualMachine vm;

        // Should halt immediately due to zero instruction
        REQUIRE_NOTHROW(vm.execute());
    }

    SECTION("Execute single instruction from memory")
    {
        RiscVVirtualMachine vm;
        // Load ADDI x1, x0, 5 followed by halt (0x00)
        std::vector<uint8_t> bytecode = {
            0x93, 0x00, 0x50, 0x00, // ADDI x1, x0, 5
            0x00, 0x00, 0x00, 0x00  // Halt
        };
        vm.loadProgram(bytecode, 0);

        REQUIRE_NOTHROW(vm.execute());
        REQUIRE(vm.getMachine().readRegister(1) == 5);
    }

    SECTION("Execute multiple mixed instructions from memory")
    {
        RiscVVirtualMachine vm;
        std::vector<uint8_t> bytecode = {
            0x93, 0x00, 0x50, 0x00, // ADDI x1, x0, 5
            0x13, 0x01, 0xA0, 0x00, // ADDI x2, x0, 10
            0xB3, 0x01, 0x20, 0x00, // ADD x3, x0, x2
            0x00, 0x00, 0x00, 0x00  // Halt
        };
        vm.loadProgram(bytecode, 0);

        REQUIRE_NOTHROW(vm.execute());
        REQUIRE(vm.getMachine().readRegister(1) == 5);
        REQUIRE(vm.getMachine().readRegister(2) == 10);
        REQUIRE(vm.getMachine().readRegister(3) == 10);
    }
}

TEST_CASE("Instruction variant type safety", "[InstructionVariant]")
{
    SECTION("Variant holds correct type")
    {
        InstructionVariant var = RInstruction(0x33);
        REQUIRE(std::holds_alternative<RInstruction>(var));
        REQUIRE_FALSE(std::holds_alternative<IInstruction>(var));
    }

    SECTION("Visit pattern works")
    {
        InstructionVariant var = IInstruction(0x13);

        bool visited = false;
        std::visit([&visited](const auto &instr)
                   { visited = true; },
                   var);

        REQUIRE(visited);
    }

    SECTION("Get instruction from variant")
    {
        uint32_t test_word = 0x014502B3;
        InstructionVariant var = RInstruction(test_word);

        auto &r_instr = std::get<RInstruction>(var);
        REQUIRE(r_instr.getOpcode() == 0x33);
    }
}

TEST_CASE("Memory boundary checking", "[Memory][Execute]")
{
    SECTION("Load from out of bounds address")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 70000); // Beyond 64KB

        // LW x5, 0(x10) - should not crash
        uint32_t instr_word = 0x00052283;
        IInstruction instr(instr_word);

        REQUIRE_NOTHROW(instr.execute(machine));
        // Note: Current implementation doesn't advance PC on LOAD memory errors
        // This could be changed if needed
    }

    SECTION("Store to out of bounds address")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 70000);
        machine.writeRegister(20, 0x1234);

        // SW x20, 0(x10) - should not crash
        uint32_t instr_word = 0x01452023;
        SInstruction instr(instr_word);

        REQUIRE_NOTHROW(instr.execute(machine));
        REQUIRE(machine.getPC() == 0x1004); // PC still advances
    }
}

TEST_CASE("Register x0 is always zero", "[Registers][Execute]")
{
    SECTION("Writing to x0 has no effect")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 100);

        // ADDI x0, x10, 5
        uint32_t instr_word = 0x00550013;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(0) == 0);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("Reading from x0 always returns 0")
    {
        Machine machine;
        machine.setPC(0x1000);
        // Don't try to set x0 - just test that it reads as 0
        machine.writeRegister(11, 10);

        // ADD x5, x0, x11
        uint32_t instr_word = 0x00B002B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 10); // 0 + 10
        REQUIRE(machine.getPC() == 0x1004);
    }
}
