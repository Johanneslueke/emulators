#include "../catch2/catch_amalgamated.hpp"
#include "../../src/riscv/Machine.hpp"
#include "../../src/riscv/CSR.hpp"

TEST_CASE("CSR - Machine Information Registers", "[CSR]")
{
    Machine machine;

    SECTION("Read MVENDORID")
    {
        uint32_t value = machine.readCSR(CSR::MVENDORID);
        REQUIRE(value == 0x00000000); // Non-commercial
    }

    SECTION("Read MARCHID")
    {
        uint32_t value = machine.readCSR(CSR::MARCHID);
        REQUIRE(value == 0x00000000); // Not assigned
    }

    SECTION("Read MIMPID")
    {
        uint32_t value = machine.readCSR(CSR::MIMPID);
        REQUIRE(value == 0x00000001); // Version 1
    }

    SECTION("Read MHARTID")
    {
        uint32_t value = machine.readCSR(CSR::MHARTID);
        REQUIRE(value == 0x00000000); // Hardware thread 0
    }

    SECTION("Read MISA")
    {
        uint32_t value = machine.readCSR(CSR::MISA);
        REQUIRE(value == 0x40000100); // RV32I
    }
}

TEST_CASE("CSR - Read-Only Registers", "[CSR]")
{
    Machine machine;

    SECTION("Cannot write to MVENDORID")
    {
        uint32_t original = machine.readCSR(CSR::MVENDORID);
        machine.writeCSR(CSR::MVENDORID, 0x12345678);
        uint32_t after = machine.readCSR(CSR::MVENDORID);
        REQUIRE(after == original); // Should not change
    }

    SECTION("Cannot write to MISA")
    {
        uint32_t original = machine.readCSR(CSR::MISA);
        machine.writeCSR(CSR::MISA, 0xFFFFFFFF);
        uint32_t after = machine.readCSR(CSR::MISA);
        REQUIRE(after == original); // Should not change
    }
}

TEST_CASE("CSR - Read/Write Registers", "[CSR]")
{
    Machine machine;

    SECTION("MSTATUS read/write")
    {
        machine.writeCSR(CSR::MSTATUS, 0x12345678);
        uint32_t value = machine.readCSR(CSR::MSTATUS);
        REQUIRE(value == 0x12345678);
    }

    SECTION("MTVEC read/write")
    {
        machine.writeCSR(CSR::MTVEC, 0x80000000);
        uint32_t value = machine.readCSR(CSR::MTVEC);
        REQUIRE(value == 0x80000000);
    }

    SECTION("MEPC read/write")
    {
        machine.writeCSR(CSR::MEPC, 0x00001234);
        uint32_t value = machine.readCSR(CSR::MEPC);
        REQUIRE(value == 0x00001234);
    }

    SECTION("MCAUSE read/write")
    {
        machine.writeCSR(CSR::MCAUSE, 0x80000007);
        uint32_t value = machine.readCSR(CSR::MCAUSE);
        REQUIRE(value == 0x80000007);
    }

    SECTION("MSCRATCH read/write")
    {
        machine.writeCSR(CSR::MSCRATCH, 0xDEADBEEF);
        uint32_t value = machine.readCSR(CSR::MSCRATCH);
        REQUIRE(value == 0xDEADBEEF);
    }
}

TEST_CASE("CSR - Set Bits Operation", "[CSR]")
{
    Machine machine;

    SECTION("Set bits in MSTATUS")
    {
        machine.writeCSR(CSR::MSTATUS, 0x00000000);
        uint32_t old = machine.setCSRBits(CSR::MSTATUS, 0x00000008);
        REQUIRE(old == 0x00000000);
        REQUIRE(machine.readCSR(CSR::MSTATUS) == 0x00000008);

        old = machine.setCSRBits(CSR::MSTATUS, 0x00000080);
        REQUIRE(old == 0x00000008);
        REQUIRE(machine.readCSR(CSR::MSTATUS) == 0x00000088);
    }
}

TEST_CASE("CSR - Clear Bits Operation", "[CSR]")
{
    Machine machine;

    SECTION("Clear bits in MSTATUS")
    {
        machine.writeCSR(CSR::MSTATUS, 0x000000FF);
        uint32_t old = machine.clearCSRBits(CSR::MSTATUS, 0x000000F0);
        REQUIRE(old == 0x000000FF);
        REQUIRE(machine.readCSR(CSR::MSTATUS) == 0x0000000F);

        old = machine.clearCSRBits(CSR::MSTATUS, 0x00000003);
        REQUIRE(old == 0x0000000F);
        REQUIRE(machine.readCSR(CSR::MSTATUS) == 0x0000000C);
    }
}

TEST_CASE("CSR - Cycle Counter", "[CSR]")
{
    Machine machine;

    SECTION("Increment cycle counter")
    {
        uint32_t initial_low = machine.readCSR(CSR::MCYCLE);
        uint32_t initial_high = machine.readCSR(CSR::MCYCLEH);

        machine.incrementCycle();
        REQUIRE(machine.readCSR(CSR::MCYCLE) == initial_low + 1);
        REQUIRE(machine.readCSR(CSR::MCYCLEH) == initial_high);

        // User-mode counters should match
        REQUIRE(machine.readCSR(CSR::CYCLE) == machine.readCSR(CSR::MCYCLE));
        REQUIRE(machine.readCSR(CSR::CYCLEH) == machine.readCSR(CSR::MCYCLEH));
    }

    SECTION("Cycle counter overflow")
    {
        // Set cycle counter to maximum 32-bit value
        machine.writeCSR(CSR::MCYCLE, 0xFFFFFFFF);
        machine.writeCSR(CSR::MCYCLEH, 0x00000000);

        machine.incrementCycle();

        // Should overflow to high word
        REQUIRE(machine.readCSR(CSR::MCYCLE) == 0x00000000);
        REQUIRE(machine.readCSR(CSR::MCYCLEH) == 0x00000001);
    }
}

TEST_CASE("CSR - Instruction Retired Counter", "[CSR]")
{
    Machine machine;

    SECTION("Increment instret counter")
    {
        uint32_t initial_low = machine.readCSR(CSR::MINSTRET);
        uint32_t initial_high = machine.readCSR(CSR::MINSTRETH);

        machine.incrementInstret();
        REQUIRE(machine.readCSR(CSR::MINSTRET) == initial_low + 1);
        REQUIRE(machine.readCSR(CSR::MINSTRETH) == initial_high);

        // User-mode counters should match
        REQUIRE(machine.readCSR(CSR::INSTRET) == machine.readCSR(CSR::MINSTRET));
        REQUIRE(machine.readCSR(CSR::INSTRETH) == machine.readCSR(CSR::MINSTRETH));
    }

    SECTION("Multiple increments")
    {
        uint32_t initial = machine.readCSR(CSR::MINSTRET);

        for (int i = 0; i < 100; i++)
        {
            machine.incrementInstret();
        }

        REQUIRE(machine.readCSR(CSR::MINSTRET) == initial + 100);
    }
}

TEST_CASE("CSR - Time Register", "[CSR]")
{
    Machine machine;

    SECTION("TIME mirrors CYCLE")
    {
        machine.incrementCycle();
        REQUIRE(machine.readCSR(CSR::TIME) == machine.readCSR(CSR::CYCLE));
        REQUIRE(machine.readCSR(CSR::TIMEH) == machine.readCSR(CSR::CYCLEH));
    }
}

TEST_CASE("CSR - Unimplemented Registers", "[CSR]")
{
    Machine machine;

    SECTION("Read unimplemented CSR returns 0")
    {
        uint32_t value = machine.readCSR(0x999); // Invalid CSR address
        REQUIRE(value == 0);
    }

    SECTION("Write to unimplemented CSR is ignored")
    {
        machine.writeCSR(0x999, 0x12345678);
        uint32_t value = machine.readCSR(0x999);
        REQUIRE(value == 0); // Should still be 0
    }
}

TEST_CASE("CSR - isReadOnly and isValidAddress", "[CSR]")
{
    SECTION("Read-only CSRs")
    {
        REQUIRE(CSR::isReadOnly(CSR::MVENDORID) == true);
        REQUIRE(CSR::isReadOnly(CSR::MARCHID) == true);
        REQUIRE(CSR::isReadOnly(CSR::MIMPID) == true);
        REQUIRE(CSR::isReadOnly(CSR::MHARTID) == true);
        REQUIRE(CSR::isReadOnly(CSR::CYCLE) == true);
        REQUIRE(CSR::isReadOnly(CSR::TIME) == true);
        REQUIRE(CSR::isReadOnly(CSR::INSTRET) == true);
    }

    SECTION("Read-write CSRs")
    {
        REQUIRE(CSR::isReadOnly(CSR::MSTATUS) == false);
        REQUIRE(CSR::isReadOnly(CSR::MTVEC) == false);
        REQUIRE(CSR::isReadOnly(CSR::MEPC) == false);
        REQUIRE(CSR::isReadOnly(CSR::MCAUSE) == false);
        REQUIRE(CSR::isReadOnly(CSR::MSCRATCH) == false);
        REQUIRE(CSR::isReadOnly(CSR::MCYCLE) == false);
        REQUIRE(CSR::isReadOnly(CSR::MINSTRET) == false);
    }

    SECTION("Valid CSR addresses")
    {
        REQUIRE(CSR::isValidAddress(CSR::MSTATUS) == true);
        REQUIRE(CSR::isValidAddress(CSR::MTVEC) == true);
        REQUIRE(CSR::isValidAddress(CSR::CYCLE) == true);
        REQUIRE(CSR::isValidAddress(0x999) == false);
    }
}
