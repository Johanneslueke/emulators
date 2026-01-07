#include "../catch2/catch_amalgamated.hpp"
#include "../../src/riscv/riscv-instructions/instructions.hpp"
#include "../../src/riscv/vm.hpp"

TEST_CASE("Arithmetic overflow and underflow", "[edge_cases][arithmetic]")
{
    SECTION("ADD overflow wraps around")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0xFFFFFFFF); // Max uint32
        machine.writeRegister(11, 1);

        // ADD x5, x10, x11
        uint32_t instr_word = 0x00B502B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0); // Wraps to 0
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SUB underflow wraps around")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0);
        machine.writeRegister(11, 1);

        // SUB x5, x10, x11
        uint32_t instr_word = 0x40B502B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xFFFFFFFF); // Wraps to max
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("ADDI overflow")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0xFFFFFFFF);

        // ADDI x5, x10, 1
        uint32_t instr_word = 0x00150293;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("ADDI with large negative immediate")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 100);

        // ADDI x5, x10, -2048 (max negative 12-bit)
        uint32_t instr_word = 0x80050293;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == static_cast<uint32_t>(100 - 2048));
        REQUIRE(machine.getPC() == 0x1004);
    }
}

TEST_CASE("Memory boundary conditions", "[edge_cases][memory]")
{
    SECTION("Load from address 0")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0);
        machine.writeMemoryByte(0, 0x42);
        machine.writeMemoryByte(1, 0x00);
        machine.writeMemoryByte(2, 0x00);
        machine.writeMemoryByte(3, 0x00);

        // LW x5, 0(x10)
        uint32_t instr_word = 0x00052283;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0x42);
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("Store to address 0")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0);
        machine.writeRegister(11, 0xABCD);

        // SW x11, 0(x10)
        uint32_t instr_word = 0x00B52023;
        SInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readMemoryByte(0) == 0xCD);
        REQUIRE(machine.readMemoryByte(1) == 0xAB);
    }

    SECTION("Load from last valid address")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 65532); // Last valid 32-bit aligned address
        machine.writeMemoryByte(65532, 0x12);
        machine.writeMemoryByte(65533, 0x34);
        machine.writeMemoryByte(65534, 0x56);
        machine.writeMemoryByte(65535, 0x78);

        // LW x5, 0(x10)
        uint32_t instr_word = 0x00052283;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0x78563412);
    }

    SECTION("Store to last valid address")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 65532);
        machine.writeRegister(11, 0xDEADBEEF);

        // SW x11, 0(x10)
        uint32_t instr_word = 0x00B52023;
        SInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readMemoryByte(65532) == 0xEF);
        REQUIRE(machine.readMemoryByte(65533) == 0xBE);
        REQUIRE(machine.readMemoryByte(65534) == 0xAD);
        REQUIRE(machine.readMemoryByte(65535) == 0xDE);
    }

    SECTION("Load with offset causing out of bounds")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 65530);

        // LW x5, 10(x10) - address would be 65540, out of bounds
        uint32_t instr_word = 0x00A52283;
        IInstruction instr(instr_word);

        REQUIRE_NOTHROW(instr.execute(machine));
        // PC doesn't advance on LOAD error
    }

    SECTION("Store with offset causing out of bounds")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 65530);
        machine.writeRegister(11, 0x1234);

        // SW x11, 10(x10)
        uint32_t instr_word = 0x00B52523;
        SInstruction instr(instr_word);

        REQUIRE_NOTHROW(instr.execute(machine));
        REQUIRE(machine.getPC() == 0x1004); // PC advances even on error
    }
}

TEST_CASE("Sign extension edge cases", "[edge_cases][sign_extend]")
{
    SECTION("LB loads negative byte")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 100);
        machine.writeMemoryByte(100, 0xFF); // -1 in signed byte

        // LB x5, 0(x10)
        uint32_t instr_word = 0x00050283;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xFFFFFFFF); // Sign-extended to -1
    }

    SECTION("LB loads positive byte")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 100);
        machine.writeMemoryByte(100, 0x7F); // Max positive signed byte

        // LB x5, 0(x10)
        uint32_t instr_word = 0x00050283;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0x7F);
    }

    SECTION("LH loads negative halfword")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 100);
        machine.writeMemoryByte(100, 0xFF);
        machine.writeMemoryByte(101, 0xFF); // -1 in signed halfword

        // LH x5, 0(x10)
        uint32_t instr_word = 0x00051283;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xFFFFFFFF); // Sign-extended
    }

    SECTION("LBU loads as unsigned")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 100);
        machine.writeMemoryByte(100, 0xFF);

        // LBU x5, 0(x10)
        uint32_t instr_word = 0x00054283;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xFF); // Zero-extended
    }

    SECTION("LHU loads as unsigned")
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
    }
}

TEST_CASE("Branch edge cases", "[edge_cases][branches]")
{
    SECTION("BEQ with equal values")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 42);
        machine.writeRegister(11, 42);

        // BEQ x10, x11, 8
        uint32_t instr_word = 0x00B50463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1008); // Branch taken
    }

    SECTION("BEQ with unequal values")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 42);
        machine.writeRegister(11, 43);

        // BEQ x10, x11, 8
        uint32_t instr_word = 0x00B50463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1004); // Branch not taken
    }

    SECTION("BNE with equal values")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 42);
        machine.writeRegister(11, 42);

        // BNE x10, x11, 8
        uint32_t instr_word = 0x00B51463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1004); // Branch not taken
    }

    SECTION("BNE with unequal values")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 42);
        machine.writeRegister(11, 43);

        // BNE x10, x11, 8
        uint32_t instr_word = 0x00B51463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1008); // Branch taken
    }

    SECTION("BLT signed comparison")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, static_cast<uint32_t>(-5)); // -5 as two's complement
        machine.writeRegister(11, 10);

        // BLT x10, x11, 8 (-5 < 10 in signed comparison)
        uint32_t instr_word = 0x00B54463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1008); // Branch taken
    }

    SECTION("BLTU unsigned comparison")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, static_cast<uint32_t>(-5)); // Large unsigned value
        machine.writeRegister(11, 10);

        // BLTU x10, x11, 8 (0xFFFFFFFB > 10 in unsigned)
        uint32_t instr_word = 0x00B56463;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x1004); // Branch not taken
    }

    SECTION("Backward branch")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0);
        machine.writeRegister(11, 0);

        // BEQ x10, x11, -8 (backward branch)
        uint32_t instr_word = 0xFEB50CE3;
        BInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x0FF8); // Branch backward
    }
}

TEST_CASE("Shift operation edge cases", "[edge_cases][shifts]")
{
    SECTION("SLL shift by 0")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0x12345678);
        machine.writeRegister(11, 0); // Shift amount 0

        // SLL x5, x10, x11
        uint32_t instr_word = 0x00B512B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0x12345678); // No change
    }

    SECTION("SLL shift by 31")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 1);
        machine.writeRegister(11, 31); // Shift amount 31

        // SLL x5, x10, x11
        uint32_t instr_word = 0x00B512B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0x80000000);
    }

    SECTION("SRL logical shift right by 31")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0x80000000);
        machine.writeRegister(11, 31);

        // SRL x5, x10, x11
        uint32_t instr_word = 0x00B552B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 1);
    }

    SECTION("SRA arithmetic shift right preserves sign")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0x80000000); // Negative number
        machine.writeRegister(11, 1);

        // SRA x5, x10, x11
        uint32_t instr_word = 0x40B552B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xC0000000); // Sign bit preserved
    }

    SECTION("SLLI immediate shift left")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0x00000001);

        // SLLI x5, x10, 16
        uint32_t instr_word = 0x01051293;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0x00010000);
    }

    SECTION("SRLI immediate logical right shift")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0x80000000);

        // SRLI x5, x10, 16
        uint32_t instr_word = 0x01055293;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0x00008000);
    }

    SECTION("SRAI immediate arithmetic right shift")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0x80000000);

        // SRAI x5, x10, 16
        uint32_t instr_word = 0x41055293;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xFFFF8000); // Sign extended
    }
}

TEST_CASE("Logical operation edge cases", "[edge_cases][logical]")
{
    SECTION("AND with all zeros")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0xFFFFFFFF);
        machine.writeRegister(11, 0x00000000);

        // AND x5, x10, x11
        uint32_t instr_word = 0x00B572B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0);
    }

    SECTION("OR with all ones")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0x12345678);
        machine.writeRegister(11, 0xFFFFFFFF);

        // OR x5, x10, x11
        uint32_t instr_word = 0x00B562B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xFFFFFFFF);
    }

    SECTION("XOR with itself")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0x12345678);

        // XOR x5, x10, x10
        uint32_t instr_word = 0x00A542B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0); // x XOR x = 0
    }
}

TEST_CASE("Comparison edge cases", "[edge_cases][comparison]")
{
    SECTION("SLT with equal values")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 42);
        machine.writeRegister(11, 42);

        // SLT x5, x10, x11
        uint32_t instr_word = 0x00B522B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0); // Not less than
    }

    SECTION("SLT signed comparison negative vs positive")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, static_cast<uint32_t>(-1));
        machine.writeRegister(11, 0);

        // SLT x5, x10, x11 (-1 < 0 in signed)
        uint32_t instr_word = 0x00B522B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 1); // -1 < 0
    }

    SECTION("SLTU unsigned comparison")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, static_cast<uint32_t>(-1));
        machine.writeRegister(11, 0);

        // SLTU x5, x10, x11 (0xFFFFFFFF > 0 in unsigned)
        uint32_t instr_word = 0x00B532B3;
        RInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0); // Not less than
    }

    SECTION("SLTI immediate signed comparison")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 5);

        // SLTI x5, x10, 10
        uint32_t instr_word = 0x00A52293;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 1); // 5 < 10
    }

    SECTION("SLTIU immediate unsigned comparison")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, static_cast<uint32_t>(-1));

        // SLTIU x5, x10, 10
        uint32_t instr_word = 0x00A53293;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0); // 0xFFFFFFFF > 10
    }
}

TEST_CASE("Jump instruction edge cases", "[edge_cases][jumps]")
{
    SECTION("JALR clears least significant bit")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 0x2001); // Odd address

        // JALR x1, 0(x10)
        uint32_t instr_word = 0x00050067;
        IInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.getPC() == 0x2000); // LSB cleared
    }
}

TEST_CASE("Upper immediate edge cases", "[edge_cases][upper_imm]")
{
    SECTION("LUI loads upper 20 bits")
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

    SECTION("AUIPC adds PC to upper immediate")
    {
        Machine machine;
        machine.setPC(0x1000);

        // AUIPC x5, 0x1
        uint32_t instr_word = 0x00001297;
        UInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0x2000); // 0x1000 + 0x1000
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("LUI with max immediate")
    {
        Machine machine;
        machine.setPC(0x1000);

        // LUI x5, 0xFFFFF
        uint32_t instr_word = 0xFFFFF2B7;
        UInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readRegister(5) == 0xFFFFF000);
    }
}

TEST_CASE("Store instruction variants", "[edge_cases][stores]")
{
    SECTION("SB stores single byte")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(0, 0);
        machine.writeRegister(10, 100);
        machine.writeRegister(11, 0x12345678);

        // SB x11, 0(x10)
        uint32_t instr_word = 0x00B50023;
        SInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readMemoryByte(100) == 0x78); // Only low byte stored
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SH stores halfword")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(0, 0);
        machine.writeRegister(10, 100);
        machine.writeRegister(11, 0x12345678);

        // SH x11, 0(x10)
        uint32_t instr_word = 0x00B51023;
        SInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readMemoryByte(100) == 0x78);
        REQUIRE(machine.readMemoryByte(101) == 0x56); // Low halfword stored
        REQUIRE(machine.getPC() == 0x1004);
    }

    SECTION("SW with offset")
    {
        Machine machine;
        machine.setPC(0x1000);
        machine.writeRegister(10, 100);
        machine.writeRegister(11, 0xDEADBEEF);

        // SW x11, 4(x10)
        uint32_t instr_word = 0x00B52223;
        SInstruction instr(instr_word);
        instr.execute(machine);

        REQUIRE(machine.readMemoryByte(104) == 0xEF);
        REQUIRE(machine.readMemoryByte(105) == 0xBE);
        REQUIRE(machine.readMemoryByte(106) == 0xAD);
        REQUIRE(machine.readMemoryByte(107) == 0xDE);
    }
}
