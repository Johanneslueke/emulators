#ifndef INSTRUCTION_FACTORY_HPP
#define INSTRUCTION_FACTORY_HPP

#include "riscv-instructions/instructions.hpp"
#include <cstdint>
#include <type_traits>

// Compile-time opcode to instruction type mapping using template specialization
template <uint8_t Opcode>
struct OpcodeToType;

// Specializations for each opcode
template <>
struct OpcodeToType<0x33>
{
    using type = RInstruction;
};
template <>
struct OpcodeToType<0x13>
{
    using type = IInstruction;
};
template <>
struct OpcodeToType<0x03>
{
    using type = IInstruction;
};
template <>
struct OpcodeToType<0x67>
{
    using type = IInstruction;
};
template <>
struct OpcodeToType<0x73>
{
    using type = IInstruction;
};
template <>
struct OpcodeToType<0x23>
{
    using type = SInstruction;
};
template <>
struct OpcodeToType<0x63>
{
    using type = BInstruction;
};
template <>
struct OpcodeToType<0x37>
{
    using type = UInstruction;
};
template <>
struct OpcodeToType<0x17>
{
    using type = UInstruction;
};
template <>
struct OpcodeToType<0x6F>
{
    using type = JInstruction;
};

// Compile-time opcode validation
template <uint8_t Opcode>
constexpr bool isValidOpcode()
{
    return Opcode == 0x33 || Opcode == 0x13 || Opcode == 0x03 ||
           Opcode == 0x67 || Opcode == 0x73 || Opcode == 0x23 ||
           Opcode == 0x63 || Opcode == 0x37 || Opcode == 0x17 ||
           Opcode == 0x6F;
}

// Runtime opcode validation
constexpr bool isValidOpcodeRuntime(uint8_t opcode)
{
    switch (opcode)
    {
    case 0x33:
    case 0x13:
    case 0x03:
    case 0x67:
    case 0x73:
    case 0x23:
    case 0x63:
    case 0x37:
    case 0x17:
    case 0x6F:
        return true;
    default:
        return false;
    }
}

// Template-based instruction factory - zero overhead, no std::function
template <typename InstructionType>
inline InstructionVariant createInstruction(uint32_t instr_word)
{
    return InstructionVariant(InstructionType(instr_word));
}

// Optimized dispatch using if constexpr (compile-time branching)
inline InstructionVariant decodeInstructionOptimized(uint32_t instr_word)
{
    uint8_t opcode = instr_word & 0x7F;

    // Compile-time dispatch eliminates all branches except the actual comparison
    if constexpr (true)
    {
        if (opcode == 0x33)
            return createInstruction<RInstruction>(instr_word);
        if (opcode == 0x13 || opcode == 0x03 || opcode == 0x67 || opcode == 0x73)
            return createInstruction<IInstruction>(instr_word);
        if (opcode == 0x23)
            return createInstruction<SInstruction>(instr_word);
        if (opcode == 0x63)
            return createInstruction<BInstruction>(instr_word);
        if (opcode == 0x37 || opcode == 0x17)
            return createInstruction<UInstruction>(instr_word);
        if (opcode == 0x6F)
            return createInstruction<JInstruction>(instr_word);
    }

    // Unknown opcode - return NOP (ADDI x0, x0, 0)
    return createInstruction<IInstruction>(0x00000013);
}

// Alternative: Jump table approach for even faster dispatch
// Array of function pointers indexed by opcode (for dense opcodes)
namespace detail
{
    using DecoderFunc = InstructionVariant (*)(uint32_t);

    // Constexpr lookup table - computed at compile time
    constexpr DecoderFunc makeDecoder(uint8_t opcode)
    {
        switch (opcode)
        {
        case 0x33:
            return createInstruction<RInstruction>;
        case 0x13:
        case 0x03:
        case 0x67:
        case 0x73:
            return createInstruction<IInstruction>;
        case 0x23:
            return createInstruction<SInstruction>;
        case 0x63:
            return createInstruction<BInstruction>;
        case 0x37:
        case 0x17:
            return createInstruction<UInstruction>;
        case 0x6F:
            return createInstruction<JInstruction>;
        default:
            return nullptr;
        }
    }
}

// Cache-friendly jump table decoder (best for hot loops)
inline InstructionVariant decodeInstructionJumpTable(uint32_t instr_word)
{
    static constexpr detail::DecoderFunc decoders[128] = {
        detail::makeDecoder(0), detail::makeDecoder(1), detail::makeDecoder(2),
        detail::makeDecoder(3), detail::makeDecoder(4), detail::makeDecoder(5),
        detail::makeDecoder(6), detail::makeDecoder(7), detail::makeDecoder(8),
        detail::makeDecoder(9), detail::makeDecoder(10), detail::makeDecoder(11),
        detail::makeDecoder(12), detail::makeDecoder(13), detail::makeDecoder(14),
        detail::makeDecoder(15), detail::makeDecoder(16), detail::makeDecoder(17),
        detail::makeDecoder(18), detail::makeDecoder(19), detail::makeDecoder(20),
        detail::makeDecoder(21), detail::makeDecoder(22), detail::makeDecoder(23),
        detail::makeDecoder(24), detail::makeDecoder(25), detail::makeDecoder(26),
        detail::makeDecoder(27), detail::makeDecoder(28), detail::makeDecoder(29),
        detail::makeDecoder(30), detail::makeDecoder(31), detail::makeDecoder(32),
        detail::makeDecoder(33), detail::makeDecoder(34), detail::makeDecoder(35),
        detail::makeDecoder(36), detail::makeDecoder(37), detail::makeDecoder(38),
        detail::makeDecoder(39), detail::makeDecoder(40), detail::makeDecoder(41),
        detail::makeDecoder(42), detail::makeDecoder(43), detail::makeDecoder(44),
        detail::makeDecoder(45), detail::makeDecoder(46), detail::makeDecoder(47),
        detail::makeDecoder(48), detail::makeDecoder(49), detail::makeDecoder(50),
        detail::makeDecoder(51), detail::makeDecoder(52), detail::makeDecoder(53),
        detail::makeDecoder(54), detail::makeDecoder(55), detail::makeDecoder(56),
        detail::makeDecoder(57), detail::makeDecoder(58), detail::makeDecoder(59),
        detail::makeDecoder(60), detail::makeDecoder(61), detail::makeDecoder(62),
        detail::makeDecoder(63), detail::makeDecoder(64), detail::makeDecoder(65),
        detail::makeDecoder(66), detail::makeDecoder(67), detail::makeDecoder(68),
        detail::makeDecoder(69), detail::makeDecoder(70), detail::makeDecoder(71),
        detail::makeDecoder(72), detail::makeDecoder(73), detail::makeDecoder(74),
        detail::makeDecoder(75), detail::makeDecoder(76), detail::makeDecoder(77),
        detail::makeDecoder(78), detail::makeDecoder(79), detail::makeDecoder(80),
        detail::makeDecoder(81), detail::makeDecoder(82), detail::makeDecoder(83),
        detail::makeDecoder(84), detail::makeDecoder(85), detail::makeDecoder(86),
        detail::makeDecoder(87), detail::makeDecoder(88), detail::makeDecoder(89),
        detail::makeDecoder(90), detail::makeDecoder(91), detail::makeDecoder(92),
        detail::makeDecoder(93), detail::makeDecoder(94), detail::makeDecoder(95),
        detail::makeDecoder(96), detail::makeDecoder(97), detail::makeDecoder(98),
        detail::makeDecoder(99), detail::makeDecoder(100), detail::makeDecoder(101),
        detail::makeDecoder(102), detail::makeDecoder(103), detail::makeDecoder(104),
        detail::makeDecoder(105), detail::makeDecoder(106), detail::makeDecoder(107),
        detail::makeDecoder(108), detail::makeDecoder(109), detail::makeDecoder(110),
        detail::makeDecoder(111), detail::makeDecoder(112), detail::makeDecoder(113),
        detail::makeDecoder(114), detail::makeDecoder(115), detail::makeDecoder(116),
        detail::makeDecoder(117), detail::makeDecoder(118), detail::makeDecoder(119),
        detail::makeDecoder(120), detail::makeDecoder(121), detail::makeDecoder(122),
        detail::makeDecoder(123), detail::makeDecoder(124), detail::makeDecoder(125),
        detail::makeDecoder(126), detail::makeDecoder(127)};

    uint8_t opcode = instr_word & 0x7F;
    auto decoder = decoders[opcode];

    if (decoder != nullptr)
    {
        return decoder(instr_word);
    }

    // Unknown opcode - return NOP
    return createInstruction<IInstruction>(0x00000013);
}

#endif // INSTRUCTION_FACTORY_HPP
