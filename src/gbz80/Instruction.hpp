#pragma once

#include <cstdint>
#include <string>
#include <memory>

// Forward declarations
class GBMachine;
class GBMemory;

/// @brief Base class for all Game Boy instructions
class GBInstruction
{
protected:
    mutable uint8_t override_cycles = 0; // Non-zero = use this instead of getDefaultCycles()
    bool has_override = false;

public:
    virtual ~GBInstruction() = default;

    /// @brief Execute the instruction
    /// @param machine CPU state
    /// @param memory Memory system
    /// @return Number of machine cycles consumed
    virtual uint8_t execute(GBMachine &machine, GBMemory &memory) = 0;

    /// @brief Get the instruction mnemonic for debugging
    /// @return Human-readable instruction string
    virtual std::string mnemonic() const = 0;

    /// @brief Get the size of the instruction in bytes
    /// @return Number of bytes (1-3)
    virtual uint8_t size() const = 0;

    /// @brief Get the base cycle count (without branching)
    /// This is the FINAL implementation that checks for overrides
    /// Subclasses should NOT override this - use getDefaultCycles() instead
    /// @return Number of machine cycles
    virtual uint8_t cycles() const final
    {
        return has_override ? override_cycles : getDefaultCycles();
    }

    /// @brief Get default cycle count - override this in subclasses instead of cycles()
    /// @return Number of machine cycles
    virtual uint8_t getDefaultCycles() const = 0;

    /// @brief Override the cycle count (used by factory)
    /// @param cycles Number of cycles to use instead of default
    void overrideCycles(uint8_t cycles)
    {
        override_cycles = cycles;
        has_override = true;
    }
};

/// @brief Factory for creating instruction objects from opcodes
class GBInstructionFactory
{
public:
    /// @brief Decode and create an instruction from memory
    /// @param memory Memory system to read opcode and operands
    /// @param address Address of the instruction
    /// @return Unique pointer to the instruction, or nullptr if invalid
    static std::unique_ptr<GBInstruction> create(GBMemory &memory, uint16_t address);

    /// @brief Decode and create an instruction from raw opcode
    /// @param opcode The opcode byte
    /// @param operand1 First operand byte (if applicable)
    /// @param operand2 Second operand byte (if applicable)
    /// @return Unique pointer to the instruction, or nullptr if invalid
    static std::unique_ptr<GBInstruction> create(uint8_t opcode, uint8_t operand1 = 0, uint8_t operand2 = 0);

    /// @brief Check if an opcode is a CB-prefixed instruction
    /// @param opcode The opcode byte
    /// @return True if CB prefix (0xCB)
    static bool isCBPrefixed(uint8_t opcode);

private:
    /// @brief Decode and create a CB-prefixed instruction
    /// @param cb_opcode The second byte of the CB instruction
    /// @return Unique pointer to the instruction, or nullptr if invalid
    static std::unique_ptr<GBInstruction> createCBInstruction(uint8_t cb_opcode);
};
