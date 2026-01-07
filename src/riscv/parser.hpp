#ifndef PARSER_HPP
#define PARSER_HPP

#include "riscv-instructions/instructions.hpp"
#include "riscv-instruction_factory.hpp"
#include "memory_utils.hpp"
#include <vector>
#include <cstdint>
#include <iostream>

// ByteCode Parser - now using optimized template-based factory
class ByteCodeParser
{
public:
    ByteCodeParser(const std::vector<uint8_t> &bytecode) : bytecode_(bytecode) {}

    std::vector<InstructionVariant> parse()
    {
        std::vector<InstructionVariant> instructions;
        instructions.reserve(bytecode_.size() / 4); // Reserve space for efficiency

        for (size_t i = 0; i + 4 <= bytecode_.size(); i += 4)
        {
#ifdef DEBUG_TRACE
            std::cout << "Parsing instruction at byte offset: " << i << std::endl;
#endif
            // Use template-based memory read for efficiency
            uint32_t instr_word = readMemory<uint32_t>(bytecode_, i);

            uint8_t opcode = instr_word & 0x7F;

            // Use optimized template-based decoder
            if (isValidOpcodeRuntime(opcode))
            {
                instructions.push_back(decodeInstructionOptimized(instr_word));
            }
            else
            {
#ifdef DEBUG_TRACE
                std::cerr << "Unknown opcode: 0x" << std::hex << (int)opcode << std::dec << std::endl;
#endif
            }
        }

        return instructions;
    }

private:
    std::vector<uint8_t> bytecode_;
};

#endif // PARSER_HPP
