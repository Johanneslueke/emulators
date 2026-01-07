#include "../catch2/catch_amalgamated.hpp"
#include "../../src/riscv/riscv-instructions/instructions.hpp"
#include "../../src/riscv/vm.hpp"

TEST_CASE("Extended R-type instructions", "[instructions][R-type][extended]")
{
    SECTION("OR instruction")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0xF0F0F0F0);
        machine.writeRegister(11, 0x0F0F0F0F);

        // OR x5, x10, x11
        uint32_t instr_word = 0x00B562B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xFFFFFFFF);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("AND instruction")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0xFFFF0000);
        machine.writeRegister(11, 0x0000FFFF);

        // AND x5, x10, x11
        uint32_t instr_word = 0x00B572B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SLL shift left logical")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0x00000001);
        machine.writeRegister(11, 8);

        // SLL x5, x10, x11
        uint32_t instr_word = 0x00B512B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0x00000100);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SRL shift right logical")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0xFF000000);
        machine.writeRegister(11, 8);

        // SRL x5, x10, x11
        uint32_t instr_word = 0x00B552B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0x00FF0000);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SRA shift right arithmetic")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0xFF000000); // Negative in signed representation
        machine.writeRegister(11, 8);

        // SRA x5, x10, x11
        uint32_t instr_word = 0x40B552B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xFFFF0000); // Sign bit preserved
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SLT set less than signed")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, static_cast<uint32_t>(-10)); // -10 in two's complement
        machine.writeRegister(11, 5);

        // SLT x5, x10, x11
        uint32_t instr_word = 0x00B522B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 1); // -10 < 5
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SLT when not less than")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 10);
        machine.writeRegister(11, 5);

        // SLT x5, x10, x11
        uint32_t instr_word = 0x00B522B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0); // 10 not < 5
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SLTU set less than unsigned")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);
        machine.writeRegister(11, 10);

        // SLTU x5, x10, x11
        uint32_t instr_word = 0x00B532B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 1); // 5 < 10 unsigned
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SLTU with large unsigned values")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0xFFFFFFFF); // Max unsigned
        machine.writeRegister(11, 5);

        // SLTU x5, x10, x11
        uint32_t instr_word = 0x00B532B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0); // 0xFFFFFFFF not < 5
        REQUIRE(machine.getPC() == 0x1004);
    }
}

TEST_CASE("Extended I-type instructions", "[instructions][I-type][extended]")
{
    SECTION("XORI immediate XOR")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0xFF);

        // XORI x5, x10, 0x0F
        uint32_t instr_word = 0x00F54293;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xF0);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("ORI immediate OR")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0xF0);

        // ORI x5, x10, 0x0F
        uint32_t instr_word = 0x00F56293;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xFF);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("ANDI immediate AND")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0xFF);

        // ANDI x5, x10, 0x0F
        uint32_t instr_word = 0x00F57293;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0x0F);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("LH load halfword with sign extension")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 100);
        machine.writeMemoryByte(100, 0xFF);
        machine.writeMemoryByte(101, 0xFF); // -1 as 16-bit signed

        // LH x5, 0(x10)
        uint32_t instr_word = 0x00051283;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xFFFFFFFF); // Sign-extended to -1
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("LH load positive halfword")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 100);
        machine.writeMemoryByte(100, 0x34);
        machine.writeMemoryByte(101, 0x12); // 0x1234

        // LH x5, 0(x10)
        uint32_t instr_word = 0x00051283;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0x1234);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("LHU load halfword unsigned")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 100);
        machine.writeMemoryByte(100, 0xFF);
        machine.writeMemoryByte(101, 0xFF);

        // LHU x5, 0(x10)
        uint32_t instr_word = 0x00055283;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xFFFF); // Zero-extended
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("LBU load byte unsigned")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 100);
        machine.writeMemoryByte(100, 0xFF);

        // LBU x5, 0(x10)
        uint32_t instr_word = 0x00054283;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xFF); // Zero-extended (not 0xFFFFFFFF)
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SLTI set less than immediate signed")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);

        // SLTI x5, x10, 10
        uint32_t instr_word = 0x00A52293;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 1); // 5 < 10
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SLTI with negative immediate")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, static_cast<uint32_t>(-10));

        // SLTI x5, x10, -5 (immediate is sign-extended)
        uint32_t instr_word = 0xFFB52293;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 1); // -10 < -5 in signed
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SLTIU set less than immediate unsigned")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);

        // SLTIU x5, x10, 10
        uint32_t instr_word = 0x00A53293;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 1); // 5 < 10 unsigned
        REQUIRE(machine.getPC() == 0x1004);
    }
}

TEST_CASE("Extended S-type instructions", "[instructions][S-type][extended]")
{
    SECTION("SB store byte")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 100);
        machine.writeRegister(11, 0xDEADBEEF);

        // SB x11, 0(x10)
        uint32_t instr_word = 0x00B50023;
        SInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readMemoryByte(100) == 0xEF); // Only low byte
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SB with offset")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 100);
        machine.writeRegister(11, 0x42);

        // SB x11, 5(x10)
        uint32_t instr_word = 0x00B502A3;
        SInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readMemoryByte(105) == 0x42);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SH store halfword")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 200);
        machine.writeRegister(11, 0x12345678);

        // SH x11, 0(x10)
        uint32_t instr_word = 0x00B51023;
        SInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readMemoryByte(200) == 0x78);
        REQUIRE(machine.readMemoryByte(201) == 0x56); // Low halfword stored
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SH with offset")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 200);
        machine.writeRegister(11, 0xABCD);

        // SH x11, 4(x10)
        uint32_t instr_word = 0x00B51223;
        SInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readMemoryByte(204) == 0xCD);
        REQUIRE(machine.readMemoryByte(205) == 0xAB);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SW with negative offset")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 200);
        machine.writeRegister(11, 0x12345678);

        // SW x11, -4(x10)
        uint32_t instr_word = 0xFEB52E23;
        SInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readMemoryByte(196) == 0x78);
        REQUIRE(machine.readMemoryByte(197) == 0x56);
        REQUIRE(machine.readMemoryByte(198) == 0x34);
        REQUIRE(machine.readMemoryByte(199) == 0x12);
        REQUIRE(machine.getPC() == 0x1004);
    }
}

TEST_CASE("Extended B-type instructions", "[instructions][B-type][extended]")
{
    SECTION("BNE branch not equal - taken")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);
        machine.writeRegister(11, 10);

        // BNE x10, x11, 8
        uint32_t instr_word = 0x00B51463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1008); // Branch taken
    }

    SECTION("BNE branch not equal - not taken")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);
        machine.writeRegister(11, 5);

        // BNE x10, x11, 8
        uint32_t instr_word = 0x00B51463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1004); // Branch not taken
    }

    SECTION("BLT branch less than signed - taken")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);
        machine.writeRegister(11, 10);

        // BLT x10, x11, 8
        uint32_t instr_word = 0x00B54463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1008); // Branch taken (5 < 10)
    }

    SECTION("BLT branch less than signed - not taken")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 10);
        machine.writeRegister(11, 5);

        // BLT x10, x11, 8
        uint32_t instr_word = 0x00B54463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1004); // Branch not taken
    }

    SECTION("BLT with negative numbers")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, static_cast<uint32_t>(-10));
        machine.writeRegister(11, static_cast<uint32_t>(-5));

        // BLT x10, x11, 8
        uint32_t instr_word = 0x00B54463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1008); // -10 < -5
    }

    SECTION("BGE branch greater or equal - taken")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 10);
        machine.writeRegister(11, 5);

        // BGE x10, x11, 8
        uint32_t instr_word = 0x00B55463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1008); // Branch taken (10 >= 5)
    }

    SECTION("BGE with equal values")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);
        machine.writeRegister(11, 5);

        // BGE x10, x11, 8
        uint32_t instr_word = 0x00B55463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1008); // Branch taken (5 >= 5)
    }

    SECTION("BGE branch greater or equal - not taken")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);
        machine.writeRegister(11, 10);

        // BGE x10, x11, 8
        uint32_t instr_word = 0x00B55463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1004); // Branch not taken
    }

    SECTION("BLTU branch less than unsigned - taken")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);
        machine.writeRegister(11, 10);

        // BLTU x10, x11, 8
        uint32_t instr_word = 0x00B56463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1008); // Branch taken (5 < 10 unsigned)
    }

    SECTION("BLTU with large unsigned value")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0xFFFFFFFF); // Max unsigned
        machine.writeRegister(11, 10);

        // BLTU x10, x11, 8
        uint32_t instr_word = 0x00B56463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1004); // Not taken (0xFFFFFFFF > 10 unsigned)
    }

    SECTION("BGEU branch greater or equal unsigned - taken")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 10);
        machine.writeRegister(11, 5);

        // BGEU x10, x11, 8
        uint32_t instr_word = 0x00B57463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1008); // Branch taken (10 >= 5)
    }

    SECTION("BGEU with max unsigned")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0xFFFFFFFF);
        machine.writeRegister(11, 10);

        // BGEU x10, x11, 8
        uint32_t instr_word = 0x00B57463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1008); // Branch taken
    }

    SECTION("BGEU branch greater or equal unsigned - not taken")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);
        machine.writeRegister(11, 10);

        // BGEU x10, x11, 8
        uint32_t instr_word = 0x00B57463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1004); // Branch not taken
    }
}

TEST_CASE("Complex instruction sequences", "[instructions][sequences]")
{
    SECTION("Multiplication using shifts and adds")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(0, 0); // Ensure x0 is 0
        machine.writeRegister(1, 7); // Multiplicand

        // Simulate: result = x1 * 4 + x1 = x1 * 5
        // SLL x3, x1, x2 where x2 contains 2 (x3 = x1 << 2 = x1 * 4)
        machine.writeRegister(2, 2); // Shift amount
        uint32_t sll_word = 0x002091B3;
        RInstruction sll(sll_word);
        sll.execute(machine);
        REQUIRE(machine.readRegister(3) == 28); // 7 * 4

        // ADD x3, x3, x1 (x3 = x3 + x1)
        machine.setPC(0x1004);
        uint32_t add_word = 0x001181B3;
        RInstruction add(add_word);
        add.execute(machine);
        REQUIRE(machine.readRegister(3) == 35); // 28 + 7 = 35
    }

    SECTION("Conditional move using branches")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(1, 10);
        machine.writeRegister(2, 20);
        machine.writeRegister(3, 10);

        // If x1 == x3, set x4 = x2, else set x4 = x1
        // BNE x1, x3, 8 (skip next instruction if not equal)
        uint32_t bne_word = 0x00309463;
        BInstruction bne(bne_word);
        bne.execute(machine);
        REQUIRE(machine.getPC() == 0x1004); // Not taken, values equal

        // ADDI x4, x2, 0 (x4 = x2)
        uint32_t addi_word = 0x00010213;
        IInstruction addi(addi_word);
        machine.setPC(0x1004); // Reset PC
        addi.execute(machine);
        REQUIRE(machine.readRegister(4) == 20);
    }

    SECTION("Array indexing simulation")
    {
        Machine machine;
        machine.setPC(0x1000);

        // Setup: base address = 1000, index = 3, element size = 4
        machine.writeRegister(10, 1000); // Base address
        machine.writeRegister(11, 3);    // Index

        // Calculate address: addr = base + index * 4
        // SLLI x12, x11, 2 (x12 = index * 4)
        uint32_t slli_word = 0x00259613;
        IInstruction slli(slli_word);
        slli.execute(machine);
        REQUIRE(machine.readRegister(12) == 12); // 3 * 4

        // ADD x12, x10, x12 (x12 = base + offset)
        uint32_t add_word = 0x00C50633;
        RInstruction add(add_word);
        machine.setPC(0x1004);
        add.execute(machine);
        REQUIRE(machine.readRegister(12) == 1012); // 1000 + 12
    }

    SECTION("Loop counter simulation")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(1, 0); // Counter
        machine.writeRegister(2, 3); // Limit

        // Loop: increment counter and check
        for (int i = 0; i < 3; i++)
        {
            // ADDI x1, x1, 1
            uint32_t addi_word = 0x00108093;
            IInstruction addi(addi_word);
            addi.execute(machine);

            // BLT x1, x2, -8 (loop back if counter < limit)
            machine.setPC(0x1004);
            uint32_t blt_word = 0xFE20CCE3;
            BInstruction blt(blt_word);
            blt.execute(machine);
        }

        REQUIRE(machine.readRegister(1) == 3); // Counter reached limit
    }
}
