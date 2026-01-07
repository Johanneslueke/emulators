#include "../catch2/catch_amalgamated.hpp"
#include "../../src/riscv/vm.hpp"
#include <vector>

TEST_CASE("VM executes instructions from memory via PC", "[vm][fetch-execute]")
{
    RiscVVirtualMachine vm;

    SECTION("Execute simple ADDI sequence from memory")
    {
        // Program: ADDI x1, x0, 5 (add immediate 5 to x0, store in x1)
        // Encoding: imm[11:0] | rs1 | funct3 | rd | opcode
        // 0x00500093: 000000000101 | 00000 | 000 | 00001 | 0010011
        std::vector<uint8_t> bytecode = {
            0x93, 0x00, 0x50, 0x00, // ADDI x1, x0, 5
            0x13, 0x01, 0xA0, 0x00, // ADDI x2, x0, 10
            0xB3, 0x01, 0x20, 0x00, // ADD x3, x0, x2 (x3 = x0 + x2 = 10)
            0x00, 0x00, 0x00, 0x00  // NOP (halt)
        };

        // Load program into memory at address 0
        vm.loadProgram(bytecode, 0);

        // Execute program
        vm.execute();

        // Verify results
        const Machine &machine = vm.getMachine();
        REQUIRE(machine.readRegister(1) == 5);
        REQUIRE(machine.readRegister(2) == 10);
        REQUIRE(machine.readRegister(3) == 10);
        REQUIRE(machine.getPC() == 12); // PC should be at the halt instruction
    }

    SECTION("Execute with PC starting at non-zero address")
    {
        // ADDI x5, x0, 42
        std::vector<uint8_t> bytecode = {
            0x93, 0x02, 0xA0, 0x02, // ADDI x5, x0, 42
            0x00, 0x00, 0x00, 0x00  // Halt
        };

        // Load program at address 0x100
        vm.loadProgram(bytecode, 0x100);

        // Execute
        vm.execute();

        // Verify
        const Machine &machine = vm.getMachine();
        REQUIRE(machine.readRegister(5) == 42);
        REQUIRE(machine.getPC() == 0x104); // Should stop at halt
    }

    SECTION("Execute branch instruction updating PC")
    {
        // BEQ x0, x0, 8 (branch forward 8 bytes if x0 == x0, which is always true)
        // Followed by ADDI that should be skipped
        std::vector<uint8_t> bytecode = {
            0x63, 0x04, 0x00, 0x00, // BEQ x0, x0, 8 (offset = 8)
            0x93, 0x00, 0x50, 0x00, // ADDI x1, x0, 5 (should be skipped)
            0x13, 0x01, 0xA0, 0x00, // ADDI x2, x0, 10 (target of branch)
            0x00, 0x00, 0x00, 0x00  // Halt
        };

        vm.loadProgram(bytecode, 0);
        vm.execute();

        const Machine &machine = vm.getMachine();
        REQUIRE(machine.readRegister(1) == 0);  // Should not be set (instruction skipped)
        REQUIRE(machine.readRegister(2) == 10); // Should be set
    }

    SECTION("Halt on memory bounds")
    {
        // Load a single instruction near the end of memory
        std::vector<uint8_t> bytecode = {
            0x93, 0x00, 0x50, 0x00 // ADDI x1, x0, 5
        };

        // Load at address near memory limit
        uint32_t near_end = 64 * 1024 - 8;
        vm.loadProgram(bytecode, near_end);

        vm.execute();

        const Machine &machine = vm.getMachine();
        REQUIRE(machine.readRegister(1) == 5);
        // PC should have tried to advance but stopped due to bounds
        REQUIRE(machine.getPC() >= near_end);
    }

    SECTION("Max instruction limit prevents running too many instructions")
    {
        // Create a sequence of ADDI instructions
        std::vector<uint8_t> bytecode;
        for (int i = 0; i < 200; i++)
        {
            // ADDI x1, x1, 1 (increment x1)
            bytecode.push_back(0x93);
            bytecode.push_back(0x80);
            bytecode.push_back(0x10);
            bytecode.push_back(0x00);
        }

        vm.loadProgram(bytecode, 0);

        // Execute with limit of 100 instructions
        vm.execute(100);

        const Machine &machine = vm.getMachine();
        // Should have executed exactly 100 ADDIs, so x1 should be 100
        REQUIRE(machine.readRegister(1) == 100);
        // PC should be at instruction 100 (address 400)
        REQUIRE(machine.getPC() == 400);
    }
}
