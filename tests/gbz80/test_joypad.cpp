#include "../catch2/catch_amalgamated.hpp"
#include "../../src/gbz80/GBJoypad.hpp"

using namespace GBZ80;

TEST_CASE("Joypad - Initialization", "[gbz80][joypad]")
{
    GBJoypad joypad;

    SECTION("Initial state")
    {
        // All buttons released (bits 0-3 = 1, bits 5-4 = 1)
        REQUIRE(joypad.readP1() == 0xFF);
        REQUIRE(!joypad.isInterruptPending());
    }

    SECTION("P1 register initial bits")
    {
        uint8_t p1 = joypad.readP1();
        // Bits 7-6 are always 1
        REQUIRE((p1 & 0xC0) == 0xC0);
        // Bits 5-4 are button/direction select (both 1 when released)
        REQUIRE((p1 & 0x30) == 0x30);
        // Bits 3-0 are input lines (all 1 when nothing pressed)
        REQUIRE((p1 & 0x0F) == 0x0F);
    }
}

TEST_CASE("Joypad - Button Operations", "[gbz80][joypad]")
{
    GBJoypad joypad;

    SECTION("Press and release single button")
    {
        REQUIRE(joypad.readP1() == 0xFF); // Nothing pressed

        // Press A button
        joypad.pressButton(JoypadButton::A);
        REQUIRE(!joypad.isButtonPressed(JoypadButton::A) == false); // Button is pressed

        // In button mode (P1 bit 5 = 0), A is at bit 0
        joypad.writeP1(0xDF);                      // Select button mode (bit 5 = 0)
        REQUIRE((joypad.readP1() & 0x01) == 0x00); // Bit 0 is 0 (A pressed)
        REQUIRE((joypad.readP1() & 0x0E) == 0x0E); // Bits 3-1 are 1 (B, Select, Start released)

        // Release A button
        joypad.releaseButton(JoypadButton::A);
        REQUIRE((joypad.readP1() & 0x0F) == 0x0F); // All buttons released
    }

    SECTION("Multiple buttons simultaneously")
    {
        // Press A and B buttons
        joypad.pressButton(JoypadButton::A);
        joypad.pressButton(JoypadButton::B);

        // In button mode
        joypad.writeP1(0xDF); // Select buttons
        uint8_t p1 = joypad.readP1();
        REQUIRE((p1 & 0x01) == 0x00); // A button pressed (bit 0)
        REQUIRE((p1 & 0x02) == 0x00); // B button pressed (bit 1)
        REQUIRE((p1 & 0x0C) == 0x0C); // Select and Start released (bits 3-2)

        // Release A
        joypad.releaseButton(JoypadButton::A);
        p1 = joypad.readP1();
        REQUIRE((p1 & 0x01) == 0x01); // A button released (bit 0)
        REQUIRE((p1 & 0x02) == 0x00); // B button still pressed (bit 1)
    }
}

TEST_CASE("Joypad - P1 Register Modes", "[gbz80][joypad]")
{
    GBJoypad joypad;

    SECTION("Button selection mode (bit 5 = 0)")
    {
        // Press all buttons
        joypad.pressButton(JoypadButton::A);
        joypad.pressButton(JoypadButton::B);
        joypad.pressButton(JoypadButton::Select);
        joypad.pressButton(JoypadButton::Start);

        // Select button mode
        joypad.writeP1(0xDF); // bit 5 = 0, bit 4 = 1

        uint8_t p1 = joypad.readP1();
        // Bits 7-6 = 1 (always)
        // Bit 5 = 0 (button select)
        // Bit 4 = 1 (no direction select)
        REQUIRE((p1 & 0xC0) == 0xC0);
        REQUIRE((p1 & 0x20) == 0x00);
        REQUIRE((p1 & 0x10) == 0x10);
        // Bits 3-0 = button states (all 0 since all buttons pressed)
        REQUIRE((p1 & 0x0F) == 0x00);
    }

    SECTION("Direction selection mode (bit 4 = 0)")
    {
        // Press all directions
        joypad.pressButton(JoypadButton::Right);
        joypad.pressButton(JoypadButton::Left);
        joypad.pressButton(JoypadButton::Up);
        joypad.pressButton(JoypadButton::Down);

        // Select direction mode
        joypad.writeP1(0xEF); // bit 5 = 1, bit 4 = 0

        uint8_t p1 = joypad.readP1();
        // Bits 7-6 = 1 (always)
        // Bit 5 = 1 (no button select)
        // Bit 4 = 0 (direction select)
        REQUIRE((p1 & 0xC0) == 0xC0);
        REQUIRE((p1 & 0x20) == 0x20);
        REQUIRE((p1 & 0x10) == 0x00);
        // Bits 3-0 = direction states (all 0 since all directions pressed)
        REQUIRE((p1 & 0x0F) == 0x00);
    }

    SECTION("Both modes selected (bit 5 = 0 and bit 4 = 0)")
    {
        // Press buttons and directions
        joypad.pressButton(JoypadButton::A);
        joypad.pressButton(JoypadButton::Up);

        // Select both modes
        joypad.writeP1(0xCF); // bit 5 = 0, bit 4 = 0

        uint8_t p1 = joypad.readP1();
        // When both are selected, typically buttons take priority or both are shown
        // Based on implementation, both selection modes should show in bits 3-0
        REQUIRE((p1 & 0xC0) == 0xC0); // Bits 7-6 always 1
    }

    SECTION("Neither mode selected (bit 5 = 1 and bit 4 = 1)")
    {
        // Press buttons and directions
        joypad.pressButton(JoypadButton::A);
        joypad.pressButton(JoypadButton::Up);

        // Select neither mode
        joypad.writeP1(0xFF); // bit 5 = 1, bit 4 = 1

        uint8_t p1 = joypad.readP1();
        // When neither is selected, bits 3-0 should be 1 (nothing selected)
        REQUIRE((p1 & 0x0F) == 0x0F);
    }
}

TEST_CASE("Joypad - Button Matrix Mapping", "[gbz80][joypad]")
{
    GBJoypad joypad;

    SECTION("Button mode mapping")
    {
        // Test each button individually in button mode
        joypad.writeP1(0xDF); // Select button mode

        // A button at bit 0
        joypad.pressButton(JoypadButton::A);
        REQUIRE((joypad.readP1() & 0x01) == 0x00);
        joypad.releaseButton(JoypadButton::A);
        REQUIRE((joypad.readP1() & 0x01) == 0x01);

        // B button at bit 1
        joypad.pressButton(JoypadButton::B);
        REQUIRE((joypad.readP1() & 0x02) == 0x00);
        joypad.releaseButton(JoypadButton::B);
        REQUIRE((joypad.readP1() & 0x02) == 0x02);

        // Select button at bit 2
        joypad.pressButton(JoypadButton::Select);
        REQUIRE((joypad.readP1() & 0x04) == 0x00);
        joypad.releaseButton(JoypadButton::Select);
        REQUIRE((joypad.readP1() & 0x04) == 0x04);

        // Start button at bit 3
        joypad.pressButton(JoypadButton::Start);
        REQUIRE((joypad.readP1() & 0x08) == 0x00);
        joypad.releaseButton(JoypadButton::Start);
        REQUIRE((joypad.readP1() & 0x08) == 0x08);
    }

    SECTION("Direction mode mapping")
    {
        // Test each direction individually in direction mode
        joypad.writeP1(0xEF); // Select direction mode

        // Right at bit 0
        joypad.pressButton(JoypadButton::Right);
        REQUIRE((joypad.readP1() & 0x01) == 0x00);
        joypad.releaseButton(JoypadButton::Right);
        REQUIRE((joypad.readP1() & 0x01) == 0x01);

        // Left at bit 1
        joypad.pressButton(JoypadButton::Left);
        REQUIRE((joypad.readP1() & 0x02) == 0x00);
        joypad.releaseButton(JoypadButton::Left);
        REQUIRE((joypad.readP1() & 0x02) == 0x02);

        // Up at bit 2
        joypad.pressButton(JoypadButton::Up);
        REQUIRE((joypad.readP1() & 0x04) == 0x00);
        joypad.releaseButton(JoypadButton::Up);
        REQUIRE((joypad.readP1() & 0x04) == 0x04);

        // Down at bit 3
        joypad.pressButton(JoypadButton::Down);
        REQUIRE((joypad.readP1() & 0x08) == 0x00);
        joypad.releaseButton(JoypadButton::Down);
        REQUIRE((joypad.readP1() & 0x08) == 0x08);
    }
}

TEST_CASE("Joypad - Interrupt Generation", "[gbz80][joypad]")
{
    GBJoypad joypad;

    SECTION("Press generates interrupt")
    {
        REQUIRE(!joypad.isInterruptPending());

        // Press a button
        joypad.pressButton(JoypadButton::A);
        REQUIRE(joypad.isInterruptPending());

        // Clear interrupt
        joypad.clearInterruptPending();
        REQUIRE(!joypad.isInterruptPending());
    }

    SECTION("Release does not generate interrupt")
    {
        joypad.pressButton(JoypadButton::A);
        joypad.clearInterruptPending();
        REQUIRE(!joypad.isInterruptPending());

        // Release button
        joypad.releaseButton(JoypadButton::A);
        REQUIRE(!joypad.isInterruptPending());
    }

    SECTION("Multiple button presses generate interrupts")
    {
        // Press first button
        joypad.pressButton(JoypadButton::A);
        REQUIRE(joypad.isInterruptPending());

        joypad.clearInterruptPending();
        REQUIRE(!joypad.isInterruptPending());

        // Press second button (different transition)
        joypad.pressButton(JoypadButton::B);
        REQUIRE(joypad.isInterruptPending());

        joypad.clearInterruptPending();
        REQUIRE(!joypad.isInterruptPending());

        // Release first button - no interrupt
        joypad.releaseButton(JoypadButton::A);
        REQUIRE(!joypad.isInterruptPending());

        // Release second button - no interrupt
        joypad.releaseButton(JoypadButton::B);
        REQUIRE(!joypad.isInterruptPending());
    }

    SECTION("Press after release generates interrupt")
    {
        // Press and release
        joypad.pressButton(JoypadButton::A);
        joypad.clearInterruptPending();
        joypad.releaseButton(JoypadButton::A);

        REQUIRE(!joypad.isInterruptPending());

        // Press again
        joypad.pressButton(JoypadButton::A);
        REQUIRE(joypad.isInterruptPending());
    }

    SECTION("Direction button presses also generate interrupts")
    {
        REQUIRE(!joypad.isInterruptPending());

        // Press direction
        joypad.pressButton(JoypadButton::Up);
        REQUIRE(joypad.isInterruptPending());

        joypad.clearInterruptPending();

        // Press another direction
        joypad.pressButton(JoypadButton::Down);
        REQUIRE(joypad.isInterruptPending());
    }
}

TEST_CASE("Joypad - P1 Register Writes", "[gbz80][joypad]")
{
    GBJoypad joypad;

    SECTION("Writing P1 selects mode")
    {
        // Press some buttons
        joypad.pressButton(JoypadButton::A);
        joypad.pressButton(JoypadButton::Up);

        // Write to select button mode
        joypad.writeP1(0xDF);
        uint8_t p1 = joypad.readP1();
        REQUIRE((p1 & 0x20) == 0x00); // Bit 5 = 0
        REQUIRE((p1 & 0x10) == 0x10); // Bit 4 = 1

        // Write to select direction mode
        joypad.writeP1(0xEF);
        p1 = joypad.readP1();
        REQUIRE((p1 & 0x20) == 0x20); // Bit 5 = 1
        REQUIRE((p1 & 0x10) == 0x00); // Bit 4 = 0
    }

    SECTION("Bits 3-0 of P1 are read-only")
    {
        joypad.pressButton(JoypadButton::A);
        joypad.writeP1(0xDF); // Button mode

        uint8_t p1_before = joypad.readP1();

        // Try to write to bits 3-0 (should be ignored)
        joypad.writeP1(0xDF | 0x0F);

        uint8_t p1_after = joypad.readP1();
        REQUIRE((p1_before & 0x0F) == (p1_after & 0x0F));
    }

    SECTION("Bits 7-6 are always 1")
    {
        // Try to write 0 to bits 7-6
        joypad.writeP1(0x3F);

        uint8_t p1 = joypad.readP1();
        REQUIRE((p1 & 0xC0) == 0xC0);
    }
}

TEST_CASE("Joypad - Simultaneous Inputs", "[gbz80][joypad]")
{
    GBJoypad joypad;

    SECTION("Multiple buttons pressed simultaneously")
    {
        // Press multiple buttons
        joypad.pressButton(JoypadButton::A);
        joypad.pressButton(JoypadButton::B);
        joypad.pressButton(JoypadButton::Select);
        joypad.pressButton(JoypadButton::Start);

        // Select button mode
        joypad.writeP1(0xDF);

        uint8_t p1 = joypad.readP1();
        // All buttons should show as pressed
        REQUIRE((p1 & 0x0F) == 0x00);
    }

    SECTION("All directions pressed simultaneously")
    {
        // Press all directions
        joypad.pressButton(JoypadButton::Right);
        joypad.pressButton(JoypadButton::Left);
        joypad.pressButton(JoypadButton::Up);
        joypad.pressButton(JoypadButton::Down);

        // Select direction mode
        joypad.writeP1(0xEF);

        uint8_t p1 = joypad.readP1();
        // All directions should show as pressed
        REQUIRE((p1 & 0x0F) == 0x00);
    }

    SECTION("Buttons and directions don't interfere")
    {
        // Press buttons and directions
        joypad.pressButton(JoypadButton::A);
        joypad.pressButton(JoypadButton::Up);

        // Select button mode - should only see A
        joypad.writeP1(0xDF);
        uint8_t p1 = joypad.readP1();
        REQUIRE((p1 & 0x01) == 0x00); // A pressed
        REQUIRE((p1 & 0x02) == 0x02); // B not pressed
        REQUIRE((p1 & 0x04) == 0x04); // Select not pressed

        // Select direction mode - should only see Up
        joypad.writeP1(0xEF);
        p1 = joypad.readP1();
        REQUIRE((p1 & 0x04) == 0x00); // Up pressed
        REQUIRE((p1 & 0x01) == 0x01); // Right not pressed
        REQUIRE((p1 & 0x02) == 0x02); // Left not pressed
    }
}

TEST_CASE("Joypad - State Persistence", "[gbz80][joypad]")
{
    GBJoypad joypad;

    SECTION("Button state persists across P1 reads")
    {
        joypad.pressButton(JoypadButton::A);

        // Read P1 multiple times in button mode
        joypad.writeP1(0xDF);
        REQUIRE((joypad.readP1() & 0x01) == 0x00);
        REQUIRE((joypad.readP1() & 0x01) == 0x00);
        REQUIRE((joypad.readP1() & 0x01) == 0x00);
    }

    SECTION("Button state persists across mode changes")
    {
        joypad.pressButton(JoypadButton::A);
        joypad.pressButton(JoypadButton::Up);

        // Switch between modes multiple times
        for (int i = 0; i < 5; i++)
        {
            joypad.writeP1(0xDF);                      // Button mode
            REQUIRE((joypad.readP1() & 0x01) == 0x00); // A is pressed

            joypad.writeP1(0xEF);                      // Direction mode
            REQUIRE((joypad.readP1() & 0x04) == 0x00); // Up is pressed
        }
    }
}

TEST_CASE("Joypad - Edge Cases", "[gbz80][joypad]")
{
    GBJoypad joypad;

    SECTION("Pressing same button multiple times")
    {
        // First press generates interrupt
        joypad.pressButton(JoypadButton::A);
        REQUIRE(joypad.isInterruptPending());

        joypad.clearInterruptPending();

        // Pressing again when already pressed should not generate interrupt
        // (no state change - implementation dependent)
        joypad.pressButton(JoypadButton::A);
        // State remains pressed, so no interrupt expected
        REQUIRE(!joypad.isInterruptPending());
    }

    SECTION("Releasing then pressing generates multiple interrupts")
    {
        joypad.pressButton(JoypadButton::A);
        joypad.clearInterruptPending();

        joypad.releaseButton(JoypadButton::A);
        // Release does not generate interrupt
        REQUIRE(!joypad.isInterruptPending());

        // Press again
        joypad.pressButton(JoypadButton::A);
        REQUIRE(joypad.isInterruptPending());
    }

    SECTION("All buttons and directions")
    {
        // Press all possible buttons
        joypad.pressButton(JoypadButton::Right);
        joypad.pressButton(JoypadButton::Left);
        joypad.pressButton(JoypadButton::Up);
        joypad.pressButton(JoypadButton::Down);
        joypad.pressButton(JoypadButton::A);
        joypad.pressButton(JoypadButton::B);
        joypad.pressButton(JoypadButton::Select);
        joypad.pressButton(JoypadButton::Start);

        // In button mode
        joypad.writeP1(0xDF);
        REQUIRE((joypad.readP1() & 0x0F) == 0x00); // All 4 buttons pressed

        // In direction mode
        joypad.writeP1(0xEF);
        REQUIRE((joypad.readP1() & 0x0F) == 0x00); // All 4 directions pressed
    }
}

TEST_CASE("Joypad - P1 Read Behavior", "[gbz80][joypad]")
{
    GBJoypad joypad;

    SECTION("Reading P1 does not clear interrupt")
    {
        joypad.pressButton(JoypadButton::A);
        REQUIRE(joypad.isInterruptPending());

        // Read P1 multiple times
        for (int i = 0; i < 10; i++)
        {
            joypad.readP1();
            REQUIRE(joypad.isInterruptPending());
        }
    }

    SECTION("P1 reflects current button states")
    {
        // Write button mode selection
        joypad.writeP1(0xDF); // Bit 5=0 (select buttons), Bit 4=1

        // In button mode with nothing pressed, bits 3-0 should be 1111
        uint8_t p1 = joypad.readP1();
        REQUIRE((p1 & 0x0F) == 0x0F); // All button bits should be 1

        // Press A
        joypad.pressButton(JoypadButton::A);
        p1 = joypad.readP1();
        REQUIRE((p1 & 0x01) == 0x00); // Bit 0 = 0 (A pressed)

        // Press B
        joypad.pressButton(JoypadButton::B);
        p1 = joypad.readP1();
        REQUIRE((p1 & 0x02) == 0x00); // Bit 1 = 0 (B pressed)

        // Release A
        joypad.releaseButton(JoypadButton::A);
        p1 = joypad.readP1();
        REQUIRE((p1 & 0x01) == 0x01); // Bit 0 = 1 (A released)

        // B still pressed
        p1 = joypad.readP1();
        REQUIRE((p1 & 0x02) == 0x00); // Bit 1 = 0 (B still pressed)
    }
}
