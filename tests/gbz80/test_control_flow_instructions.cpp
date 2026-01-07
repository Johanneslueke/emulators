#define CATCH_CONFIG_MAIN
#include "../../tests/catch2/catch_amalgamated.hpp"
#include "../src/gbz80/instructions/ControlFlowInstructions.hpp"
#include "../src/gbz80/Machine.hpp"
#include "../src/gbz80/Memory.hpp"

TEST_CASE("JP nn - Unconditional jump", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setPC(0x0100);

    JP_NN instr(0xC050);
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(machine.getPC() == 0xC050);
    REQUIRE(cycles == 16);
    REQUIRE(instr.size() == 3);
    REQUIRE(instr.mnemonic() == "JP $c050");
}

TEST_CASE("JP cc,nn - Conditional jump", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("JP Z - condition true")
    {
        machine.setPC(0x0100);
        machine.setZeroFlag(true);

        JP_CC_NN instr(GBCondition::Z, 0x0200);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x0200);
        REQUIRE(cycles == 16);
    }

    SECTION("JP Z - condition false")
    {
        machine.setPC(0x0100);
        machine.setZeroFlag(false);

        JP_CC_NN instr(GBCondition::Z, 0x0200);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x0100); // No jump
        REQUIRE(cycles == 12);
    }

    SECTION("JP NZ - condition true")
    {
        machine.setPC(0x0100);
        machine.setZeroFlag(false);

        JP_CC_NN instr(GBCondition::NZ, 0x0300);
        instr.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x0300);
    }

    SECTION("JP C - condition true")
    {
        machine.setPC(0x0100);
        machine.setCarryFlag(true);

        JP_CC_NN instr(GBCondition::C, 0x0400);
        instr.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x0400);
    }

    SECTION("JP NC - condition true")
    {
        machine.setPC(0x0100);
        machine.setCarryFlag(false);

        JP_CC_NN instr(GBCondition::NC, 0x0500);
        instr.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x0500);
    }
}

TEST_CASE("JP HL - Jump to HL", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setPC(0x0100);
    machine.setHL(0xC123);

    JP_HL instr;
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(machine.getPC() == 0xC123);
    REQUIRE(cycles == 4);
}

TEST_CASE("JR e - Relative jump", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("JR forward")
    {
        machine.setPC(0x0100);

        JR_E instr(10);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x010A);
        REQUIRE(cycles == 12);
        REQUIRE(instr.size() == 2);
    }

    SECTION("JR backward")
    {
        machine.setPC(0x0100);

        JR_E instr(-5);
        instr.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x00FB);
    }
}

TEST_CASE("JR cc,e - Conditional relative jump", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("JR Z - condition true")
    {
        machine.setPC(0x0100);
        machine.setZeroFlag(true);

        JR_CC_E instr(GBCondition::Z, 20);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x0114);
        REQUIRE(cycles == 12);
    }

    SECTION("JR Z - condition false")
    {
        machine.setPC(0x0100);
        machine.setZeroFlag(false);

        JR_CC_E instr(GBCondition::Z, 20);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x0100); // No jump
        REQUIRE(cycles == 8);
    }

    SECTION("JR NZ - backward jump")
    {
        machine.setPC(0x0100);
        machine.setZeroFlag(false);

        JR_CC_E instr(GBCondition::NZ, -10);
        instr.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x00F6);
    }
}

TEST_CASE("CALL nn - Call subroutine", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setPC(0x0100);
    machine.setSP(0xFFFE);

    CALL_NN instr(0xC050);
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(machine.getPC() == 0xC050);
    REQUIRE(machine.getSP() == 0xFFFC);
    REQUIRE(memory.read(0xFFFC) == 0x00); // Low byte of return address
    REQUIRE(memory.read(0xFFFD) == 0x01); // High byte of return address
    REQUIRE(cycles == 24);
    REQUIRE(instr.size() == 3);
}

TEST_CASE("CALL cc,nn - Conditional call", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("CALL Z - condition true")
    {
        machine.setPC(0x0100);
        machine.setSP(0xFFFE);
        machine.setZeroFlag(true);

        CALL_CC_NN instr(GBCondition::Z, 0x0200);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x0200);
        REQUIRE(machine.getSP() == 0xFFFC);
        REQUIRE(cycles == 24);
    }

    SECTION("CALL Z - condition false")
    {
        machine.setPC(0x0100);
        machine.setSP(0xFFFE);
        machine.setZeroFlag(false);

        CALL_CC_NN instr(GBCondition::Z, 0x0200);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x0100); // No call
        REQUIRE(machine.getSP() == 0xFFFE); // Stack unchanged
        REQUIRE(cycles == 12);
    }
}

TEST_CASE("RET - Return from subroutine", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    // Simulate a return address on the stack
    machine.setSP(0xFFFC);
    memory.write(0xFFFC, 0x34);
    memory.write(0xFFFD, 0x12);

    RET instr;
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(machine.getPC() == 0x1234);
    REQUIRE(machine.getSP() == 0xFFFE);
    REQUIRE(cycles == 16);
}

TEST_CASE("RET cc - Conditional return", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("RET NZ - condition true")
    {
        machine.setSP(0xFFFC);
        machine.setZeroFlag(false);
        memory.write(0xFFFC, 0x50);
        memory.write(0xFFFD, 0xC0);

        RET_CC instr(GBCondition::NZ);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getPC() == 0xC050);
        REQUIRE(machine.getSP() == 0xFFFE);
        REQUIRE(cycles == 20);
    }

    SECTION("RET NZ - condition false")
    {
        machine.setPC(0x0100);
        machine.setSP(0xFFFC);
        machine.setZeroFlag(true);

        RET_CC instr(GBCondition::NZ);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x0100); // No return
        REQUIRE(machine.getSP() == 0xFFFC); // Stack unchanged
        REQUIRE(cycles == 8);
    }
}

TEST_CASE("RETI - Return from interrupt", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setSP(0xFFFC);
    machine.setIME(false);
    memory.write(0xFFFC, 0x00);
    memory.write(0xFFFD, 0x01);

    RETI instr;
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(machine.getPC() == 0x0100);
    REQUIRE(machine.getSP() == 0xFFFE);
    REQUIRE(machine.getIME() == true); // Interrupts enabled
    REQUIRE(cycles == 16);
}

TEST_CASE("RST n - Restart", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("RST 0x00")
    {
        machine.setPC(0x0150);
        machine.setSP(0xFFFE);

        RST instr(0x00);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x0000);
        REQUIRE(machine.getSP() == 0xFFFC);
        REQUIRE(memory.read(0xFFFC) == 0x50);
        REQUIRE(memory.read(0xFFFD) == 0x01);
        REQUIRE(cycles == 16);
    }

    SECTION("RST 0x38")
    {
        machine.setPC(0x0200);
        machine.setSP(0xFFFE);

        RST instr(0x38);
        instr.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x0038);
    }
}

TEST_CASE("CALL and RET - Full subroutine call", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setPC(0x0100);
    machine.setSP(0xFFFE);

    // Call subroutine
    CALL_NN call(0xC050);
    call.execute(machine, memory);

    REQUIRE(machine.getPC() == 0xC050);
    REQUIRE(machine.getSP() == 0xFFFC);

    // Return from subroutine
    RET ret;
    ret.execute(machine, memory);

    REQUIRE(machine.getPC() == 0x0100);
    REQUIRE(machine.getSP() == 0xFFFE);
}

TEST_CASE("NOP - No operation", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setPC(0x0100);
    machine.setA(0x42);

    NOP instr;
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(machine.getPC() == 0x0100); // Unchanged
    REQUIRE(machine.getA() == 0x42);    // Unchanged
    REQUIRE(cycles == 4);
    REQUIRE(instr.size() == 1);
}

TEST_CASE("HALT - Halt CPU", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    REQUIRE(machine.isHalted() == false);

    HALT instr;
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(machine.isHalted() == true);
    REQUIRE(cycles == 4);
}

TEST_CASE("STOP - Stop CPU", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    REQUIRE(machine.isStopped() == false);

    STOP instr;
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(machine.isStopped() == true);
    REQUIRE(cycles == 4);
    REQUIRE(instr.size() == 2);
}

TEST_CASE("DI - Disable interrupts", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setIME(true);

    DI instr;
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(machine.getIME() == false);
    REQUIRE(cycles == 4);
}

TEST_CASE("EI - Enable interrupts", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setIME(false);

    EI instr;
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(machine.getIME() == true);
    REQUIRE(cycles == 4);
}

TEST_CASE("Nested calls", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setPC(0x0100);
    machine.setSP(0xFFFE);

    // First call
    CALL_NN call1(0x0200);
    call1.execute(machine, memory);

    REQUIRE(machine.getPC() == 0x0200);
    REQUIRE(machine.getSP() == 0xFFFC);

    // Nested call
    CALL_NN call2(0x0300);
    call2.execute(machine, memory);

    REQUIRE(machine.getPC() == 0x0300);
    REQUIRE(machine.getSP() == 0xFFFA);

    // Return from nested call
    RET ret1;
    ret1.execute(machine, memory);

    REQUIRE(machine.getPC() == 0x0200);
    REQUIRE(machine.getSP() == 0xFFFC);

    // Return from first call
    RET ret2;
    ret2.execute(machine, memory);

    REQUIRE(machine.getPC() == 0x0100);
    REQUIRE(machine.getSP() == 0xFFFE);
}

TEST_CASE("Jump loops", "[gbz80][instructions][control]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("Infinite loop with JR")
    {
        machine.setPC(0x0150);

        // JR -2 (jump to itself after PC increment)
        JR_E instr(-2);
        instr.execute(machine, memory);

        // Should loop back
        REQUIRE(machine.getPC() == 0x014E);
    }

    SECTION("Conditional loop")
    {
        machine.setPC(0x0100);
        machine.setZeroFlag(false);

        // First iteration - condition true
        JR_CC_E instr1(GBCondition::NZ, -5);
        uint8_t cycles1 = instr1.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x00FB);
        REQUIRE(cycles1 == 12);

        // Second iteration - condition false
        machine.setPC(0x0100);
        machine.setZeroFlag(true);

        uint8_t cycles2 = instr1.execute(machine, memory);

        REQUIRE(machine.getPC() == 0x0100); // Exit loop
        REQUIRE(cycles2 == 8);
    }
}
