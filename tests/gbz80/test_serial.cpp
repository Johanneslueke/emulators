#include "../catch2/catch_amalgamated.hpp"
#include "../../src/gbz80/GBSerial.hpp"

using namespace GBZ80;

TEST_CASE("Serial - Initialization", "[gbz80][serial]")
{
    GBSerial serial;

    SECTION("Initial state")
    {
        REQUIRE(serial.readSB() == 0x00);
        // SC reads with bits 6-1 as 1
        uint8_t sc = serial.readSC();
        REQUIRE((sc & 0x7E) == 0x7E); // Bits 6-1 should be 1
        REQUIRE(!serial.isInterruptPending());
    }

    SECTION("Reset state after operations")
    {
        serial.writeSB(0x42);
        serial.writeSC(0x81); // Start transfer with internal clock

        serial.reset();

        REQUIRE(serial.readSB() == 0x00);
        REQUIRE(!serial.isInterruptPending());
    }
}

TEST_CASE("Serial - SB Register (0xFF01)", "[gbz80][serial]")
{
    GBSerial serial;

    SECTION("SB read/write")
    {
        serial.writeSB(0xA5);
        REQUIRE(serial.readSB() == 0xA5);

        serial.writeSB(0x42);
        REQUIRE(serial.readSB() == 0x42);

        serial.writeSB(0xFF);
        REQUIRE(serial.readSB() == 0xFF);
    }

    SECTION("SB initial value is 0")
    {
        REQUIRE(serial.readSB() == 0x00);
    }
}

TEST_CASE("Serial - SC Register (0xFF02)", "[gbz80][serial]")
{
    GBSerial serial;

    SECTION("SC read/write preserves only bits 7, 1, and 0")
    {
        // Write all bits set
        serial.writeSC(0xFF);
        uint8_t sc = serial.readSC();

        // Bits 6-2 should always be 1 when read
        REQUIRE((sc & 0x7C) == 0x7C);

        // Bit 7 (transfer flag), bit 1 (speed), bit 0 (clock) should be writable
        REQUIRE((sc & 0x80) == 0x80); // Transfer flag set
        REQUIRE((sc & 0x01) == 0x01); // Internal clock set
    }

    SECTION("SC bits 6-2 always read as 1")
    {
        serial.writeSC(0x00);
        uint8_t sc = serial.readSC();
        REQUIRE((sc & 0x7C) == 0x7C);
    }

    SECTION("SC bit 7 (transfer flag)")
    {
        // Clear transfer flag
        serial.writeSC(0x01); // Internal clock, no transfer
        REQUIRE((serial.readSC() & 0x80) == 0x00);

        // Set transfer flag
        serial.writeSC(0x81); // Internal clock + transfer
        REQUIRE((serial.readSC() & 0x80) == 0x80);
    }

    SECTION("SC bit 0 (clock source)")
    {
        // External clock
        serial.writeSC(0x00);
        REQUIRE((serial.readSC() & 0x01) == 0x00);

        // Internal clock
        serial.writeSC(0x01);
        REQUIRE((serial.readSC() & 0x01) == 0x01);
    }

    SECTION("SC bit 1 (speed - CGB only)")
    {
        // Normal speed
        serial.writeSC(0x00);
        REQUIRE((serial.readSC() & 0x02) == 0x00);

        // Fast speed
        serial.writeSC(0x02);
        REQUIRE((serial.readSC() & 0x02) == 0x02);
    }
}

TEST_CASE("Serial - Transfer Initiation", "[gbz80][serial]")
{
    GBSerial serial;

    SECTION("Transfer starts when bit 7 set with internal clock")
    {
        serial.writeSB(0x55);

        // Set transfer flag and internal clock
        serial.writeSC(0x81);

        uint8_t sc = serial.readSC();
        REQUIRE((sc & 0x80) == 0x80); // Transfer flag set
        REQUIRE((sc & 0x01) == 0x01); // Internal clock
    }

    SECTION("Transfer does not start with external clock")
    {
        serial.writeSB(0x55);

        // Set transfer flag but use external clock
        serial.writeSC(0x80); // Transfer flag, external clock

        // Transfer should be set but won't proceed (external clock control)
        REQUIRE((serial.readSC() & 0x80) == 0x80);
        REQUIRE((serial.readSC() & 0x01) == 0x00);
    }
}

TEST_CASE("Serial - Transfer Operation", "[gbz80][serial]")
{
    GBSerial serial;

    SECTION("Transfer with internal clock completes after enough cycles")
    {
        serial.writeSB(0x00);
        serial.writeSC(0x81); // Start transfer with internal clock

        REQUIRE(!serial.isInterruptPending());

        // Step through transfer (512 cycles per bit * 8 bits = 4096 cycles total)
        for (int i = 0; i < 4096; i++)
        {
            serial.step(1);
        }

        // Transfer should complete
        REQUIRE(serial.isInterruptPending());

        // Transfer flag should be cleared
        REQUIRE((serial.readSC() & 0x80) == 0x00);
    }

    SECTION("Transfer shifts in 0xFF when not connected")
    {
        serial.writeSB(0x00);
        serial.writeSC(0x81); // Start transfer

        // Complete transfer
        for (int i = 0; i < 4096; i++)
        {
            serial.step(1);
        }

        // When not connected, receiving 0xFF (all bits high)
        REQUIRE(serial.readSB() == 0xFF);
    }

    SECTION("Transfer with SB = 0x55 shifts correctly")
    {
        serial.writeSB(0x55); // 01010101
        serial.writeSC(0x81); // Start transfer

        // Complete transfer
        for (int i = 0; i < 4096; i++)
        {
            serial.step(1);
        }

        // After shifting out 0x55 and shifting in 0xFF
        // Result: 0xFF (since we simulate receiving 0xFF from disconnected device)
        REQUIRE(serial.readSB() == 0xFF);
    }
}

TEST_CASE("Serial - Transfer Speed", "[gbz80][serial]")
{
    GBSerial serial;

    SECTION("Normal speed transfer (8192 Hz)")
    {
        serial.writeSB(0x00);
        serial.writeSC(0x81); // Internal clock, normal speed, start

        // Normal speed: 512 cycles per bit
        // After 511 cycles, should not complete first bit
        for (int i = 0; i < 511; i++)
        {
            serial.step(1);
        }
        REQUIRE(!serial.isInterruptPending());

        // At 512 cycles, first bit completes
        serial.step(1);
        // But transfer not complete yet (need 8 bits)
        REQUIRE(!serial.isInterruptPending());

        // Complete remaining 7 bits (7 * 512 = 3584 cycles)
        for (int i = 0; i < 3584; i++)
        {
            serial.step(1);
        }

        // Now transfer should be complete
        REQUIRE(serial.isInterruptPending());
    }

    SECTION("Fast speed transfer (262144 Hz - CGB only)")
    {
        serial.writeSB(0x00);
        serial.writeSC(0x83); // Internal clock, fast speed, start

        // Fast speed: 16 cycles per bit
        // 8 bits * 16 cycles = 128 cycles total
        for (int i = 0; i < 128; i++)
        {
            serial.step(1);
        }

        // Transfer should complete
        REQUIRE(serial.isInterruptPending());
    }
}

TEST_CASE("Serial - Interrupt Generation", "[gbz80][serial]")
{
    GBSerial serial;

    SECTION("Transfer completion generates interrupt")
    {
        serial.writeSB(0x00);
        serial.writeSC(0x81);

        REQUIRE(!serial.isInterruptPending());

        // Complete transfer
        for (int i = 0; i < 4096; i++)
        {
            serial.step(1);
        }

        REQUIRE(serial.isInterruptPending());
    }

    SECTION("Interrupt can be cleared")
    {
        serial.writeSB(0x00);
        serial.writeSC(0x81);

        // Complete transfer
        for (int i = 0; i < 4096; i++)
        {
            serial.step(1);
        }

        REQUIRE(serial.isInterruptPending());

        serial.clearInterruptPending();
        REQUIRE(!serial.isInterruptPending());
    }

    SECTION("Multiple transfers generate multiple interrupts")
    {
        // First transfer
        serial.writeSB(0x00);
        serial.writeSC(0x81);

        for (int i = 0; i < 4096; i++)
        {
            serial.step(1);
        }

        REQUIRE(serial.isInterruptPending());
        serial.clearInterruptPending();

        // Second transfer
        serial.writeSB(0xFF);
        serial.writeSC(0x81);

        for (int i = 0; i < 4096; i++)
        {
            serial.step(1);
        }

        REQUIRE(serial.isInterruptPending());
    }
}

TEST_CASE("Serial - External Clock Mode", "[gbz80][serial]")
{
    GBSerial serial;

    SECTION("External clock transfers don't progress with step")
    {
        serial.writeSB(0x55);
        serial.writeSC(0x80); // Transfer with external clock

        // Step many cycles
        for (int i = 0; i < 10000; i++)
        {
            serial.step(1);
        }

        // Transfer should not complete (waiting for external clock)
        REQUIRE(!serial.isInterruptPending());

        // Transfer flag should still be set
        REQUIRE((serial.readSC() & 0x80) == 0x80);
    }
}

TEST_CASE("Serial - Large Step Counts", "[gbz80][serial]")
{
    GBSerial serial;

    SECTION("Large single step completes transfer")
    {
        serial.writeSB(0x00);
        serial.writeSC(0x81);

        // Step entire transfer at once
        serial.step(4096);

        REQUIRE(serial.isInterruptPending());
        REQUIRE((serial.readSC() & 0x80) == 0x00); // Transfer complete
    }

    SECTION("Step larger than needed completes transfer")
    {
        serial.writeSB(0x00);
        serial.writeSC(0x81);

        // Step more than needed
        serial.step(10000);

        REQUIRE(serial.isInterruptPending());
    }
}

TEST_CASE("Serial - Mid-Transfer Cancel", "[gbz80][serial]")
{
    GBSerial serial;

    SECTION("Clearing transfer flag stops transfer")
    {
        serial.writeSB(0x00);
        serial.writeSC(0x81); // Start transfer

        // Step partially through transfer
        for (int i = 0; i < 1000; i++)
        {
            serial.step(1);
        }

        REQUIRE(!serial.isInterruptPending());

        // Clear transfer flag
        serial.writeSC(0x01); // Keep internal clock, clear transfer flag

        // Step more cycles
        for (int i = 0; i < 5000; i++)
        {
            serial.step(1);
        }

        // Transfer should not complete
        REQUIRE(!serial.isInterruptPending());
    }
}

TEST_CASE("Serial - Edge Cases", "[gbz80][serial]")
{
    GBSerial serial;

    SECTION("Reading SB during transfer")
    {
        serial.writeSB(0xAA);
        serial.writeSC(0x81);

        // Partially complete transfer
        for (int i = 0; i < 2048; i++)
        {
            serial.step(1);
        }

        // SB should have changed (bits shifted)
        uint8_t sb_mid = serial.readSB();
        // After 4 bits shifted, expecting some change
        REQUIRE(sb_mid != 0xAA);
    }

    SECTION("Writing SB during transfer")
    {
        serial.writeSB(0x00);
        serial.writeSC(0x81);

        // Partially complete transfer
        for (int i = 0; i < 1000; i++)
        {
            serial.step(1);
        }

        // Write new value to SB
        serial.writeSB(0xFF);
        REQUIRE(serial.readSB() == 0xFF);
    }

    SECTION("Restarting transfer before completion")
    {
        serial.writeSB(0x00);
        serial.writeSC(0x81);

        // Partially complete
        for (int i = 0; i < 1000; i++)
        {
            serial.step(1);
        }

        // Restart by writing SC again
        serial.writeSB(0x55);
        serial.writeSC(0x81);

        // Complete new transfer
        for (int i = 0; i < 4096; i++)
        {
            serial.step(1);
        }

        REQUIRE(serial.isInterruptPending());
    }
}

TEST_CASE("Serial - No Transfer When Disabled", "[gbz80][serial]")
{
    GBSerial serial;

    SECTION("Stepping without transfer start does nothing")
    {
        serial.writeSB(0x55);
        // Don't set transfer flag

        for (int i = 0; i < 10000; i++)
        {
            serial.step(1);
        }

        REQUIRE(!serial.isInterruptPending());
        REQUIRE(serial.readSB() == 0x55); // SB unchanged
    }
}
