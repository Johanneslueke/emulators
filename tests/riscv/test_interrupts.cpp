#include "../catch2/catch_amalgamated.hpp"
#include "../../src/riscv/Machine.hpp"
#include "../../src/riscv/CSR.hpp"

TEST_CASE("Interrupt management", "[interrupts]")
{
    Machine machine;

    SECTION("Initial state has no pending interrupts")
    {
        uint32_t cause;
        REQUIRE(machine.hasPendingInterrupt(cause) == false);
        REQUIRE(machine.readCSR(CSR::MIP) == 0);
    }

    SECTION("Set and clear interrupt pending bits")
    {
        // Set machine software interrupt pending
        machine.setInterruptPending(InterruptBit::MSIP);
        REQUIRE((machine.readCSR(CSR::MIP) & (1U << InterruptBit::MSIP)) != 0);

        // Clear machine software interrupt
        machine.clearInterruptPending(InterruptBit::MSIP);
        REQUIRE((machine.readCSR(CSR::MIP) & (1U << InterruptBit::MSIP)) == 0);
    }

    SECTION("Interrupt pending but not enabled")
    {
        // Set MTIP pending
        machine.setInterruptPending(InterruptBit::MTIP);

        // Interrupts disabled (MIE bit clear)
        machine.writeCSR(CSR::MSTATUS, 0x00);
        machine.writeCSR(CSR::MIE, 0xFF); // All interrupt types enabled

        uint32_t cause;
        REQUIRE(machine.hasPendingInterrupt(cause) == false);
    }

    SECTION("Interrupt pending and enabled")
    {
        // Enable machine interrupts globally
        machine.writeCSR(CSR::MSTATUS, 0x08); // MIE bit set

        // Enable machine timer interrupt
        machine.writeCSR(CSR::MIE, 1U << InterruptBit::MTIP);

        // Set timer interrupt pending
        machine.setInterruptPending(InterruptBit::MTIP);

        uint32_t cause;
        REQUIRE(machine.hasPendingInterrupt(cause) == true);
        REQUIRE(cause == InterruptCause::MACHINE_TIMER);
    }

    SECTION("Interrupt priority order")
    {
        // Enable all interrupts
        machine.writeCSR(CSR::MSTATUS, 0x08); // MIE bit
        machine.writeCSR(CSR::MIE, 0xFFFFFFFF);

        // Set multiple interrupts pending
        machine.setInterruptPending(InterruptBit::MTIP); // Timer
        machine.setInterruptPending(InterruptBit::MSIP); // Software
        machine.setInterruptPending(InterruptBit::MEIP); // External

        uint32_t cause;
        REQUIRE(machine.hasPendingInterrupt(cause) == true);
        // MEI has highest priority (11)
        REQUIRE(cause == InterruptCause::MACHINE_EXTERNAL);
    }
}

TEST_CASE("Interrupt handling with traps", "[interrupts][traps]")
{
    Machine machine;

    SECTION("Machine timer interrupt trap in direct mode")
    {
        // Setup trap handler
        machine.writeCSR(CSR::MTVEC, 0x80000000); // Direct mode (bit 0-1 = 00)

        // Enable interrupts
        machine.writeCSR(CSR::MSTATUS, 0x08); // MIE bit
        machine.writeCSR(CSR::MIE, 1U << InterruptBit::MTIP);

        // Set PC
        machine.setPC(0x1000);

        // Trigger timer interrupt
        machine.setInterruptPending(InterruptBit::MTIP);
        machine.checkAndHandleInterrupts();

        // Should have trapped
        REQUIRE(machine.getPC() == 0x80000000); // Direct to base
        REQUIRE(machine.readCSR(CSR::MEPC) == 0x1000);
        REQUIRE(machine.readCSR(CSR::MCAUSE) == InterruptCause::MACHINE_TIMER);
        REQUIRE(machine.getPrivilegeMode() == PrivilegeMode::Machine);

        // MIE should be disabled
        uint32_t mstatus = machine.readCSR(CSR::MSTATUS);
        REQUIRE((mstatus & 0x08) == 0); // MIE cleared
    }

    SECTION("Machine timer interrupt trap in vectored mode")
    {
        // Setup trap handler in vectored mode
        machine.writeCSR(CSR::MTVEC, 0x80000001); // Vectored mode (bit 0 = 1)

        // Enable interrupts
        machine.writeCSR(CSR::MSTATUS, 0x08);
        machine.writeCSR(CSR::MIE, 1U << InterruptBit::MTIP);

        machine.setPC(0x1000);

        // Trigger timer interrupt
        machine.setInterruptPending(InterruptBit::MTIP);
        machine.checkAndHandleInterrupts();

        // Should vector to base + 4*cause (cause=7 for MTIP)
        REQUIRE(machine.getPC() == (0x80000000 + 7 * 4));
        REQUIRE(machine.readCSR(CSR::MCAUSE) == InterruptCause::MACHINE_TIMER);
    }

    SECTION("Return from interrupt restores state")
    {
        // Setup
        machine.writeCSR(CSR::MTVEC, 0x80000000);
        machine.writeCSR(CSR::MSTATUS, 0x08); // MIE set
        machine.writeCSR(CSR::MIE, 1U << InterruptBit::MSIP);
        machine.setPC(0x1000);

        // Trigger interrupt
        machine.setInterruptPending(InterruptBit::MSIP);
        machine.checkAndHandleInterrupts();

        // Clear pending interrupt
        machine.clearInterruptPending(InterruptBit::MSIP);

        // Return from trap
        machine.returnFromTrap();

        // Should restore PC and MIE
        REQUIRE(machine.getPC() == 0x1000);
        uint32_t mstatus = machine.readCSR(CSR::MSTATUS);
        REQUIRE((mstatus & 0x08) != 0); // MIE restored
    }
}

TEST_CASE("Exception handling", "[exceptions][traps]")
{
    Machine machine;

    SECTION("ECALL exception from M-mode")
    {
        machine.writeCSR(CSR::MTVEC, 0x80000000);
        machine.setPrivilegeMode(PrivilegeMode::Machine);
        machine.setPC(0x1000);

        machine.raiseException(ExceptionCause::ECALL_FROM_M_MODE, 0);

        REQUIRE(machine.getPC() == 0x80000000);
        REQUIRE(machine.readCSR(CSR::MEPC) == 0x1000);
        REQUIRE(machine.readCSR(CSR::MCAUSE) == ExceptionCause::ECALL_FROM_M_MODE);
    }

    SECTION("ECALL exception from U-mode")
    {
        machine.writeCSR(CSR::MTVEC, 0x80000000);
        machine.setPrivilegeMode(PrivilegeMode::User);
        machine.setPC(0x2000);

        machine.raiseException(ExceptionCause::ECALL_FROM_U_MODE, 0);

        REQUIRE(machine.getPC() == 0x80000000);
        REQUIRE(machine.readCSR(CSR::MEPC) == 0x2000);
        REQUIRE(machine.readCSR(CSR::MCAUSE) == ExceptionCause::ECALL_FROM_U_MODE);
        REQUIRE(machine.getPrivilegeMode() == PrivilegeMode::Machine);
    }

    SECTION("Breakpoint exception")
    {
        machine.writeCSR(CSR::MTVEC, 0x80000000);
        machine.setPC(0x1000);

        machine.raiseException(ExceptionCause::BREAKPOINT, 0x1000);

        REQUIRE(machine.getPC() == 0x80000000);
        REQUIRE(machine.readCSR(CSR::MCAUSE) == ExceptionCause::BREAKPOINT);
        REQUIRE(machine.readCSR(CSR::MTVAL) == 0x1000);
    }

    SECTION("Instruction address misaligned exception")
    {
        machine.writeCSR(CSR::MTVEC, 0x80000000);
        machine.setPC(0x1002); // Misaligned (not 4-byte aligned)

        machine.raiseException(ExceptionCause::INSTRUCTION_ADDRESS_MISALIGNED, 0x1002);

        REQUIRE(machine.getPC() == 0x80000000);
        REQUIRE(machine.readCSR(CSR::MCAUSE) == ExceptionCause::INSTRUCTION_ADDRESS_MISALIGNED);
        REQUIRE(machine.readCSR(CSR::MTVAL) == 0x1002);
    }

    SECTION("Load address misaligned exception")
    {
        machine.writeCSR(CSR::MTVEC, 0x80000000);
        machine.setPC(0x1000);

        machine.raiseException(ExceptionCause::LOAD_ADDRESS_MISALIGNED, 0xABCD);

        REQUIRE(machine.readCSR(CSR::MCAUSE) == ExceptionCause::LOAD_ADDRESS_MISALIGNED);
        REQUIRE(machine.readCSR(CSR::MTVAL) == 0xABCD);
    }

    SECTION("Illegal instruction exception")
    {
        machine.writeCSR(CSR::MTVEC, 0x80000000);
        machine.setPC(0x1000);

        machine.raiseException(ExceptionCause::ILLEGAL_INSTRUCTION, 0xDEADBEEF);

        REQUIRE(machine.readCSR(CSR::MCAUSE) == ExceptionCause::ILLEGAL_INSTRUCTION);
        REQUIRE(machine.readCSR(CSR::MTVAL) == 0xDEADBEEF);
    }
}

TEST_CASE("Exception and interrupt delegation", "[delegation][supervisor]")
{
    Machine machine;

    SECTION("Exception delegation to S-mode")
    {
        // Setup M-mode and S-mode trap handlers
        machine.writeCSR(CSR::MTVEC, 0x80000000);
        machine.writeCSR(CSR::STVEC, 0x81000000);

        // Delegate ECALL from U-mode to S-mode
        machine.writeCSR(CSR::MEDELEG, 1U << ExceptionCause::ECALL_FROM_U_MODE);

        // Start in U-mode
        machine.setPrivilegeMode(PrivilegeMode::User);
        machine.setPC(0x2000);

        // Trigger ECALL
        machine.raiseException(ExceptionCause::ECALL_FROM_U_MODE, 0);

        // Should trap to S-mode, not M-mode
        REQUIRE(machine.getPC() == 0x81000000); // STVEC
        REQUIRE(machine.readCSR(CSR::SEPC) == 0x2000);
        REQUIRE(machine.readCSR(CSR::SCAUSE) == ExceptionCause::ECALL_FROM_U_MODE);
        REQUIRE(machine.getPrivilegeMode() == PrivilegeMode::Supervisor);
    }

    SECTION("Interrupt delegation to S-mode")
    {
        // Setup handlers
        machine.writeCSR(CSR::MTVEC, 0x80000000);
        machine.writeCSR(CSR::STVEC, 0x81000000);

        // Delegate supervisor timer interrupt to S-mode
        machine.writeCSR(CSR::MIDELEG, 1U << InterruptBit::STIP);

        // Enable interrupts in S-mode
        machine.setPrivilegeMode(PrivilegeMode::Supervisor);
        machine.writeCSR(CSR::SSTATUS, 0x02); // SIE bit
        machine.writeCSR(CSR::SIE, 1U << InterruptBit::STIP);
        machine.setPC(0x3000);

        // Trigger supervisor timer interrupt
        machine.setInterruptPending(InterruptBit::STIP);
        machine.checkAndHandleInterrupts();

        // Should trap to S-mode handler
        REQUIRE(machine.getPC() == 0x81000000);
        REQUIRE(machine.readCSR(CSR::SEPC) == 0x3000);
        REQUIRE(machine.getPrivilegeMode() == PrivilegeMode::Supervisor);
    }

    SECTION("No delegation from M-mode")
    {
        // Setup delegation
        machine.writeCSR(CSR::MTVEC, 0x80000000);
        machine.writeCSR(CSR::STVEC, 0x81000000);
        machine.writeCSR(CSR::MEDELEG, 1U << ExceptionCause::ECALL_FROM_U_MODE);

        // But start in M-mode
        machine.setPrivilegeMode(PrivilegeMode::Machine);
        machine.setPC(0x1000);

        // Trigger ECALL from U-mode exception
        machine.raiseException(ExceptionCause::ECALL_FROM_U_MODE, 0);

        // Should NOT delegate (already in M-mode)
        REQUIRE(machine.getPC() == 0x80000000); // MTVEC, not STVEC
        REQUIRE(machine.readCSR(CSR::MEPC) == 0x1000);
        REQUIRE(machine.getPrivilegeMode() == PrivilegeMode::Machine);
    }
}

TEST_CASE("Timer functionality", "[timer][interrupts]")
{
    Machine machine;

    SECTION("Timer increments")
    {
        uint64_t initial_time = machine.getCSR().getTime();

        machine.getCSR().incrementTime();
        REQUIRE(machine.getCSR().getTime() == initial_time + 1);

        machine.getCSR().incrementTime();
        REQUIRE(machine.getCSR().getTime() == initial_time + 2);
    }

    SECTION("Timer compare triggers interrupt")
    {
        // Set timer compare value
        machine.writeCSR(CSR::MTIMECMP, 10);

        // Increment time to match
        for (int i = 0; i < 10; ++i)
        {
            machine.getCSR().incrementTime();
        }

        // Time should be >= MTIMECMP
        REQUIRE(machine.getCSR().getTime() >= 10);

        // In real VM execution loop, this would trigger MTIP
        // We can simulate it here
        if (machine.getCSR().getTime() >= machine.readCSR(CSR::MTIMECMP))
        {
            machine.setInterruptPending(InterruptBit::MTIP);
        }

        REQUIRE((machine.readCSR(CSR::MIP) & (1U << InterruptBit::MTIP)) != 0);
    }

    SECTION("Timer comparison with large values")
    {
        machine.writeCSR(CSR::MTIMECMP, 0xFFFFFFFF);

        // Increment many times
        for (int i = 0; i < 100; ++i)
        {
            machine.getCSR().incrementTime();
        }

        // Should not have reached MTIMECMP yet
        REQUIRE(machine.getCSR().getTime() < 0xFFFFFFFF);
    }
}

TEST_CASE("MTVEC mode handling", "[traps][mtvec]")
{
    Machine machine;

    SECTION("Direct mode for interrupts")
    {
        machine.writeCSR(CSR::MTVEC, 0x80000000); // Direct mode (bits 0-1 = 00)
        machine.writeCSR(CSR::MSTATUS, 0x08);
        machine.writeCSR(CSR::MIE, 1U << InterruptBit::MSIP);
        machine.setPC(0x1000);

        machine.setInterruptPending(InterruptBit::MSIP);
        machine.checkAndHandleInterrupts();

        // Direct mode: all traps go to base
        REQUIRE(machine.getPC() == 0x80000000);
    }

    SECTION("Vectored mode for interrupts")
    {
        machine.writeCSR(CSR::MTVEC, 0x80000001); // Vectored mode (bit 0 = 1)
        machine.writeCSR(CSR::MSTATUS, 0x08);
        machine.writeCSR(CSR::MIE, (1U << InterruptBit::MSIP) | (1U << InterruptBit::MTIP));
        machine.setPC(0x1000);

        // Test MSIP (cause=3)
        machine.setInterruptPending(InterruptBit::MSIP);
        machine.checkAndHandleInterrupts();
        REQUIRE(machine.getPC() == (0x80000000 + 3 * 4));

        // Reset
        machine.clearInterruptPending(InterruptBit::MSIP);
        machine.returnFromTrap();

        // Test MTIP (cause=7)
        machine.setInterruptPending(InterruptBit::MTIP);
        machine.checkAndHandleInterrupts();
        REQUIRE(machine.getPC() == (0x80000000 + 7 * 4));
    }

    SECTION("Exceptions always use base address in vectored mode")
    {
        machine.writeCSR(CSR::MTVEC, 0x80000001); // Vectored mode
        machine.setPC(0x1000);

        // Trigger exception
        machine.raiseException(ExceptionCause::ILLEGAL_INSTRUCTION, 0);

        // Exceptions go to base even in vectored mode
        REQUIRE(machine.getPC() == 0x80000000);
    }
}

TEST_CASE("Nested interrupts and privilege", "[interrupts][privilege]")
{
    Machine machine;

    SECTION("Interrupt disables further interrupts")
    {
        machine.writeCSR(CSR::MTVEC, 0x80000000);
        machine.writeCSR(CSR::MSTATUS, 0x08); // MIE set
        machine.writeCSR(CSR::MIE, 0xFFFFFFFF);
        machine.setPC(0x1000);

        // First interrupt
        machine.setInterruptPending(InterruptBit::MTIP);
        machine.checkAndHandleInterrupts();

        // MIE should be cleared after trap
        uint32_t mstatus = machine.readCSR(CSR::MSTATUS);
        REQUIRE((mstatus & 0x08) == 0);

        // Second interrupt should not be taken
        machine.setInterruptPending(InterruptBit::MSIP);
        uint32_t pc_before = machine.getPC();
        machine.checkAndHandleInterrupts();
        REQUIRE(machine.getPC() == pc_before); // No trap
    }

    SECTION("Re-enable interrupts in handler")
    {
        machine.writeCSR(CSR::MTVEC, 0x80000000);
        machine.writeCSR(CSR::MSTATUS, 0x08);
        machine.writeCSR(CSR::MIE, 0xFFFFFFFF);
        machine.setPC(0x1000);

        // First interrupt
        machine.setInterruptPending(InterruptBit::MTIP);
        machine.checkAndHandleInterrupts();
        machine.clearInterruptPending(InterruptBit::MTIP);

        // Re-enable interrupts manually (simulating handler)
        uint32_t mstatus = machine.readCSR(CSR::MSTATUS);
        machine.writeCSR(CSR::MSTATUS, mstatus | 0x08);

        // Now second interrupt can be taken
        machine.setInterruptPending(InterruptBit::MSIP);
        uint32_t mepc_before = machine.readCSR(CSR::MEPC);
        machine.checkAndHandleInterrupts();

        // Should have nested
        REQUIRE(machine.readCSR(CSR::MEPC) == 0x80000000); // Handler PC
        REQUIRE(machine.readCSR(CSR::MEPC) != mepc_before);
    }
}
