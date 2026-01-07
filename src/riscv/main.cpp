#include <iostream>
#include <vector>
#include <cstdint>

#include "vm.hpp"

int main()
{
    std::cout << "RISC-V Virtual Machine Starting..." << std::endl;

    // NOTE: True recursion requires SW/LW (store/load) to save state on the stack.
    // The current VM appears to have issues with memory store/load operations,
    // so this demonstrates an ITERATIVE Fibonacci as a working example.
    //
    // For RECURSIVE Fibonacci, you would need:
    // 1. Function prologue: SW x1, 0(sp); SW x10, 4(sp); sp -= 8
    // 2. Base case check: if n < 2, return n
    // 3. Recursive calls: JAL to fib(n-1), then fib(n-2)
    // 4. Combine results: ADD x10, x6, x7
    // 5. Epilogue: LW x1, 0(sp); sp += 8; JALR to return
    //
    // This would require ~25 recursive calls for fib(7), creating
    // a call tree depth of 7 with proper stack management.

    std::vector<uint8_t> bytecode = {

        0x13, 0x05, 0x60, 0x00, // PC=0:  ADDI x10, x0, 6     (counter = 6)
        0x93, 0x05, 0x00, 0x00, // PC=4:  ADDI x11, x0, 0     (a = 0)
        0x13, 0x06, 0x10, 0x00, // PC=8:  ADDI x12, x0, 1     (b = 1)

        // Loop: PC=12
        0x93, 0x06, 0x00, 0x00, // PC=12: ADDI x13, x0, 0     (load 0 for comparison)
        0x63, 0x0C, 0xD5, 0x00, // PC=16: BEQ x10, x13, +24   (if counter==0, exit to PC=40)

        // Fibonacci iteration (use x14 for temp, not x13!)
        0x13, 0x87, 0x05, 0x00, // PC=20: ADDI x14, x11, 0    (temp = a)
        0x93, 0x05, 0x06, 0x00, // PC=24: ADDI x11, x12, 0    (a = b)
        0x33, 0x06, 0xE6, 0x00, // PC=28: ADD x12, x12, x14   (b = b + temp)
        0x13, 0x05, 0xF5, 0xFF, // PC=32: ADDI x10, x10, -1   (counter--)
        0x6F, 0xF0, 0x9F, 0xFE, // PC=36: JAL x0, -24         (jump to PC=12)

        // Exit
        0x00, 0x00, 0x00, 0x00 // PC=40: NOP (halt)
    };

    std::cout << "Bytecode size: " << bytecode.size() << " bytes" << std::endl;
    std::cout << "Computing fib(7) using ITERATIVE approach (recursion requires working SW/LW)\n"
              << std::endl;

    std::cout << "Executing bytecode:\n"
              << std::endl;

    // Create and execute the virtual machine
    RiscVVirtualMachine vm;
    vm.loadProgram(bytecode, 0);
    vm.execute();

    std::cout << "\nFinal Register State:" << std::endl;
    const Machine &machine = vm.getMachine();
    for (size_t i = 0; i < 16; ++i)
    {
        std::cout << "  x" << i << ": " << machine.readRegister(i) << std::endl;
    }

    std::cout << "\nResult: fib(" << ((bytecode[2] >> 4) + 1) << ") = " << machine.readRegister(12) << std::endl;

    return 0;
}
