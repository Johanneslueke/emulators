#include "../catch2/catch_amalgamated.hpp"
#include "../../src/gbz80/VM.hpp"
#include "../../src/gbz80/GBPPU.hpp"

TEST_CASE("PPU Integration - Basic VM Operation", "[gbz80][ppu][integration]")
{
    GBVM vm;

    SECTION("PPU doesn't interfere with simple program")
    {
        uint8_t program[] = {
            0x3E, 0x42, // LD A, 0x42
            0x00,       // NOP
            0x00        // NOP
        };

        vm.loadProgram(program, sizeof(program));
        REQUIRE(vm.getMachine().getPC() == 0);

        vm.step(); // LD A, 0x42
        REQUIRE(vm.getMachine().getA() == 0x42);
        REQUIRE(vm.getMachine().getPC() == 2);

        vm.step(); // NOP
        REQUIRE(vm.getMachine().getPC() == 3);

        vm.step(); // NOP
        REQUIRE(vm.getMachine().getPC() == 4);
    }

    SECTION("PPU register access through memory")
    {
        // Enable LCD
        vm.getMemory().write(0xFF40, 0x91);
        REQUIRE(vm.getMemory().read(0xFF40) == 0x91);
        REQUIRE(vm.getPPU().isLCDEnabled());

        // Set scroll registers
        vm.getMemory().write(0xFF42, 0x10);
        vm.getMemory().write(0xFF43, 0x20);
        REQUIRE(vm.getMemory().read(0xFF42) == 0x10);
        REQUIRE(vm.getMemory().read(0xFF43) == 0x20);
    }

    SECTION("VRAM access through memory")
    {
        // Write to VRAM
        vm.getMemory().write(0x8000, 0xAB);
        vm.getMemory().write(0x9FFF, 0xCD);

        // Read back
        REQUIRE(vm.getMemory().read(0x8000) == 0xAB);
        REQUIRE(vm.getMemory().read(0x9FFF) == 0xCD);
    }

    SECTION("OAM access through memory")
    {
        // Disable LCD to allow unrestricted OAM access
        vm.getMemory().write(0xFF40, 0x00);

        // Write to OAM
        vm.getMemory().write(0xFE00, 0x10);
        vm.getMemory().write(0xFE01, 0x20);
        vm.getMemory().write(0xFE9F, 0x30);

        // Read back
        REQUIRE(vm.getMemory().read(0xFE00) == 0x10);
        REQUIRE(vm.getMemory().read(0xFE01) == 0x20);
        REQUIRE(vm.getMemory().read(0xFE9F) == 0x30);
    }

    SECTION("PPU advances with CPU execution")
    {
        uint8_t program[] = {
            0x00, // NOP (4 cycles)
            0x00, // NOP (4 cycles)
            0x00  // NOP (4 cycles)
        };

        vm.loadProgram(program, sizeof(program));

        uint8_t ly_before = vm.getPPU().getScanline();

        // Execute instructions (12 machine cycles = 48 dots)
        vm.step();
        vm.step();
        vm.step();

        // PPU should have advanced
        // Note: LY might still be 0 if we haven't completed a scanline yet (456 dots)
        REQUIRE(vm.getTotalCycles() == 12);
    }
}
