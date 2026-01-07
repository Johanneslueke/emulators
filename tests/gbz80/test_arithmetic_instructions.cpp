#define CATCH_CONFIG_MAIN
#include "../../tests/catch2/catch_amalgamated.hpp"
#include "../src/gbz80/instructions/ArithmeticInstructions.hpp"
#include "../src/gbz80/Machine.hpp"
#include "../src/gbz80/Memory.hpp"

TEST_CASE("ADD A,r - Add register to A", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("ADD A,B - Simple addition")
    {
        machine.setA(0x3A);
        machine.setB(0x15);

        ADD_A_R instr(GBRegister::B);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x4F);
        REQUIRE(machine.getZeroFlag() == false);
        REQUIRE(machine.getSubtractFlag() == false);
        REQUIRE(machine.getHalfCarryFlag() == false); // 0xA + 0x5 = 0xF (no carry)
        REQUIRE(machine.getCarryFlag() == false);
        REQUIRE(cycles == 4);
    }

    SECTION("ADD A,C - With carry")
    {
        machine.setA(0xFF);
        machine.setC(0x01);

        ADD_A_R instr(GBRegister::C);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x00);
        REQUIRE(machine.getZeroFlag() == true);
        REQUIRE(machine.getCarryFlag() == true);
        REQUIRE(machine.getHalfCarryFlag() == true);
    }

    SECTION("ADD A,A - Double A")
    {
        machine.setA(0x08);

        ADD_A_R instr(GBRegister::A);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x10);
        REQUIRE(machine.getHalfCarryFlag() == true); // 0x8 + 0x8 = carry from bit 3
    }
}

TEST_CASE("ADD A,n and ADD A,(HL)", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("ADD A,n")
    {
        machine.setA(0x44);

        ADD_A_N instr(0x11);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x55);
        REQUIRE(cycles == 8);
        REQUIRE(instr.mnemonic() == "ADD A,$11");
    }

    SECTION("ADD A,(HL)")
    {
        machine.setA(0x12);
        machine.setHL(0xC000);
        memory.write(0xC000, 0x34);

        ADD_A_HL instr;
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x46);
        REQUIRE(cycles == 8);
    }
}

TEST_CASE("ADC A,r - Add with carry", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("ADC without carry set")
    {
        machine.setA(0x10);
        machine.setB(0x05);
        machine.setCarryFlag(false);

        ADC_A_R instr(GBRegister::B);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x15);
    }

    SECTION("ADC with carry set")
    {
        machine.setA(0x10);
        machine.setC(0x05);
        machine.setCarryFlag(true);

        ADC_A_R instr(GBRegister::C);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x16);
        REQUIRE(machine.getCarryFlag() == false);
    }

    SECTION("ADC resulting in overflow")
    {
        machine.setA(0xFF);
        machine.setD(0x00);
        machine.setCarryFlag(true);

        ADC_A_R instr(GBRegister::D);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x00);
        REQUIRE(machine.getZeroFlag() == true);
        REQUIRE(machine.getCarryFlag() == true);
    }
}

TEST_CASE("SUB A,r - Subtract register from A", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("SUB A,B - Simple subtraction")
    {
        machine.setA(0x3E);
        machine.setB(0x0F);

        SUB_A_R instr(GBRegister::B);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x2F);
        REQUIRE(machine.getZeroFlag() == false);
        REQUIRE(machine.getSubtractFlag() == true);
        REQUIRE(machine.getHalfCarryFlag() == true);
        REQUIRE(machine.getCarryFlag() == false);
        REQUIRE(cycles == 4);
    }

    SECTION("SUB A,C - Result is zero")
    {
        machine.setA(0x42);
        machine.setC(0x42);

        SUB_A_R instr(GBRegister::C);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x00);
        REQUIRE(machine.getZeroFlag() == true);
        REQUIRE(machine.getSubtractFlag() == true);
    }

    SECTION("SUB A,D - With borrow")
    {
        machine.setA(0x10);
        machine.setD(0x20);

        SUB_A_R instr(GBRegister::D);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0xF0);
        REQUIRE(machine.getCarryFlag() == true);
    }
}

TEST_CASE("SBC A,r - Subtract with carry", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("SBC without carry")
    {
        machine.setA(0x3B);
        machine.setB(0x2A);
        machine.setCarryFlag(false);

        SBC_A_R instr(GBRegister::B);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x11);
        REQUIRE(machine.getSubtractFlag() == true);
    }

    SECTION("SBC with carry set")
    {
        machine.setA(0x3B);
        machine.setC(0x2A);
        machine.setCarryFlag(true);

        SBC_A_R instr(GBRegister::C);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x10);
    }
}

TEST_CASE("AND A,r - Logical AND", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("AND A,B")
    {
        machine.setA(0b11110000);
        machine.setB(0b10101010);

        AND_A_R instr(GBRegister::B);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0b10100000);
        REQUIRE(machine.getZeroFlag() == false);
        REQUIRE(machine.getSubtractFlag() == false);
        REQUIRE(machine.getHalfCarryFlag() == true); // Always set for AND
        REQUIRE(machine.getCarryFlag() == false);
        REQUIRE(cycles == 4);
    }

    SECTION("AND A,C - Result is zero")
    {
        machine.setA(0b11110000);
        machine.setC(0b00001111);

        AND_A_R instr(GBRegister::C);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x00);
        REQUIRE(machine.getZeroFlag() == true);
        REQUIRE(machine.getHalfCarryFlag() == true);
    }
}

TEST_CASE("OR A,r - Logical OR", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("OR A,B")
    {
        machine.setA(0b11110000);
        machine.setB(0b00001111);

        OR_A_R instr(GBRegister::B);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0b11111111);
        REQUIRE(machine.getZeroFlag() == false);
        REQUIRE(machine.getSubtractFlag() == false);
        REQUIRE(machine.getHalfCarryFlag() == false);
        REQUIRE(machine.getCarryFlag() == false);
        REQUIRE(cycles == 4);
    }

    SECTION("OR A,A - Result is zero")
    {
        machine.setA(0x00);

        OR_A_R instr(GBRegister::A);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x00);
        REQUIRE(machine.getZeroFlag() == true);
    }
}

TEST_CASE("XOR A,r - Logical XOR", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("XOR A,B")
    {
        machine.setA(0b11110000);
        machine.setB(0b10101010);

        XOR_A_R instr(GBRegister::B);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0b01011010);
        REQUIRE(machine.getZeroFlag() == false);
        REQUIRE(cycles == 4);
    }

    SECTION("XOR A,A - Clear A")
    {
        machine.setA(0x55);

        XOR_A_R instr(GBRegister::A);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x00);
        REQUIRE(machine.getZeroFlag() == true);
        REQUIRE(machine.getSubtractFlag() == false);
        REQUIRE(machine.getHalfCarryFlag() == false);
        REQUIRE(machine.getCarryFlag() == false);
    }
}

TEST_CASE("CP A,r - Compare", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("CP A,B - A > B")
    {
        machine.setA(0x20);
        machine.setB(0x10);

        CP_A_R instr(GBRegister::B);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x20); // A unchanged
        REQUIRE(machine.getZeroFlag() == false);
        REQUIRE(machine.getSubtractFlag() == true);
        REQUIRE(machine.getCarryFlag() == false);
        REQUIRE(cycles == 4);
    }

    SECTION("CP A,C - A == C")
    {
        machine.setA(0x42);
        machine.setC(0x42);

        CP_A_R instr(GBRegister::C);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x42); // A unchanged
        REQUIRE(machine.getZeroFlag() == true);
        REQUIRE(machine.getCarryFlag() == false);
    }

    SECTION("CP A,D - A < D")
    {
        machine.setA(0x10);
        machine.setD(0x20);

        CP_A_R instr(GBRegister::D);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x10); // A unchanged
        REQUIRE(machine.getZeroFlag() == false);
        REQUIRE(machine.getCarryFlag() == true);
    }
}

TEST_CASE("INC r - Increment register", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("INC B - Simple increment")
    {
        machine.setB(0x42);
        machine.setCarryFlag(true); // Should not be affected

        INC_R instr(GBRegister::B);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getB() == 0x43);
        REQUIRE(machine.getZeroFlag() == false);
        REQUIRE(machine.getSubtractFlag() == false);
        REQUIRE(machine.getHalfCarryFlag() == false);
        REQUIRE(machine.getCarryFlag() == true); // Unchanged
        REQUIRE(cycles == 4);
    }

    SECTION("INC C - Half carry")
    {
        machine.setC(0x0F);

        INC_R instr(GBRegister::C);
        instr.execute(machine, memory);

        REQUIRE(machine.getC() == 0x10);
        REQUIRE(machine.getHalfCarryFlag() == true);
    }

    SECTION("INC D - Zero result")
    {
        machine.setD(0xFF);

        INC_R instr(GBRegister::D);
        instr.execute(machine, memory);

        REQUIRE(machine.getD() == 0x00);
        REQUIRE(machine.getZeroFlag() == true);
        REQUIRE(machine.getHalfCarryFlag() == true);
    }
}

TEST_CASE("INC (HL) - Increment memory", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setHL(0xC000);
    memory.write(0xC000, 0x50);

    INC_HL instr;
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(memory.read(0xC000) == 0x51);
    REQUIRE(machine.getZeroFlag() == false);
    REQUIRE(cycles == 12);
}

TEST_CASE("DEC r - Decrement register", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("DEC B - Simple decrement")
    {
        machine.setB(0x42);

        DEC_R instr(GBRegister::B);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getB() == 0x41);
        REQUIRE(machine.getZeroFlag() == false);
        REQUIRE(machine.getSubtractFlag() == true);
        REQUIRE(machine.getHalfCarryFlag() == false);
        REQUIRE(cycles == 4);
    }

    SECTION("DEC C - Half carry")
    {
        machine.setC(0x10);

        DEC_R instr(GBRegister::C);
        instr.execute(machine, memory);

        REQUIRE(machine.getC() == 0x0F);
        REQUIRE(machine.getHalfCarryFlag() == true);
    }

    SECTION("DEC D - Zero result")
    {
        machine.setD(0x01);

        DEC_R instr(GBRegister::D);
        instr.execute(machine, memory);

        REQUIRE(machine.getD() == 0x00);
        REQUIRE(machine.getZeroFlag() == true);
    }
}

TEST_CASE("ADD HL,rr - Add 16-bit to HL", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("ADD HL,BC")
    {
        machine.setHL(0x1234);
        machine.setBC(0x5678);

        ADD_HL_RR instr(ADD_HL_RR::RegisterPair::BC);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getHL() == 0x68AC);
        REQUIRE(machine.getSubtractFlag() == false);
        REQUIRE(machine.getCarryFlag() == false);
        REQUIRE(cycles == 8);
    }

    SECTION("ADD HL,HL - Double HL")
    {
        machine.setHL(0x8000);

        ADD_HL_RR instr(ADD_HL_RR::RegisterPair::HL);
        instr.execute(machine, memory);

        REQUIRE(machine.getHL() == 0x0000);
        REQUIRE(machine.getCarryFlag() == true);
    }

    SECTION("ADD HL,DE - Half carry")
    {
        machine.setHL(0x0FFF);
        machine.setDE(0x0001);

        ADD_HL_RR instr(ADD_HL_RR::RegisterPair::DE);
        instr.execute(machine, memory);

        REQUIRE(machine.getHL() == 0x1000);
        REQUIRE(machine.getHalfCarryFlag() == true);
    }
}

TEST_CASE("INC rr and DEC rr - 16-bit increment/decrement", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("INC BC")
    {
        machine.setBC(0x1234);

        INC_RR instr(INC_RR::RegisterPair::BC);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getBC() == 0x1235);
        REQUIRE(cycles == 8);
    }

    SECTION("INC SP - Wraparound")
    {
        machine.setSP(0xFFFF);

        INC_RR instr(INC_RR::RegisterPair::SP);
        instr.execute(machine, memory);

        REQUIRE(machine.getSP() == 0x0000);
    }

    SECTION("DEC DE")
    {
        machine.setDE(0x5678);

        DEC_RR instr(DEC_RR::RegisterPair::DE);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getDE() == 0x5677);
        REQUIRE(cycles == 8);
    }

    SECTION("DEC HL - Wraparound")
    {
        machine.setHL(0x0000);

        DEC_RR instr(DEC_RR::RegisterPair::HL);
        instr.execute(machine, memory);

        REQUIRE(machine.getHL() == 0xFFFF);
    }
}

TEST_CASE("ADD SP,e - Add signed to SP", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("ADD SP,positive")
    {
        machine.setSP(0xFFF0);

        ADD_SP_E instr(0x10);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getSP() == 0x0000);
        REQUIRE(machine.getZeroFlag() == false);
        REQUIRE(machine.getSubtractFlag() == false);
        REQUIRE(cycles == 16);
    }

    SECTION("ADD SP,negative")
    {
        machine.setSP(0x0010);

        ADD_SP_E instr(-16);
        instr.execute(machine, memory);

        REQUIRE(machine.getSP() == 0x0000);
    }
}

TEST_CASE("LD HL,SP+e", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("LD HL,SP+positive")
    {
        machine.setSP(0xFFF8);

        LD_HL_SP_E instr(0x02);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getHL() == 0xFFFA);
        REQUIRE(machine.getSP() == 0xFFF8); // SP unchanged
        REQUIRE(cycles == 12);
    }

    SECTION("LD HL,SP+negative")
    {
        machine.setSP(0x0010);

        LD_HL_SP_E instr(-4);
        instr.execute(machine, memory);

        REQUIRE(machine.getHL() == 0x000C);
        REQUIRE(machine.getSP() == 0x0010); // SP unchanged
    }
}

TEST_CASE("DAA - Decimal Adjust Accumulator", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("DAA after ADD - No correction needed")
    {
        machine.setA(0x12);
        machine.setSubtractFlag(false);
        machine.setHalfCarryFlag(false);
        machine.setCarryFlag(false);

        DAA instr;
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x12);
    }

    SECTION("DAA after ADD - Correction needed")
    {
        machine.setA(0x9A); // After adding 0x09 + 0x91
        machine.setSubtractFlag(false);
        machine.setHalfCarryFlag(false);
        machine.setCarryFlag(false);

        DAA instr;
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x00);
        REQUIRE(machine.getCarryFlag() == true);
        REQUIRE(machine.getZeroFlag() == true);
    }
}

TEST_CASE("CPL - Complement A", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setA(0b10101010);

    CPL instr;
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(machine.getA() == 0b01010101);
    REQUIRE(machine.getSubtractFlag() == true);
    REQUIRE(machine.getHalfCarryFlag() == true);
    REQUIRE(cycles == 4);
}

TEST_CASE("CCF - Complement Carry Flag", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("CCF when carry is set")
    {
        machine.setCarryFlag(true);

        CCF instr;
        instr.execute(machine, memory);

        REQUIRE(machine.getCarryFlag() == false);
        REQUIRE(machine.getSubtractFlag() == false);
        REQUIRE(machine.getHalfCarryFlag() == false);
    }

    SECTION("CCF when carry is clear")
    {
        machine.setCarryFlag(false);

        CCF instr;
        instr.execute(machine, memory);

        REQUIRE(machine.getCarryFlag() == true);
    }
}

TEST_CASE("SCF - Set Carry Flag", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setCarryFlag(false);

    SCF instr;
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(machine.getCarryFlag() == true);
    REQUIRE(machine.getSubtractFlag() == false);
    REQUIRE(machine.getHalfCarryFlag() == false);
    REQUIRE(cycles == 4);
}

TEST_CASE("Arithmetic immediate operations", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("SUB A,n")
    {
        machine.setA(0x50);

        SUB_A_N instr(0x20);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x30);
        REQUIRE(machine.getSubtractFlag() == true);
    }

    SECTION("AND A,n")
    {
        machine.setA(0xFF);

        AND_A_N instr(0xF0);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0xF0);
        REQUIRE(machine.getHalfCarryFlag() == true);
    }

    SECTION("OR A,n")
    {
        machine.setA(0x0F);

        OR_A_N instr(0xF0);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0xFF);
    }

    SECTION("XOR A,n")
    {
        machine.setA(0xFF);

        XOR_A_N instr(0xFF);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x00);
        REQUIRE(machine.getZeroFlag() == true);
    }

    SECTION("CP A,n")
    {
        machine.setA(0x10);

        CP_A_N instr(0x10);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x10); // Unchanged
        REQUIRE(machine.getZeroFlag() == true);
    }
}

TEST_CASE("Arithmetic memory operations", "[gbz80][instructions][arithmetic]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setHL(0xC000);
    memory.write(0xC000, 0x22);

    SECTION("SUB A,(HL)")
    {
        machine.setA(0x33);

        SUB_A_HL instr;
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x11);
    }

    SECTION("AND A,(HL)")
    {
        machine.setA(0xFF);

        AND_A_HL instr;
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x22);
    }

    SECTION("OR A,(HL)")
    {
        machine.setA(0x11);

        OR_A_HL instr;
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x33);
    }

    SECTION("XOR A,(HL)")
    {
        machine.setA(0x22);

        XOR_A_HL instr;
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x00);
        REQUIRE(machine.getZeroFlag() == true);
    }

    SECTION("CP A,(HL)")
    {
        machine.setA(0x22);

        CP_A_HL instr;
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x22);
        REQUIRE(machine.getZeroFlag() == true);
    }

    SECTION("DEC (HL)")
    {
        DEC_HL instr;
        instr.execute(machine, memory);

        REQUIRE(memory.read(0xC000) == 0x21);
        REQUIRE(machine.getSubtractFlag() == true);
    }
}
