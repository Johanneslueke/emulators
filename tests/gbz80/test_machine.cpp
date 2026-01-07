#include "../catch2/catch_amalgamated.hpp"
#include "../../src/gbz80/Machine.hpp"

TEST_CASE("GBMachine - Register Access", "[gbmachine]")
{
    GBMachine machine;

    SECTION("8-bit register read/write")
    {
        machine.setA(0x12);
        REQUIRE(machine.getA() == 0x12);

        machine.setB(0x34);
        REQUIRE(machine.getB() == 0x34);

        machine.setC(0x56);
        REQUIRE(machine.getC() == 0x56);

        machine.setD(0x78);
        REQUIRE(machine.getD() == 0x78);

        machine.setE(0x9A);
        REQUIRE(machine.getE() == 0x9A);

        machine.setH(0xBC);
        REQUIRE(machine.getH() == 0xBC);

        machine.setL(0xDE);
        REQUIRE(machine.getL() == 0xDE);
    }

    SECTION("Flag register masks lower 4 bits")
    {
        machine.setF(0xFF);
        REQUIRE(machine.getF() == 0xF0);

        machine.setF(0x0F);
        REQUIRE(machine.getF() == 0x00);

        machine.setF(0xA5);
        REQUIRE(machine.getF() == 0xA0);
    }

    SECTION("16-bit register pair read/write")
    {
        machine.setAF(0x1234);
        REQUIRE(machine.getAF() == 0x1230); // F lower nibble masked
        REQUIRE(machine.getA() == 0x12);
        REQUIRE(machine.getF() == 0x30);

        machine.setBC(0x5678);
        REQUIRE(machine.getBC() == 0x5678);
        REQUIRE(machine.getB() == 0x56);
        REQUIRE(machine.getC() == 0x78);

        machine.setDE(0x9ABC);
        REQUIRE(machine.getDE() == 0x9ABC);
        REQUIRE(machine.getD() == 0x9A);
        REQUIRE(machine.getE() == 0xBC);

        machine.setHL(0xDEF0);
        REQUIRE(machine.getHL() == 0xDEF0);
        REQUIRE(machine.getH() == 0xDE);
        REQUIRE(machine.getL() == 0xF0);
    }

    SECTION("16-bit registers from individual 8-bit writes")
    {
        machine.setB(0x12);
        machine.setC(0x34);
        REQUIRE(machine.getBC() == 0x1234);

        machine.setH(0xAB);
        machine.setL(0xCD);
        REQUIRE(machine.getHL() == 0xABCD);
    }
}

TEST_CASE("GBMachine - Flag Operations", "[gbmachine]")
{
    GBMachine machine;

    SECTION("Zero flag")
    {
        REQUIRE(machine.getZeroFlag() == false);

        machine.setZeroFlag(true);
        REQUIRE(machine.getZeroFlag() == true);
        REQUIRE((machine.getF() & 0x80) == 0x80);

        machine.setZeroFlag(false);
        REQUIRE(machine.getZeroFlag() == false);
        REQUIRE((machine.getF() & 0x80) == 0x00);
    }

    SECTION("Subtract flag")
    {
        REQUIRE(machine.getSubtractFlag() == false);

        machine.setSubtractFlag(true);
        REQUIRE(machine.getSubtractFlag() == true);
        REQUIRE((machine.getF() & 0x40) == 0x40);

        machine.setSubtractFlag(false);
        REQUIRE(machine.getSubtractFlag() == false);
    }

    SECTION("Half carry flag")
    {
        REQUIRE(machine.getHalfCarryFlag() == false);

        machine.setHalfCarryFlag(true);
        REQUIRE(machine.getHalfCarryFlag() == true);
        REQUIRE((machine.getF() & 0x20) == 0x20);

        machine.setHalfCarryFlag(false);
        REQUIRE(machine.getHalfCarryFlag() == false);
    }

    SECTION("Carry flag")
    {
        REQUIRE(machine.getCarryFlag() == false);

        machine.setCarryFlag(true);
        REQUIRE(machine.getCarryFlag() == true);
        REQUIRE((machine.getF() & 0x10) == 0x10);

        machine.setCarryFlag(false);
        REQUIRE(machine.getCarryFlag() == false);
    }

    SECTION("Multiple flags")
    {
        machine.setZeroFlag(true);
        machine.setCarryFlag(true);

        REQUIRE(machine.getZeroFlag() == true);
        REQUIRE(machine.getCarryFlag() == true);
        REQUIRE(machine.getSubtractFlag() == false);
        REQUIRE(machine.getHalfCarryFlag() == false);
        REQUIRE(machine.getF() == 0x90);
    }
}

TEST_CASE("GBMachine - Special Registers", "[gbmachine]")
{
    GBMachine machine;

    SECTION("Program Counter")
    {
        REQUIRE(machine.getPC() == 0x0100); // Default start

        machine.setPC(0x1234);
        REQUIRE(machine.getPC() == 0x1234);

        machine.setPC(0xFFFF);
        REQUIRE(machine.getPC() == 0xFFFF);
    }

    SECTION("Stack Pointer")
    {
        REQUIRE(machine.getSP() == 0xFFFE); // Default

        machine.setSP(0x1234);
        REQUIRE(machine.getSP() == 0x1234);

        machine.setSP(0xC000);
        REQUIRE(machine.getSP() == 0xC000);
    }
}

TEST_CASE("GBMachine - Interrupts", "[gbmachine]")
{
    GBMachine machine;

    SECTION("Interrupt Master Enable")
    {
        REQUIRE(machine.getIME() == false);

        machine.setIME(true);
        REQUIRE(machine.getIME() == true);

        machine.setIME(false);
        REQUIRE(machine.getIME() == false);
    }

    SECTION("Interrupt Enable register")
    {
        machine.setIE(0x1F);
        REQUIRE(machine.getIE() == 0x1F);

        machine.setIE(0x00);
        REQUIRE(machine.getIE() == 0x00);
    }

    SECTION("Interrupt Flag register")
    {
        machine.setIF(0x00);
        REQUIRE(machine.getIF() == 0x00);

        machine.requestInterrupt(GBInterrupt::VBLANK);
        REQUIRE(machine.getIF() == 0x01);

        machine.requestInterrupt(GBInterrupt::TIMER);
        REQUIRE(machine.getIF() == 0x05);
    }

    SECTION("Interrupt pending check")
    {
        machine.setIE(0x01); // Enable VBlank
        machine.setIF(0x00);
        REQUIRE(machine.hasInterruptPending() == false);

        machine.requestInterrupt(GBInterrupt::VBLANK);
        REQUIRE(machine.hasInterruptPending() == true);

        machine.setIE(0x00); // Disable all
        REQUIRE(machine.hasInterruptPending() == false);
    }

    SECTION("Interrupt priority")
    {
        machine.setIE(0x1F); // Enable all
        machine.setIF(0x1F); // Request all

        // VBlank has highest priority
        REQUIRE(machine.getHighestPriorityInterrupt() == GBInterrupt::VBLANK);

        machine.setIF(0x1E); // Clear VBlank
        REQUIRE(machine.getHighestPriorityInterrupt() == GBInterrupt::LCD_STAT);

        machine.setIF(0x1C); // Clear LCD
        REQUIRE(machine.getHighestPriorityInterrupt() == GBInterrupt::TIMER);

        machine.setIF(0x18); // Clear Timer
        REQUIRE(machine.getHighestPriorityInterrupt() == GBInterrupt::SERIAL);

        machine.setIF(0x10); // Clear Serial
        REQUIRE(machine.getHighestPriorityInterrupt() == GBInterrupt::JOYPAD);
    }
}

TEST_CASE("GBMachine - CPU State", "[gbmachine]")
{
    GBMachine machine;

    SECTION("Halted state")
    {
        REQUIRE(machine.isHalted() == false);

        machine.setHalted(true);
        REQUIRE(machine.isHalted() == true);

        machine.setHalted(false);
        REQUIRE(machine.isHalted() == false);
    }

    SECTION("Stopped state")
    {
        REQUIRE(machine.isStopped() == false);

        machine.setStopped(true);
        REQUIRE(machine.isStopped() == true);

        machine.setStopped(false);
        REQUIRE(machine.isStopped() == false);
    }
}

TEST_CASE("GBMachine - Cycle Management", "[gbmachine]")
{
    GBMachine machine;

    SECTION("Cycle counting")
    {
        REQUIRE(machine.getCycles() == 0);

        machine.advanceCycles(4);
        REQUIRE(machine.getCycles() == 4);

        machine.advanceCycles(8);
        REQUIRE(machine.getCycles() == 12);

        machine.resetCycles();
        REQUIRE(machine.getCycles() == 0);
    }
}

TEST_CASE("GBMachine - GBC Features", "[gbmachine]")
{
    GBMachine machine;

    SECTION("Double speed mode")
    {
        REQUIRE(machine.isDoubleSpeed() == false);

        machine.setDoubleSpeed(true);
        REQUIRE(machine.isDoubleSpeed() == true);

        machine.setDoubleSpeed(false);
        REQUIRE(machine.isDoubleSpeed() == false);
    }
}

TEST_CASE("GBMachine - Copy Operations", "[gbmachine]")
{
    GBMachine machine1;
    machine1.setA(0x42);
    machine1.setBC(0x1234);
    machine1.setPC(0x5678);
    machine1.setZeroFlag(true);
    machine1.advanceCycles(100);

    SECTION("Copy constructor")
    {
        GBMachine machine2(machine1);

        REQUIRE(machine2.getA() == 0x42);
        REQUIRE(machine2.getBC() == 0x1234);
        REQUIRE(machine2.getPC() == 0x5678);
        REQUIRE(machine2.getZeroFlag() == true);
        REQUIRE(machine2.getCycles() == 100);
    }

    SECTION("Copy assignment")
    {
        GBMachine machine2;
        machine2 = machine1;

        REQUIRE(machine2.getA() == 0x42);
        REQUIRE(machine2.getBC() == 0x1234);
        REQUIRE(machine2.getPC() == 0x5678);
        REQUIRE(machine2.getZeroFlag() == true);
        REQUIRE(machine2.getCycles() == 100);
    }
}
