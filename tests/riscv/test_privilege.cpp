#include "../catch2/catch_amalgamated.hpp"
#include "../../src/riscv/Machine.hpp"
#include "../../src/riscv/CSR.hpp"

TEST_CASE("Privilege Modes - Initial State", "[privilege]")
{
    Machine machine;

    SECTION("Machine starts in Machine mode")
    {
        REQUIRE(machine.getPrivilegeMode() == PrivilegeMode::Machine);
    }
}

TEST_CASE("Privilege Modes - Mode Switching", "[privilege]")
{
    Machine machine;

    SECTION("Can switch to User mode")
    {
        machine.setPrivilegeMode(PrivilegeMode::User);
        REQUIRE(machine.getPrivilegeMode() == PrivilegeMode::User);
    }

    SECTION("Can switch to Supervisor mode")
    {
        machine.setPrivilegeMode(PrivilegeMode::Supervisor);
        REQUIRE(machine.getPrivilegeMode() == PrivilegeMode::Supervisor);
    }

    SECTION("Can switch back to Machine mode")
    {
        machine.setPrivilegeMode(PrivilegeMode::User);
        machine.setPrivilegeMode(PrivilegeMode::Machine);
        REQUIRE(machine.getPrivilegeMode() == PrivilegeMode::Machine);
    }
}

TEST_CASE("Privilege Modes - Trap Handling", "[privilege]")
{
    Machine machine;

    SECTION("takeTrap saves state correctly")
    {
        // Set up initial state
        machine.setPC(0x1000);
        machine.setPrivilegeMode(PrivilegeMode::User);
        machine.writeCSR(CSR::MTVEC, 0x80000000);

        // Take trap
        uint32_t cause = 0x0B; // Environment call from M-mode
        uint32_t tval = 0x1234;
        machine.takeTrap(cause, tval);

        // Check saved state
        REQUIRE(machine.readCSR(CSR::MEPC) == 0x1000);
        REQUIRE(machine.readCSR(CSR::MCAUSE) == cause);
        REQUIRE(machine.readCSR(CSR::MTVAL) == tval);

        // Check privilege switched to Machine
        REQUIRE(machine.getPrivilegeMode() == PrivilegeMode::Machine);

        // Check PC jumped to trap handler
        REQUIRE(machine.getPC() == 0x80000000);
    }

    SECTION("takeTrap saves previous privilege in MSTATUS.MPP")
    {
        machine.setPrivilegeMode(PrivilegeMode::User);
        machine.takeTrap(11, 0);

        uint32_t mstatus = machine.readCSR(CSR::MSTATUS);
        uint32_t mpp = (mstatus >> 11) & 0x3;
        REQUIRE(mpp == 0); // User mode = 0
    }

    SECTION("takeTrap disables interrupts")
    {
        // Enable interrupts
        machine.setCSRBits(CSR::MSTATUS, 0x8); // MIE bit

        machine.takeTrap(11, 0);

        uint32_t mstatus = machine.readCSR(CSR::MSTATUS);
        REQUIRE((mstatus & 0x8) == 0); // MIE should be cleared
    }

    SECTION("takeTrap saves MIE to MPIE")
    {
        // Enable interrupts
        machine.setCSRBits(CSR::MSTATUS, 0x8); // MIE bit

        machine.takeTrap(11, 0);

        uint32_t mstatus = machine.readCSR(CSR::MSTATUS);
        REQUIRE((mstatus & 0x80) != 0); // MPIE should be set
    }
}

TEST_CASE("Privilege Modes - Return from Trap", "[privilege]")
{
    Machine machine;

    SECTION("returnFromTrap restores privilege mode")
    {
        // Setup: User mode calls trap, returns
        machine.setPrivilegeMode(PrivilegeMode::User);
        machine.setPC(0x1000);
        machine.writeCSR(CSR::MTVEC, 0x80000000);

        machine.takeTrap(11, 0);
        REQUIRE(machine.getPrivilegeMode() == PrivilegeMode::Machine);

        machine.returnFromTrap();
        REQUIRE(machine.getPrivilegeMode() == PrivilegeMode::User);
    }

    SECTION("returnFromTrap restores PC")
    {
        machine.setPC(0x2000);
        machine.writeCSR(CSR::MTVEC, 0x80000000);

        machine.takeTrap(11, 0);
        machine.returnFromTrap();

        REQUIRE(machine.getPC() == 0x2000);
    }

    SECTION("returnFromTrap restores interrupt enable")
    {
        // Enable interrupts
        machine.setCSRBits(CSR::MSTATUS, 0x8); // MIE bit

        machine.takeTrap(11, 0);

        uint32_t mstatus = machine.readCSR(CSR::MSTATUS);
        REQUIRE((mstatus & 0x8) == 0); // MIE cleared during trap

        machine.returnFromTrap();

        mstatus = machine.readCSR(CSR::MSTATUS);
        REQUIRE((mstatus & 0x8) != 0); // MIE restored
    }

    SECTION("returnFromTrap sets MPIE")
    {
        machine.takeTrap(11, 0);
        machine.returnFromTrap();

        uint32_t mstatus = machine.readCSR(CSR::MSTATUS);
        REQUIRE((mstatus & 0x80) != 0); // MPIE should be set
    }

    SECTION("returnFromTrap clears MPP to User")
    {
        machine.setPrivilegeMode(PrivilegeMode::Supervisor);
        machine.takeTrap(11, 0);
        machine.returnFromTrap();

        uint32_t mstatus = machine.readCSR(CSR::MSTATUS);
        uint32_t mpp = (mstatus >> 11) & 0x3;
        REQUIRE(mpp == 0); // Should be User mode
    }
}

TEST_CASE("CSR Privilege - Access Control", "[privilege]")
{
    SECTION("getMinPrivilege extracts correct privilege level")
    {
        REQUIRE(CSR::getMinPrivilege(CSR::MSTATUS) == 3); // Machine CSR (0x3xx)
        REQUIRE(CSR::getMinPrivilege(CSR::SSTATUS) == 1); // Supervisor CSR (0x1xx)
        REQUIRE(CSR::getMinPrivilege(CSR::CYCLE) == 0);   // User counter (0xCxx but accessible from U)
        REQUIRE(CSR::getMinPrivilege(CSR::MCYCLE) == 3);  // Machine counter (0xBxx)
    }

    SECTION("Machine mode can access all CSRs")
    {
        REQUIRE(CSR::isAccessAllowed(CSR::MSTATUS, 3) == true);
        REQUIRE(CSR::isAccessAllowed(CSR::SSTATUS, 3) == true);
        REQUIRE(CSR::isAccessAllowed(CSR::CYCLE, 3) == true);
    }

    SECTION("Supervisor mode can access S and U CSRs")
    {
        REQUIRE(CSR::isAccessAllowed(CSR::MSTATUS, 1) == false);
        REQUIRE(CSR::isAccessAllowed(CSR::SSTATUS, 1) == true);
        REQUIRE(CSR::isAccessAllowed(CSR::CYCLE, 1) == true);
    }

    SECTION("User mode can only access U CSRs")
    {
        REQUIRE(CSR::isAccessAllowed(CSR::MSTATUS, 0) == false);
        REQUIRE(CSR::isAccessAllowed(CSR::SSTATUS, 0) == false);
        REQUIRE(CSR::isAccessAllowed(CSR::CYCLE, 0) == true);
        REQUIRE(CSR::isAccessAllowed(CSR::TIME, 0) == true);
    }
}

TEST_CASE("Supervisor CSRs - Initialization", "[privilege]")
{
    Machine machine;

    SECTION("Supervisor CSRs initialized to zero")
    {
        REQUIRE(machine.readCSR(CSR::SSTATUS) == 0);
        REQUIRE(machine.readCSR(CSR::STVEC) == 0);
        REQUIRE(machine.readCSR(CSR::SEPC) == 0);
        REQUIRE(machine.readCSR(CSR::SCAUSE) == 0);
        REQUIRE(machine.readCSR(CSR::STVAL) == 0);
        REQUIRE(machine.readCSR(CSR::SIP) == 0);
        REQUIRE(machine.readCSR(CSR::SIE) == 0);
        REQUIRE(machine.readCSR(CSR::SSCRATCH) == 0);
        REQUIRE(machine.readCSR(CSR::SATP) == 0);
    }
}

TEST_CASE("Supervisor CSRs - Read/Write", "[privilege]")
{
    Machine machine;

    SECTION("Can write and read SSTATUS")
    {
        machine.writeCSR(CSR::SSTATUS, 0x00000122);
        REQUIRE(machine.readCSR(CSR::SSTATUS) == 0x00000122);
    }

    SECTION("Can write and read STVEC")
    {
        machine.writeCSR(CSR::STVEC, 0x80001000);
        REQUIRE(machine.readCSR(CSR::STVEC) == 0x80001000);
    }

    SECTION("Can write and read SEPC")
    {
        machine.writeCSR(CSR::SEPC, 0x10004000);
        REQUIRE(machine.readCSR(CSR::SEPC) == 0x10004000);
    }

    SECTION("Can write and read SCAUSE")
    {
        machine.writeCSR(CSR::SCAUSE, 0x8000000F);
        REQUIRE(machine.readCSR(CSR::SCAUSE) == 0x8000000F);
    }

    SECTION("Can write and read SATP")
    {
        machine.writeCSR(CSR::SATP, 0x80000001);
        REQUIRE(machine.readCSR(CSR::SATP) == 0x80000001);
    }
}

TEST_CASE("Supervisor CSRs - Validation", "[privilege]")
{
    SECTION("Supervisor CSRs are valid addresses")
    {
        REQUIRE(CSR::isValidAddress(CSR::SSTATUS) == true);
        REQUIRE(CSR::isValidAddress(CSR::STVEC) == true);
        REQUIRE(CSR::isValidAddress(CSR::SEPC) == true);
        REQUIRE(CSR::isValidAddress(CSR::SCAUSE) == true);
        REQUIRE(CSR::isValidAddress(CSR::STVAL) == true);
        REQUIRE(CSR::isValidAddress(CSR::SIP) == true);
        REQUIRE(CSR::isValidAddress(CSR::SIE) == true);
        REQUIRE(CSR::isValidAddress(CSR::SSCRATCH) == true);
        REQUIRE(CSR::isValidAddress(CSR::SATP) == true);
        REQUIRE(CSR::isValidAddress(CSR::SCOUNTEREN) == true);
    }

    SECTION("Supervisor CSRs are not read-only")
    {
        REQUIRE(CSR::isReadOnly(CSR::SSTATUS) == false);
        REQUIRE(CSR::isReadOnly(CSR::STVEC) == false);
        REQUIRE(CSR::isReadOnly(CSR::SEPC) == false);
    }
}

TEST_CASE("Privilege Modes - Exception Causes", "[privilege]")
{
    Machine machine;

    SECTION("ECALL from User mode has correct cause")
    {
        machine.setPrivilegeMode(PrivilegeMode::User);
        uint32_t expected_cause = 8 + 0; // ECALL from U-mode = 8

        machine.setPC(0x1000);
        machine.writeCSR(CSR::MTVEC, 0x80000000);
        machine.takeTrap(expected_cause, 0);

        REQUIRE(machine.readCSR(CSR::MCAUSE) == expected_cause);
    }

    SECTION("ECALL from Supervisor mode has correct cause")
    {
        machine.setPrivilegeMode(PrivilegeMode::Supervisor);
        uint32_t expected_cause = 8 + 1; // ECALL from S-mode = 9

        machine.setPC(0x1000);
        machine.writeCSR(CSR::MTVEC, 0x80000000);
        machine.takeTrap(expected_cause, 0);

        REQUIRE(machine.readCSR(CSR::MCAUSE) == expected_cause);
    }

    SECTION("ECALL from Machine mode has correct cause")
    {
        machine.setPrivilegeMode(PrivilegeMode::Machine);
        uint32_t expected_cause = 8 + 3; // ECALL from M-mode = 11

        machine.setPC(0x1000);
        machine.writeCSR(CSR::MTVEC, 0x80000000);
        machine.takeTrap(expected_cause, 0);

        REQUIRE(machine.readCSR(CSR::MCAUSE) == expected_cause);
    }
}
