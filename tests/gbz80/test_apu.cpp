#include "../catch2/catch_amalgamated.hpp"
#include "../../src/gbz80/GBAPU.hpp"

using namespace GBZ80;

TEST_CASE("GBAPU - Initial state", "[gbapu][initialization]")
{
    GBAPU apu;

    SECTION("Channel 1 initial state")
    {
        REQUIRE(apu.readRegister(0xFF10) == 0x80);
        REQUIRE(apu.readRegister(0xFF11) == 0xBF);
        REQUIRE(apu.readRegister(0xFF12) == 0xF3);
        REQUIRE(apu.readRegister(0xFF13) == 0xFF); // Write-only
        REQUIRE(apu.readRegister(0xFF14) == 0xBF);
    }

    SECTION("Channel 2 initial state")
    {
        REQUIRE(apu.readRegister(0xFF16) == 0x3F);
        REQUIRE(apu.readRegister(0xFF17) == 0x00);
        REQUIRE(apu.readRegister(0xFF18) == 0xFF); // Write-only
        REQUIRE(apu.readRegister(0xFF19) == 0xBF);
    }

    SECTION("Channel 3 initial state")
    {
        REQUIRE(apu.readRegister(0xFF1A) == 0x7F);
        REQUIRE(apu.readRegister(0xFF1B) == 0xFF); // Write-only
        REQUIRE(apu.readRegister(0xFF1C) == 0x9F);
        REQUIRE(apu.readRegister(0xFF1D) == 0xFF); // Write-only
        REQUIRE(apu.readRegister(0xFF1E) == 0xBF);
    }

    SECTION("Channel 4 initial state")
    {
        REQUIRE(apu.readRegister(0xFF20) == 0xFF); // Write-only
        REQUIRE(apu.readRegister(0xFF21) == 0x00);
        REQUIRE(apu.readRegister(0xFF22) == 0x00);
        REQUIRE(apu.readRegister(0xFF23) == 0xBF);
    }

    SECTION("Master control initial state")
    {
        REQUIRE(apu.readRegister(0xFF24) == 0x77);
        REQUIRE(apu.readRegister(0xFF25) == 0xF3);
        REQUIRE(apu.readRegister(0xFF26) == 0xF1);
    }

    SECTION("Wave RAM initial state")
    {
        for (uint16_t addr = 0xFF30; addr <= 0xFF3F; ++addr)
        {
            REQUIRE(apu.readRegister(addr) == 0x00);
        }
    }
}

TEST_CASE("GBAPU - Reset", "[gbapu][reset]")
{
    GBAPU apu;

    // Modify some registers
    apu.writeRegister(0xFF10, 0x12);
    apu.writeRegister(0xFF24, 0x55);
    apu.writeRegister(0xFF30, 0xAB);

    // Reset
    apu.reset();

    // Check registers return to initial state
    REQUIRE(apu.readRegister(0xFF10) == 0x80);
    REQUIRE(apu.readRegister(0xFF24) == 0x77);
    REQUIRE(apu.readRegister(0xFF30) == 0x00);
}

TEST_CASE("GBAPU - NR52 master control", "[gbapu][nr52]")
{
    GBAPU apu;

    SECTION("Initial APU enabled")
    {
        REQUIRE((apu.readRegister(0xFF26) & 0x80) == 0x80);
    }

    SECTION("Disable APU")
    {
        apu.writeRegister(0xFF26, 0x00);
        REQUIRE((apu.readRegister(0xFF26) & 0x80) == 0x00);
    }

    SECTION("Enable APU")
    {
        apu.writeRegister(0xFF26, 0x00);
        apu.writeRegister(0xFF26, 0x80);
        REQUIRE((apu.readRegister(0xFF26) & 0x80) == 0x80);
    }

    SECTION("Disabling APU clears all registers")
    {
        // Set some registers
        apu.writeRegister(0xFF10, 0x12);
        apu.writeRegister(0xFF11, 0x34);
        apu.writeRegister(0xFF24, 0x55);

        // Disable APU
        apu.writeRegister(0xFF26, 0x00);

        // Check registers are cleared (except NR52 bit 7 which is controlled)
        REQUIRE(apu.readRegister(0xFF10) == 0x80);
        REQUIRE(apu.readRegister(0xFF11) == 0xBF);
        REQUIRE(apu.readRegister(0xFF24) == 0x77);
    }

    SECTION("Cannot write to registers when APU disabled")
    {
        apu.writeRegister(0xFF26, 0x00); // Disable APU

        apu.writeRegister(0xFF10, 0x12);
        apu.writeRegister(0xFF24, 0x55);

        // Registers should remain at reset state
        REQUIRE(apu.readRegister(0xFF10) == 0x80);
        REQUIRE(apu.readRegister(0xFF24) == 0x77);
    }

    SECTION("NR52 bits 6-4 always 1")
    {
        apu.writeRegister(0xFF26, 0x00);
        REQUIRE((apu.readRegister(0xFF26) & 0x70) == 0x70);
    }
}

TEST_CASE("GBAPU - Channel 1 register access", "[gbapu][channel1][registers]")
{
    GBAPU apu;

    SECTION("NR10 sweep register")
    {
        apu.writeRegister(0xFF10, 0x12);
        REQUIRE(apu.readRegister(0xFF10) == 0x92); // Bit 7 always 1
    }

    SECTION("NR11 duty/length register")
    {
        apu.writeRegister(0xFF11, 0x84);
        REQUIRE(apu.readRegister(0xFF11) == 0xBF); // Bits 5-0 write-only
    }

    SECTION("NR12 envelope register")
    {
        apu.writeRegister(0xFF12, 0xA5);
        REQUIRE(apu.readRegister(0xFF12) == 0xA5);
    }

    SECTION("NR13 frequency low (write-only)")
    {
        apu.writeRegister(0xFF13, 0x12);
        REQUIRE(apu.readRegister(0xFF13) == 0xFF); // Always 0xFF
    }

    SECTION("NR14 frequency high/control")
    {
        apu.writeRegister(0xFF14, 0x07);
        REQUIRE(apu.readRegister(0xFF14) == 0xBF); // Only bit 6 readable
    }
}

TEST_CASE("GBAPU - Channel 2 register access", "[gbapu][channel2][registers]")
{
    GBAPU apu;

    SECTION("NR21 duty/length register")
    {
        apu.writeRegister(0xFF16, 0x84);
        REQUIRE(apu.readRegister(0xFF16) == 0xBF); // Bits 5-0 write-only
    }

    SECTION("NR22 envelope register")
    {
        apu.writeRegister(0xFF17, 0xA5);
        REQUIRE(apu.readRegister(0xFF17) == 0xA5);
    }

    SECTION("NR23 frequency low (write-only)")
    {
        apu.writeRegister(0xFF18, 0x12);
        REQUIRE(apu.readRegister(0xFF18) == 0xFF); // Always 0xFF
    }

    SECTION("NR24 frequency high/control")
    {
        apu.writeRegister(0xFF19, 0x07);
        REQUIRE(apu.readRegister(0xFF19) == 0xBF); // Only bit 6 readable
    }
}

TEST_CASE("GBAPU - Channel 3 register access", "[gbapu][channel3][registers]")
{
    GBAPU apu;

    SECTION("NR30 DAC enable")
    {
        apu.writeRegister(0xFF1A, 0x80);
        REQUIRE(apu.readRegister(0xFF1A) == 0xFF); // Bit 7 always 1 when read

        apu.writeRegister(0xFF1A, 0x00);
        REQUIRE(apu.readRegister(0xFF1A) == 0x7F); // Bit 7 clear
    }

    SECTION("NR31 length (write-only)")
    {
        apu.writeRegister(0xFF1B, 0x12);
        REQUIRE(apu.readRegister(0xFF1B) == 0xFF); // Always 0xFF
    }

    SECTION("NR32 output level")
    {
        apu.writeRegister(0xFF1C, 0x60);
        REQUIRE(apu.readRegister(0xFF1C) == 0xFF); // Only bits 6-5 readable, others 1
    }

    SECTION("NR33 frequency low (write-only)")
    {
        apu.writeRegister(0xFF1D, 0x12);
        REQUIRE(apu.readRegister(0xFF1D) == 0xFF); // Always 0xFF
    }

    SECTION("NR34 frequency high/control")
    {
        apu.writeRegister(0xFF1E, 0x07);
        REQUIRE(apu.readRegister(0xFF1E) == 0xBF); // Only bit 6 readable
    }
}

TEST_CASE("GBAPU - Channel 4 register access", "[gbapu][channel4][registers]")
{
    GBAPU apu;

    SECTION("NR41 length (write-only)")
    {
        apu.writeRegister(0xFF20, 0x12);
        REQUIRE(apu.readRegister(0xFF20) == 0xFF); // Always 0xFF
    }

    SECTION("NR42 envelope register")
    {
        apu.writeRegister(0xFF21, 0xA5);
        REQUIRE(apu.readRegister(0xFF21) == 0xA5);
    }

    SECTION("NR43 polynomial counter")
    {
        apu.writeRegister(0xFF22, 0xAB);
        REQUIRE(apu.readRegister(0xFF22) == 0xAB);
    }

    SECTION("NR44 control")
    {
        apu.writeRegister(0xFF23, 0x07);
        REQUIRE(apu.readRegister(0xFF23) == 0xBF); // Only bit 6 readable
    }
}

TEST_CASE("GBAPU - Master control registers", "[gbapu][master][registers]")
{
    GBAPU apu;

    SECTION("NR50 master volume")
    {
        apu.writeRegister(0xFF24, 0xAB);
        REQUIRE(apu.readRegister(0xFF24) == 0xAB);
    }

    SECTION("NR51 sound panning")
    {
        apu.writeRegister(0xFF25, 0x5A);
        REQUIRE(apu.readRegister(0xFF25) == 0x5A);
    }

    SECTION("NR52 status (read-only bits)")
    {
        // Bits 3-0 are channel enable status (read-only)
        // Bit 7 is APU enable (writable)
        apu.writeRegister(0xFF26, 0x8F);                    // Try to set all bits
        REQUIRE((apu.readRegister(0xFF26) & 0x80) == 0x80); // Bit 7 set
    }
}

TEST_CASE("GBAPU - Wave RAM access", "[gbapu][wave_ram]")
{
    GBAPU apu;

    SECTION("Write and read wave RAM")
    {
        for (uint16_t addr = 0xFF30; addr <= 0xFF3F; ++addr)
        {
            uint8_t value = static_cast<uint8_t>(addr & 0xFF);
            apu.writeRegister(addr, value);
            REQUIRE(apu.readRegister(addr) == value);
        }
    }

    SECTION("Wave RAM independent bytes")
    {
        apu.writeRegister(0xFF30, 0xAB);
        apu.writeRegister(0xFF31, 0xCD);
        apu.writeRegister(0xFF3F, 0xEF);

        REQUIRE(apu.readRegister(0xFF30) == 0xAB);
        REQUIRE(apu.readRegister(0xFF31) == 0xCD);
        REQUIRE(apu.readRegister(0xFF3F) == 0xEF);
    }
}

TEST_CASE("GBAPU - Channel 1 trigger", "[gbapu][channel1][trigger]")
{
    GBAPU apu;

    SECTION("Trigger channel 1")
    {
        // Set up channel parameters
        apu.writeRegister(0xFF12, 0xF3); // Volume 15, envelope down
        apu.writeRegister(0xFF13, 0x00); // Frequency low
        apu.writeRegister(0xFF14, 0xC0); // Trigger + length enable

        // Channel should be enabled (NR52 bit 0)
        REQUIRE((apu.readRegister(0xFF26) & 0x01) == 0x01);
    }

    SECTION("DAC disable turns off channel")
    {
        // Enable channel
        apu.writeRegister(0xFF12, 0xF3); // Volume 15
        apu.writeRegister(0xFF14, 0x80); // Trigger

        // Disable DAC (envelope volume = 0, no increase)
        apu.writeRegister(0xFF12, 0x00);

        // Channel should be disabled
        REQUIRE((apu.readRegister(0xFF26) & 0x01) == 0x00);
    }
}

TEST_CASE("GBAPU - Channel 2 trigger", "[gbapu][channel2][trigger]")
{
    GBAPU apu;

    SECTION("Trigger channel 2")
    {
        // Set up channel parameters
        apu.writeRegister(0xFF17, 0xF3); // Volume 15, envelope down
        apu.writeRegister(0xFF18, 0x00); // Frequency low
        apu.writeRegister(0xFF19, 0xC0); // Trigger + length enable

        // Channel should be enabled (NR52 bit 1)
        REQUIRE((apu.readRegister(0xFF26) & 0x02) == 0x02);
    }

    SECTION("DAC disable turns off channel")
    {
        // Enable channel
        apu.writeRegister(0xFF17, 0xF3); // Volume 15
        apu.writeRegister(0xFF19, 0x80); // Trigger

        // Disable DAC
        apu.writeRegister(0xFF17, 0x00);

        // Channel should be disabled
        REQUIRE((apu.readRegister(0xFF26) & 0x02) == 0x00);
    }
}

TEST_CASE("GBAPU - Channel 3 trigger", "[gbapu][channel3][trigger]")
{
    GBAPU apu;

    SECTION("Trigger channel 3 with DAC enabled")
    {
        // Enable DAC
        apu.writeRegister(0xFF1A, 0x80);
        // Trigger
        apu.writeRegister(0xFF1E, 0x80);

        // Channel should be enabled (NR52 bit 2)
        REQUIRE((apu.readRegister(0xFF26) & 0x04) == 0x04);
    }

    SECTION("Trigger with DAC disabled")
    {
        // Disable DAC
        apu.writeRegister(0xFF1A, 0x00);
        // Try to trigger
        apu.writeRegister(0xFF1E, 0x80);

        // Channel should NOT be enabled
        REQUIRE((apu.readRegister(0xFF26) & 0x04) == 0x00);
    }

    SECTION("DAC disable turns off channel")
    {
        // Enable DAC and trigger
        apu.writeRegister(0xFF1A, 0x80);
        apu.writeRegister(0xFF1E, 0x80);

        // Disable DAC
        apu.writeRegister(0xFF1A, 0x00);

        // Channel should be disabled
        REQUIRE((apu.readRegister(0xFF26) & 0x04) == 0x00);
    }
}

TEST_CASE("GBAPU - Channel 4 trigger", "[gbapu][channel4][trigger]")
{
    GBAPU apu;

    SECTION("Trigger channel 4")
    {
        // Set up channel parameters
        apu.writeRegister(0xFF21, 0xF3); // Volume 15, envelope down
        apu.writeRegister(0xFF22, 0x12); // Noise parameters
        apu.writeRegister(0xFF23, 0xC0); // Trigger + length enable

        // Channel should be enabled (NR52 bit 3)
        REQUIRE((apu.readRegister(0xFF26) & 0x08) == 0x08);
    }

    SECTION("DAC disable turns off channel")
    {
        // Enable channel
        apu.writeRegister(0xFF21, 0xF3); // Volume 15
        apu.writeRegister(0xFF23, 0x80); // Trigger

        // Disable DAC
        apu.writeRegister(0xFF21, 0x00);

        // Channel should be disabled
        REQUIRE((apu.readRegister(0xFF26) & 0x08) == 0x00);
    }
}

TEST_CASE("GBAPU - Multiple channels", "[gbapu][multichannel]")
{
    GBAPU apu;

    SECTION("Enable all channels")
    {
        // Channel 1
        apu.writeRegister(0xFF12, 0xF3);
        apu.writeRegister(0xFF14, 0x80);

        // Channel 2
        apu.writeRegister(0xFF17, 0xF3);
        apu.writeRegister(0xFF19, 0x80);

        // Channel 3
        apu.writeRegister(0xFF1A, 0x80);
        apu.writeRegister(0xFF1E, 0x80);

        // Channel 4
        apu.writeRegister(0xFF21, 0xF3);
        apu.writeRegister(0xFF23, 0x80);

        // All channels should be enabled
        REQUIRE((apu.readRegister(0xFF26) & 0x0F) == 0x0F);
    }

    SECTION("Disable individual channels")
    {
        // Enable all
        apu.writeRegister(0xFF12, 0xF3);
        apu.writeRegister(0xFF14, 0x80);
        apu.writeRegister(0xFF17, 0xF3);
        apu.writeRegister(0xFF19, 0x80);
        apu.writeRegister(0xFF1A, 0x80);
        apu.writeRegister(0xFF1E, 0x80);
        apu.writeRegister(0xFF21, 0xF3);
        apu.writeRegister(0xFF23, 0x80);

        // Disable channel 2
        apu.writeRegister(0xFF17, 0x00);
        REQUIRE((apu.readRegister(0xFF26) & 0x02) == 0x00);
        REQUIRE((apu.readRegister(0xFF26) & 0x0D) == 0x0D); // Others still on
    }
}

TEST_CASE("GBAPU - Frame sequencer", "[gbapu][frame_sequencer]")
{
    GBAPU apu;

    SECTION("Step doesn't crash")
    {
        apu.step(1000);
        // Just verify it doesn't crash
        REQUIRE(true);
    }

    SECTION("Multiple steps")
    {
        for (int i = 0; i < 100; ++i)
        {
            apu.step(100);
        }
        REQUIRE(true);
    }

    SECTION("Large step")
    {
        apu.step(100000);
        REQUIRE(true);
    }
}

TEST_CASE("GBAPU - Edge cases", "[gbapu][edge_cases]")
{
    GBAPU apu;

    SECTION("Invalid register addresses")
    {
        // Addresses in gaps should return 0xFF
        REQUIRE(apu.readRegister(0xFF0F) == 0xFF);
        REQUIRE(apu.readRegister(0xFF15) == 0xFF);
        REQUIRE(apu.readRegister(0xFF1F) == 0xFF);
        REQUIRE(apu.readRegister(0xFF27) == 0xFF);
    }

    SECTION("Write to invalid addresses")
    {
        // Should not crash
        apu.writeRegister(0xFF0F, 0x12);
        apu.writeRegister(0xFF15, 0x34);
        REQUIRE(true);
    }

    SECTION("Rapid trigger/disable")
    {
        for (int i = 0; i < 10; ++i)
        {
            apu.writeRegister(0xFF12, 0xF3);
            apu.writeRegister(0xFF14, 0x80); // Trigger
            apu.writeRegister(0xFF12, 0x00); // Disable DAC
        }
        REQUIRE(true);
    }
}
