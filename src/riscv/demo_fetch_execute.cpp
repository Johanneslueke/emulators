#include "vm.hpp"
#include <iostream>
#include <iomanip>

int main()
{
    RiscVVirtualMachine vm;

    std::cout << "=== RISC-V Virtual Machine - Fetch-Decode-Execute Demo ===" << std::endl
              << std::endl;

    // Simple program that demonstrates fetch-execute from memory
    // 1. ADDI x1, x0, 10   (x1 = 10)
    // 2. ADDI x2, x0, 20   (x2 = 20)
    // 3. ADD  x3, x1, x2   (x3 = x1 + x2 = 30)
    // 4. SUB  x4, x2, x1   (x4 = x2 - x1 = 10)
    // 5. ADDI x5, x0, 100  (x5 = 100)
    // 6. NOP               (halt)

    std::vector<uint8_t> program = {
        // ADDI x1, x0, 10
        0x93, 0x00, 0xA0, 0x00,
        // ADDI x2, x0, 20
        0x13, 0x01, 0x40, 0x01,
        // ADD x3, x1, x2  (x3 = x1 + x2)
        0xB3, 0x81, 0x20, 0x00,
        // SUB x4, x2, x1  (x4 = x2 - x1)
        0x33, 0x02, 0x11, 0x40,
        // ADDI x5, x0, 100
        0x93, 0x02, 0x40, 0x06,
        // NOP (halt)
        0x00, 0x00, 0x00, 0x00};

    std::cout << "Loading program into memory..." << std::endl;
    std::cout << "Program size: " << program.size() << " bytes" << std::endl;
    std::cout << "Instructions:" << std::endl;
    std::cout << "  1. ADDI x1, x0, 10   (x1 = 10)" << std::endl;
    std::cout << "  2. ADDI x2, x0, 20   (x2 = 20)" << std::endl;
    std::cout << "  3. ADD  x3, x1, x2   (x3 = 30)" << std::endl;
    std::cout << "  4. SUB  x4, x2, x1   (x4 = 10)" << std::endl;
    std::cout << "  5. ADDI x5, x0, 100  (x5 = 100)" << std::endl;
    std::cout << "  6. NOP               (halt)" << std::endl
              << std::endl;

    // Load program at address 0
    vm.loadProgram(program, 0);

    std::cout << "Executing program (fetch-decode-execute cycle)..." << std::endl
              << std::endl;

    // Execute the program
    vm.execute(1000); // Max 1000 instructions to prevent infinite loops

    // Display results
    const Machine &machine = vm.getMachine();

    std::cout << "=== Execution Complete ===" << std::endl
              << std::endl;
    std::cout << "Register State:" << std::endl;
    std::cout << "  x0 (zero): " << std::setw(3) << machine.readRegister(0) << std::endl;
    std::cout << "  x1:        " << std::setw(3) << machine.readRegister(1) << " (expected: 10)" << std::endl;
    std::cout << "  x2:        " << std::setw(3) << machine.readRegister(2) << " (expected: 20)" << std::endl;
    std::cout << "  x3:        " << std::setw(3) << machine.readRegister(3) << " (expected: 30)" << std::endl;
    std::cout << "  x4:        " << std::setw(3) << machine.readRegister(4) << " (expected: 10)" << std::endl;
    std::cout << "  x5:        " << std::setw(3) << machine.readRegister(5) << " (expected: 100)" << std::endl;
    std::cout << std::endl;
    std::cout << "Final PC: 0x" << std::hex << machine.getPC() << std::dec << " (" << machine.getPC() << " bytes)" << std::endl;

    // Verify results
    bool success = (machine.readRegister(1) == 10 &&
                    machine.readRegister(2) == 20 &&
                    machine.readRegister(3) == 30 &&
                    machine.readRegister(4) == 10 &&
                    machine.readRegister(5) == 100);

    std::cout << std::endl;
    std::cout << "Status: " << (success ? "✓ SUCCESS" : "✗ FAILED") << std::endl;

    return success ? 0 : 1;
}
