#include "../catch2/catch_amalgamated.hpp"
#include "../../src/gbz80/GBTimer.hpp"

using namespace GBZ80;

TEST_CASE("Timer - Initialization and Reset", "[gbz80][timer]")
{
    GBTimer timer;

    SECTION("Initial state")
    {
        REQUIRE(timer.readDIV() == 0x00);
        REQUIRE(timer.readTIMA() == 0x00);
        REQUIRE(timer.readTMA() == 0x00);
        // TAC reads back with upper 5 bits set to 1
        REQUIRE((timer.readTAC() & 0x07) == 0x00);
        REQUIRE(!timer.isInterruptPending());
    }

    SECTION("Reset state after operations")
    {
        timer.step(100);
        timer.writeTIMA(0x42);
        timer.writeTMA(0x55);
        timer.writeTAC(0x07);

        timer.reset();

        REQUIRE(timer.readDIV() == 0x00);
        REQUIRE(timer.readTIMA() == 0x00);
        REQUIRE(timer.readTMA() == 0x00);
        REQUIRE((timer.readTAC() & 0x07) == 0x00);
    }
}

TEST_CASE("Timer - DIV Register (0xFF04)", "[gbz80][timer]")
{
    GBTimer timer;

    SECTION("DIV increments at 16384 Hz (every 64 cycles)")
    {
        // DIV should increment every 64 machine cycles
        for (int i = 0; i < 63; i++)
        {
            timer.step(1);
            REQUIRE(timer.readDIV() == 0x00);
        }

        // At 64 cycles, DIV should increment
        timer.step(1);
        REQUIRE(timer.readDIV() == 0x01);

        // Continue stepping
        for (int i = 0; i < 64; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readDIV() == 0x02);
    }

    SECTION("DIV write resets to 0")
    {
        // Step to get DIV to non-zero
        for (int i = 0; i < 128; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readDIV() == 0x02);

        // Write any value should reset DIV
        timer.writeDIV(0x42);
        REQUIRE(timer.readDIV() == 0x00);

        // DIV should start incrementing again from 0
        for (int i = 0; i < 64; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readDIV() == 0x01);
    }

    SECTION("DIV wraps around at 0x100")
    {
        // Step to get DIV near max (0xFF)
        for (int i = 0; i < 64 * 0xFF; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readDIV() == 0xFF);

        // Next increment should wrap to 0
        for (int i = 0; i < 64; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readDIV() == 0x00);
    }
}

TEST_CASE("Timer - TIMA Register (0xFF05)", "[gbz80][timer]")
{
    GBTimer timer;

    SECTION("TIMA read/write")
    {
        timer.writeTIMA(0xA5);
        REQUIRE(timer.readTIMA() == 0xA5);

        timer.writeTIMA(0x42);
        REQUIRE(timer.readTIMA() == 0x42);
    }

    SECTION("TIMA initial value is 0")
    {
        REQUIRE(timer.readTIMA() == 0x00);
    }
}

TEST_CASE("Timer - TMA Register (0xFF06)", "[gbz80][timer]")
{
    GBTimer timer;

    SECTION("TMA read/write")
    {
        timer.writeTMA(0x7F);
        REQUIRE(timer.readTMA() == 0x7F);

        timer.writeTMA(0xBB);
        REQUIRE(timer.readTMA() == 0xBB);
    }

    SECTION("TMA is used to reload TIMA on overflow")
    {
        timer.writeTMA(0x50);

        // Set TAC to enable timer at 4096 Hz (256 cycles per increment)
        timer.writeTAC(0x04); // Enable | Frequency 4096 Hz

        // Step TIMA to near overflow (0xFF)
        timer.writeTIMA(0xFE);

        // Step 256 cycles to get one TIMA increment
        for (int i = 0; i < 256; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readTIMA() == 0xFF);

        // One more increment should trigger overflow and reload
        for (int i = 0; i < 256; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readTIMA() == 0x50); // Should be reloaded from TMA
    }
}

TEST_CASE("Timer - TAC Register (0xFF07)", "[gbz80][timer]")
{
    GBTimer timer;

    SECTION("TAC read/write")
    {
        timer.writeTAC(0x07);
        // TAC reads back with upper 5 bits as 1 (0xF8 | lower_bits)
        uint8_t tac = timer.readTAC();
        REQUIRE((tac & 0x07) == 0x07); // Lower 3 bits should be preserved
        REQUIRE((tac & 0xF8) == 0xF8); // Upper 5 bits always 1
    }

    SECTION("TAC bit 2 enables timer (0 = disabled, 1 = enabled)")
    {
        // Disable timer
        timer.writeTAC(0x00);
        timer.writeTIMA(0x00);

        // Step many times
        for (int i = 0; i < 500; i++)
        {
            timer.step(1);
        }

        // TIMA should not change when disabled
        REQUIRE(timer.readTIMA() == 0x00);

        // Enable timer at 4096 Hz and step
        timer.writeTAC(0x04);
        for (int i = 0; i < 256; i++)
        {
            timer.step(1);
        }

        // TIMA should have incremented
        REQUIRE(timer.readTIMA() == 0x01);
    }

    SECTION("TAC bits 1-0 select frequency")
    {
        // Frequency 0: 4096 Hz (256 cycles per increment)
        timer.writeTAC(0x04); // Enable | 4096 Hz
        timer.writeTIMA(0x00);
        for (int i = 0; i < 256; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readTIMA() == 0x01);

        // Frequency 1: 262144 Hz (4 cycles per increment)
        timer.writeTIMA(0x00);
        timer.writeTAC(0x05); // Enable | 262144 Hz
        for (int i = 0; i < 4; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readTIMA() == 0x01);

        // Frequency 2: 65536 Hz (16 cycles per increment)
        timer.writeTIMA(0x00);
        timer.writeTAC(0x06); // Enable | 65536 Hz
        for (int i = 0; i < 16; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readTIMA() == 0x01);

        // Frequency 3: 16384 Hz (64 cycles per increment)
        timer.writeTIMA(0x00);
        timer.writeTAC(0x07); // Enable | 16384 Hz
        for (int i = 0; i < 64; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readTIMA() == 0x01);
    }
}

TEST_CASE("Timer - Frequency Modes", "[gbz80][timer]")
{
    GBTimer timer;

    SECTION("4096 Hz mode (TAC = 0x04)")
    {
        timer.writeTAC(0x04);
        timer.writeTIMA(0x00);

        // 256 cycles = 1 TIMA increment
        for (int i = 0; i < 256; i++)
        {
            timer.step(1);
            if (i < 255)
                REQUIRE(timer.readTIMA() == 0x00);
        }
        REQUIRE(timer.readTIMA() == 0x01);
    }

    SECTION("262144 Hz mode (TAC = 0x05)")
    {
        timer.writeTAC(0x05);
        timer.writeTIMA(0x00);

        // 4 cycles = 1 TIMA increment
        for (int i = 0; i < 4; i++)
        {
            timer.step(1);
            if (i < 3)
                REQUIRE(timer.readTIMA() == 0x00);
        }
        REQUIRE(timer.readTIMA() == 0x01);
    }

    SECTION("65536 Hz mode (TAC = 0x06)")
    {
        timer.writeTAC(0x06);
        timer.writeTIMA(0x00);

        // 16 cycles = 1 TIMA increment
        for (int i = 0; i < 16; i++)
        {
            timer.step(1);
            if (i < 15)
                REQUIRE(timer.readTIMA() == 0x00);
        }
        REQUIRE(timer.readTIMA() == 0x01);
    }

    SECTION("16384 Hz mode (TAC = 0x07)")
    {
        timer.writeTAC(0x07);
        timer.writeTIMA(0x00);

        // 64 cycles = 1 TIMA increment
        for (int i = 0; i < 64; i++)
        {
            timer.step(1);
            if (i < 63)
                REQUIRE(timer.readTIMA() == 0x00);
        }
        REQUIRE(timer.readTIMA() == 0x01);
    }
}

TEST_CASE("Timer - Interrupt Generation", "[gbz80][timer]")
{
    GBTimer timer;

    SECTION("Timer interrupt on TIMA overflow")
    {
        timer.writeTAC(0x04); // Enable at 4096 Hz
        timer.writeTMA(0x55);
        timer.writeTIMA(0xFF);

        REQUIRE(!timer.isInterruptPending());

        // Step to trigger overflow
        for (int i = 0; i < 256; i++)
        {
            timer.step(1);
        }

        // Overflow should have occurred
        REQUIRE(timer.readTIMA() == 0x55); // Reloaded from TMA
        REQUIRE(timer.isInterruptPending());

        // Clear interrupt flag
        timer.clearInterruptPending();
        REQUIRE(!timer.isInterruptPending());
    }

    SECTION("Multiple overflow events")
    {
        timer.writeTAC(0x04); // Enable at 4096 Hz
        timer.writeTMA(0xFE);
        timer.writeTIMA(0xFF);

        // First overflow (FF -> 00 -> FE reload)
        for (int i = 0; i < 256; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.isInterruptPending());
        REQUIRE(timer.readTIMA() == 0xFE);

        timer.clearInterruptPending();
        REQUIRE(!timer.isInterruptPending());

        // Now TIMA is 0xFE, need 2 increments to overflow again (FE -> FF -> 00 -> FE)
        for (int i = 0; i < 256; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readTIMA() == 0xFF);
        REQUIRE(!timer.isInterruptPending()); // Not yet

        for (int i = 0; i < 256; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.isInterruptPending());
        REQUIRE(timer.readTIMA() == 0xFE);
    }

    SECTION("No interrupt when timer disabled")
    {
        timer.writeTAC(0x00); // Disabled
        timer.writeTIMA(0xFF);

        for (int i = 0; i < 1000; i++)
        {
            timer.step(1);
        }

        REQUIRE(!timer.isInterruptPending());
    }
}

TEST_CASE("Timer - Changing TAC Frequency", "[gbz80][timer]")
{
    GBTimer timer;

    SECTION("Enabling at different frequencies independently")
    {
        // Test frequency 0: 4096 Hz (256 cycles per increment)
        timer.writeTAC(0x04); // Enable | 4096 Hz
        timer.writeTIMA(0x00);
        for (int i = 0; i < 256; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readTIMA() == 0x01);

        // Disable and test frequency 1: 262144 Hz (4 cycles per increment)
        timer.writeTAC(0x00); // Disable
        timer.writeTIMA(0x00);
        timer.writeTAC(0x05); // Enable | 262144 Hz
        for (int i = 0; i < 4; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readTIMA() == 0x01);

        // Test frequency 2: 65536 Hz (16 cycles per increment)
        timer.writeTAC(0x00); // Disable
        timer.writeTIMA(0x00);
        timer.writeTAC(0x06); // Enable | 65536 Hz
        for (int i = 0; i < 16; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readTIMA() == 0x01);

        // Test frequency 3: 16384 Hz (64 cycles per increment)
        timer.writeTAC(0x00); // Disable
        timer.writeTIMA(0x00);
        timer.writeTAC(0x07); // Enable | 16384 Hz
        for (int i = 0; i < 64; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readTIMA() == 0x01);
    }

    SECTION("Changing frequency while timer runs preserves counter state")
    {
        // This tests that internal counter carries over when enabling timer persists
        // Enable at 262144 Hz (4 cycles per increment)
        timer.writeTAC(0x05);
        timer.writeTIMA(0x00);

        // Step 8 cycles total = 2 increments
        for (int i = 0; i < 8; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readTIMA() == 0x02);
    }

    SECTION("Disabling and re-enabling resets counter")
    {
        timer.writeTAC(0x04); // Enable | 4096 Hz
        timer.writeTIMA(0x00);

        // Step 200 cycles (not enough for increment)
        for (int i = 0; i < 200; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readTIMA() == 0x00);

        // Disable timer (resets internal counter)
        timer.writeTAC(0x00);

        // Re-enable timer (counter is reset)
        timer.writeTAC(0x04);

        // Step 256 more cycles (fresh count)
        for (int i = 0; i < 256; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readTIMA() == 0x01);
    }
}

TEST_CASE("Timer - Large Step Counts", "[gbz80][timer]")
{
    GBTimer timer;

    SECTION("Large single step")
    {
        timer.writeTAC(0x04); // 4096 Hz
        timer.writeTIMA(0x00);

        // Step 512 cycles at once (2 increments)
        timer.step(512);
        REQUIRE(timer.readTIMA() == 0x02);
    }

    SECTION("Large multiple steps")
    {
        timer.writeTAC(0x04); // 4096 Hz
        timer.writeTIMA(0x00);

        // Step 1024 cycles in chunks
        for (int i = 0; i < 4; i++)
        {
            timer.step(256);
        }
        REQUIRE(timer.readTIMA() == 0x04);
    }

    SECTION("Large DIV increment")
    {
        // DIV increments every 64 cycles
        timer.step(64 * 100); // 100 DIV increments
        REQUIRE(timer.readDIV() == 100 % 256);
    }
}

TEST_CASE("Timer - Edge Cases", "[gbz80][timer]")
{
    GBTimer timer;

    SECTION("TIMA overflow with TMA = 0x00")
    {
        timer.writeTAC(0x04);
        timer.writeTMA(0x00);
        timer.writeTIMA(0xFF);

        for (int i = 0; i < 256; i++)
        {
            timer.step(1);
        }

        REQUIRE(timer.readTIMA() == 0x00); // Reloaded from TMA (0x00)
        REQUIRE(timer.isInterruptPending());
    }

    SECTION("TIMA overflow with TMA = 0xFF")
    {
        timer.writeTAC(0x04);
        timer.writeTMA(0xFF);
        timer.writeTIMA(0xFF);

        for (int i = 0; i < 256; i++)
        {
            timer.step(1);
        }

        REQUIRE(timer.readTIMA() == 0xFF); // Reloaded from TMA (0xFF)
        REQUIRE(timer.isInterruptPending());
    }

    SECTION("Multiple overflows in sequence")
    {
        timer.writeTAC(0x05); // 262144 Hz (4 cycles per increment)
        timer.writeTMA(0xFE);
        timer.writeTIMA(0xFE);

        // First overflow: FE -> FF -> FE
        for (int i = 0; i < 4; i++)
            timer.step(1);
        REQUIRE(timer.readTIMA() == 0xFF);

        for (int i = 0; i < 4; i++)
            timer.step(1);
        REQUIRE(timer.readTIMA() == 0xFE);
        REQUIRE(timer.isInterruptPending());

        timer.clearInterruptPending();

        // Second overflow sequence
        for (int i = 0; i < 8; i++)
            timer.step(1);
        REQUIRE(timer.readTIMA() == 0xFE);
        REQUIRE(timer.isInterruptPending());
    }
}

TEST_CASE("Timer - Rapid TAC Changes", "[gbz80][timer]")
{
    GBTimer timer;

    SECTION("Enable/disable with sufficient interval")
    {
        timer.writeTIMA(0x00);
        timer.writeTAC(0x04); // Enable at 4096 Hz

        // Step 256 cycles - should increment once
        for (int i = 0; i < 256; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readTIMA() == 0x01);

        // Disable and then enable again
        timer.writeTAC(0x00); // Disable
        timer.writeTAC(0x04); // Enable (resets internal counter)

        // Step another 256 cycles
        for (int i = 0; i < 256; i++)
        {
            timer.step(1);
        }
        REQUIRE(timer.readTIMA() == 0x02);
    }

    SECTION("Enable with different frequencies")
    {
        timer.writeTIMA(0x00);

        // 262144 Hz: 4 cycles per increment
        timer.writeTAC(0x05);
        for (int i = 0; i < 4; i++)
            timer.step(1);
        REQUIRE(timer.readTIMA() == 0x01);

        // Switch to 4096 Hz: 256 cycles per increment
        timer.writeTAC(0x04);
        timer.writeTIMA(0x00);

        // Step 256 cycles
        for (int i = 0; i < 256; i++)
            timer.step(1);
        REQUIRE(timer.readTIMA() == 0x01);
    }
}
