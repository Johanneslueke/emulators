#pragma once

#include "Machine.hpp"
#include "Memory.hpp"
#include "GBPPU.hpp"
#include "GBTimer.hpp"
#include "GBJoypad.hpp"
#include "GBSerial.hpp"
#include "GBAPU.hpp"
#include <cstdint>
#include <memory>
#include <functional>

/// @brief Game Boy Virtual Machine
/// Orchestrates CPU execution with fetch-decode-execute cycle
class GBVM
{
private:
    GBMachine machine;
    GBMemory memory;
    GBZ80::GBPPU ppu;
    GBZ80::GBTimer timer;
    GBZ80::GBJoypad joypad;
    GBZ80::GBSerial serial;
    GBZ80::GBAPU apu;

    // Execution state
    bool halted;
    bool stopped;
    uint64_t totalCycles;

    // Interrupt Master Enable flag
    bool ime;
    bool pendingImeEnable; // EI has 1-instruction delay

    // I/O registers for interrupt control
    static constexpr uint16_t IE_ADDR = 0xFFFF; // Interrupt Enable
    static constexpr uint16_t IF_ADDR = 0xFF0F; // Interrupt Flag

    // Interrupt vectors
    static constexpr uint16_t VBLANK_VECTOR = 0x0040;
    static constexpr uint16_t LCD_STAT_VECTOR = 0x0048;
    static constexpr uint16_t TIMER_VECTOR = 0x0050;
    static constexpr uint16_t SERIAL_VECTOR = 0x0058;
    static constexpr uint16_t JOYPAD_VECTOR = 0x0060;

    /// @brief Check and handle interrupts
    /// @return true if an interrupt was serviced
    bool checkInterrupts();

    /// @brief Service a specific interrupt
    /// @param interruptBit The interrupt bit to service (0-4)
    /// @param vector The interrupt vector address
    void serviceInterrupt(uint8_t interruptBit, uint16_t vector);

public:
    /// @brief Constructor
    GBVM();

    /// @brief Reset the VM to initial state
    void reset();

    /// @brief Execute one instruction
    /// @return Number of cycles consumed, or 0 if halted/stopped
    uint8_t step();

    /// @brief Run for a specified number of cycles
    /// @param maxCycles Maximum cycles to run
    /// @return Actual cycles executed
    uint64_t run(uint64_t maxCycles);

    /// @brief Run until a condition is met
    /// @param condition Function that returns true to stop execution
    /// @param maxCycles Maximum cycles to run (0 = unlimited)
    /// @return Actual cycles executed
    uint64_t runUntil(std::function<bool(const GBVM &)> condition, uint64_t maxCycles = 0);

    /// @brief Get the machine (CPU) state
    /// @return Reference to the machine
    GBMachine &getMachine() { return machine; }
    const GBMachine &getMachine() const { return machine; }

    /// @brief Get program counter
    uint16_t getPC() const { return machine.getPC(); }

    /// @brief Get stack pointer
    uint16_t getSP() const { return machine.getSP(); }

    /// @brief Get the memory system
    /// @return Reference to memory
    GBMemory &getMemory() { return memory; }
    const GBMemory &getMemory() const { return memory; }

    /// @brief Get the PPU (Picture Processing Unit)
    /// @return Reference to PPU
    GBZ80::GBPPU &getPPU() { return ppu; }
    const GBZ80::GBPPU &getPPU() const { return ppu; }

    /// @brief Get the Timer
    /// @return Reference to Timer
    GBZ80::GBTimer &getTimer() { return timer; }
    const GBZ80::GBTimer &getTimer() const { return timer; }

    /// @brief Get the Joypad
    /// @return Reference to Joypad
    GBZ80::GBJoypad &getJoypad() { return joypad; }
    const GBZ80::GBJoypad &getJoypad() const { return joypad; }

    /// @brief Get the Serial port
    /// @return Reference to Serial
    GBZ80::GBSerial &getSerial() { return serial; }
    const GBZ80::GBSerial &getSerial() const { return serial; }

    /// @brief Get the APU (Audio Processing Unit)
    /// @return Reference to APU
    GBZ80::GBAPU &getAPU() { return apu; }
    const GBZ80::GBAPU &getAPU() const { return apu; }

    /// @brief Get total cycles executed
    uint64_t getTotalCycles() const { return totalCycles; }

    /// @brief Check if CPU is halted
    bool isHalted() const { return halted; }

    /// @brief Check if CPU is stopped
    bool isStopped() const { return stopped; }

    /// @brief Resume from halt
    void resumeFromHalt() { halted = false; }

    /// @brief Resume from stop
    void resumeFromStop() { stopped = false; }

    /// @brief Get Interrupt Master Enable flag
    bool getIME() const { return ime; }

    /// @brief Set Interrupt Master Enable flag
    void setIME(bool value) { ime = value; }

    /// @brief Request an interrupt
    /// @param interrupt The interrupt type to request
    void requestInterrupt(GBInterrupt interrupt);

    /// @brief Load a program into memory at specified address
    /// @param program Array of bytes
    /// @param size Size of the program
    /// @param address Starting address (default 0x0000)
    void loadProgram(const uint8_t *program, size_t size, uint16_t address = 0x0000);
};
