#ifndef VM_HPP
#define VM_HPP

#include "riscv-instructions/instructions.hpp"
#include "riscv-instruction_factory.hpp"
#include "Machine.hpp"
#include "CSR.hpp"
#include <vector>
#include <variant>

// RISC-V Virtual Machine Implementation
class RiscVVirtualMachine
{
private:
    Machine machine;

    // Fetch 32-bit instruction word from memory at given address (using template)
    inline uint32_t fetchInstruction(uint32_t address) const
    {
        if (!machine.isMemoryAccessValid<uint32_t>(address))
        {
            return 0; // Return NOP or handle error
        }
        return machine.readMem<uint32_t>(address);
    }

public:
    RiscVVirtualMachine() = default;

    // Load bytecode into memory at specified address
    void loadProgram(const std::vector<uint8_t> &bytecode, uint32_t start_address = 0)
    {
        for (size_t i = 0; i < bytecode.size(); ++i)
        {
            machine.writeMemoryByte(start_address + i, bytecode[i]);
        }
        machine.setPC(start_address);
    }

    // Execute instructions from memory using PC
    void execute(uint32_t max_instructions = 10000)
    {
        uint32_t instruction_count = 0;

        while (instruction_count < max_instructions)
        {
            // Check for pending interrupts before fetching instruction
            machine.checkAndHandleInterrupts();

            // Check if PC is aligned (must be 4-byte aligned for 32-bit instructions)
            if ((machine.getPC() % 4) != 0)
            {
                machine.raiseException(ExceptionCause::INSTRUCTION_ADDRESS_MISALIGNED, machine.getPC());
                continue;
            }

            // Check if PC is within valid memory bounds
            if (!machine.isMemoryAccessValid<uint32_t>(machine.getPC()))
            {
                machine.raiseException(ExceptionCause::INSTRUCTION_ACCESS_FAULT, machine.getPC());
                break; // Halt if we can't fetch instructions
            }

            // Fetch instruction from memory at PC
            uint32_t instr_word = fetchInstruction(machine.getPC());

            // Check for halt condition (all zeros)
            if (instr_word == 0)
            {
                break; // Halt on zero instruction (NOP/end of program)
            }

            // Decode instruction using optimized template-based dispatch
            InstructionVariant instruction = decodeInstructionOptimized(instr_word);

            // Execute instruction (instruction will update PC)
            // Note: instruction may raise exceptions internally
            std::visit([this](const auto &instr)
                       { instr.execute(machine); },
                       instruction);

            // Increment counters
            machine.incrementCycle();
            machine.incrementInstret();
            instruction_count++;

            // Update timer (increments with each instruction)
            machine.getCSR().incrementTime();

            // Check if timer interrupt should be triggered
            uint64_t time = machine.getCSR().getTime();
            uint32_t mtimecmp = machine.readCSR(CSR::MTIMECMP);
            if (time >= mtimecmp)
            {
                // Set machine timer interrupt pending
                machine.setInterruptPending(InterruptBit::MTIP);
            }

            static std::array<uint32_t, 16> prev_registers = {};
            for (size_t i = 0; i < 16; ++i)
            {
                uint32_t current = machine.readRegister(i);
                if (current != prev_registers[i])
                {
                    std::cout << "  x" << i << ": " << prev_registers[i] << " -> " << current << std::endl;
                    prev_registers[i] = current;
                }
            }
        }
    }

    // Get machine state for testing/debugging
    Machine &getMachine() { return machine; }
    const Machine &getMachine() const { return machine; }

    // Get CSR for timer access
    CSR &getCSR() { return machine.getCSR(); }
    const CSR &getCSR() const { return machine.getCSR(); }
};

#endif // VM_HPP
