#ifndef INSTRUCTIONS_HPP
#define INSTRUCTIONS_HPP

#include <iostream>
#include <cstdint>
#include <variant>
#include <array>
#include "RInstruction.hpp"
#include "IInstruction.hpp"
#include "SInstruction.hpp"
#include "BInstruction.hpp"
#include "UInstruction.hpp"
#include "JInstruction.hpp"

using Registers = std::array<uint32_t, 32>;

// Type-safe instruction storage using std::variant
using InstructionVariant = std::variant<
    RInstruction,
    IInstruction,
    SInstruction,
    BInstruction,
    UInstruction,
    JInstruction>;

#endif // INSTRUCTIONS_HPP
