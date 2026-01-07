#include "VM.hpp"
#include "Instruction.hpp"
#include <stdexcept>
#include <vector>
#include <iomanip>
#include <iostream>

// Forward declare I/O callback functions
static uint8_t ppuIOReadCallback(uint16_t address, void *user_data);
static void ppuIOWriteCallback(uint16_t address, uint8_t value, void *user_data);

GBVM::GBVM()
    : machine(), memory(), ppu(), timer(), joypad(), serial(), apu(), halted(false), stopped(false), totalCycles(0), ime(false), pendingImeEnable(false)
{
    // Initialize machine with hardware state as if boot ROM just finished
    reset();

    // Boot ROM code is loaded but we skip execution and go directly to game code
    // All hardware is initialized correctly per boot ROM specifications

    // Connect PPU to memory system for VRAM/OAM access
    memory.setPPU(&ppu);

    // Setup I/O callbacks for PPU registers
    memory.setIOReadCallback(ppuIOReadCallback, this);
    memory.setIOWriteCallback(ppuIOWriteCallback, this);

    // Setup PPU interrupt callback
    ppu.setInterruptCallback([this](uint8_t interrupt_bit)
                             {
        uint8_t ifReg = memory.read(IF_ADDR);
        ifReg |= interrupt_bit;
        memory.write(IF_ADDR, ifReg); });
}

void GBVM::reset()
{
    // OPTION: Set to true to skip boot ROM and go directly to game (for testing)
    // Set to false to execute authentic boot ROM with logo verification
    const bool SKIP_BOOT_ROM = false;

    if (SKIP_BOOT_ROM)
    {
        // Skip boot ROM - start at game entry point with post-boot state
        machine.setPC(0x0100);
        machine.setSP(0xFFFE);

        // Set registers to post-boot state (values after DMG boot ROM)
        machine.setA(0x01); // DMG CPU type
        machine.setF(0xB0); // Zero flag set, others clear
        machine.setC(0x13);
        machine.setD(0x00);
        machine.setE(0xD8);
        machine.setH(0x01);
        machine.setL(0x4D);

        // Boot ROM disabled
        memory.setBootROMEnabled(false);

        // Initialize LCD as enabled (post-boot state)
        memory.write(0xFF40, 0x91); // LCDC - LCD enabled, BG enabled
        memory.write(0xFF47, 0xFC); // BGP - BG palette (boot ROM sets to 0xFC)
    }
    else
    {
        // Execute boot ROM from start - authentic boot sequence with logo verification
        machine.setPC(0x0000);
        machine.setSP(0xFFFE);

        // Set registers to boot state (all zeros before boot ROM runs)
        machine.setA(0x00);
        machine.setF(0x00);
        machine.setC(0x00);
        machine.setD(0x00);
        machine.setE(0x00);
        machine.setH(0x00);
        machine.setL(0x00);

        // Boot ROM enabled
        memory.setBootROMEnabled(true);

        // LCD starts disabled (boot ROM will enable it)
        memory.write(0xFF40, 0x00); // LCDC - LCD DISABLED initially
        memory.write(0xFF47, 0x00); // BGP - will be set by boot ROM
    }

    // Common initialization for both paths
    machine.setB(0x00);

    // Reset execution state
    halted = false;
    stopped = false;
    totalCycles = 0;
    ime = false;
    pendingImeEnable = false;

    // Boot ROM is enabled and will execute from 0x0000
    // It disables itself via 0xFF50 write when finished at 0x0100
    // memory.setBootROMEnabled(true);

    // Initialize interrupt flags
    memory.write(IF_ADDR, 0);
    memory.write(IE_ADDR, 0);

    // Initialize timer registers (boot ROM sets these)
    memory.write(0xFF05, 0x00); // TIMA
    memory.write(0xFF06, 0x00); // TMA
    memory.write(0xFF07, 0x00); // TAC (disabled)

    // Initialize sound registers (boot ROM sets these)
    memory.write(0xFF10, 0x80); // NR10 - Channel 1 sweep
    memory.write(0xFF11, 0xBF); // NR11 - Channel 1 length/duty
    memory.write(0xFF12, 0xF3); // NR12 - Channel 1 envelope
    memory.write(0xFF13, 0x00); // NR13 - Channel 1 freq (low)
    memory.write(0xFF14, 0xBF); // NR14 - Channel 1 freq (high)/control
    memory.write(0xFF15, 0x00); // NR15 - Unused
    memory.write(0xFF16, 0x3F); // NR21 - Channel 2 length/duty
    memory.write(0xFF17, 0x00); // NR22 - Channel 2 envelope
    memory.write(0xFF18, 0x00); // NR23 - Channel 2 freq (low)
    memory.write(0xFF19, 0xBF); // NR24 - Channel 2 freq (high)/control
    memory.write(0xFF1A, 0x7F); // NR30 - Channel 3 enabled
    memory.write(0xFF1B, 0xFF); // NR31 - Channel 3 length
    memory.write(0xFF1C, 0x9F); // NR32 - Channel 3 output level
    memory.write(0xFF1D, 0x00); // NR33 - Channel 3 freq (low)
    memory.write(0xFF1E, 0xBF); // NR34 - Channel 3 freq (high)/control
    memory.write(0xFF1F, 0x00); // NR35 - Unused
    memory.write(0xFF20, 0xFF); // NR41 - Channel 4 length
    memory.write(0xFF21, 0x00); // NR42 - Channel 4 envelope
    memory.write(0xFF22, 0x00); // NR43 - Channel 4 poly counter
    memory.write(0xFF23, 0xBF); // NR44 - Channel 4 control
    memory.write(0xFF24, 0x77); // NR50 - Master volume
    memory.write(0xFF25, 0xF3); // NR51 - Channel enable
    memory.write(0xFF26, 0xF1); // NR52 - Sound enabled (DMG)

    // Initialize LCD control register - LCD MUST start DISABLED for boot ROM
    // The boot ROM needs unrestricted VRAM access to clear it and copy the logo
    memory.write(0xFF40, 0x00); // LCDC - LCD DISABLED initially (boot ROM will enable it)
    memory.write(0xFF41, 0x00); // STAT - Mode 0, no interrupts
    memory.write(0xFF42, 0x00); // SCY - Scroll Y
    memory.write(0xFF43, 0x00); // SCX - Scroll X
    memory.write(0xFF44, 0x00); // LY - Line Y
    memory.write(0xFF45, 0x00); // LYC - LY compare
    memory.write(0xFF46, 0x00); // DMA - OAM DMA
    memory.write(0xFF47, 0x00); // BGP - BG palette (boot ROM sets to 0xFC)
    memory.write(0xFF48, 0x00); // OBP0 - OBJ palette 0
    memory.write(0xFF49, 0x00); // OBP1 - OBJ palette 1
    memory.write(0xFF4A, 0x00); // WY - Window Y
    memory.write(0xFF4B, 0x00); // WX - Window X
}

uint8_t GBVM::step()
{
    // Track boot ROM execution
    static bool boot_rom_started = false;
    static bool boot_rom_ended = false;
    static uint32_t first_step_count = 0;
    uint16_t current_pc = machine.getPC();

    // Log first few instructions to verify PC starts correctly - REDUCED LOGGING
    if (first_step_count < 20)
    {
        first_step_count++;
        if (first_step_count <= 10)
        {
            std::cout << "[FIRST STEPS] Step #" << first_step_count << " PC=0x" << std::hex
                      << std::setw(4) << std::setfill('0') << current_pc << " BootROM="
                      << (memory.isBootROMEnabled() ? "ON" : "OFF") << std::dec << std::endl;
        }
    }

    // Log boot ROM start
    if (!boot_rom_started && current_pc < 0x0100 && memory.isBootROMEnabled())
    {
        boot_rom_started = true;
        std::cout << "[BOOT ROM] Started execution at PC=0x" << std::hex << std::setw(4)
                  << std::setfill('0') << current_pc << std::endl;
    }

    // Log boot ROM completion
    if (boot_rom_started && !boot_rom_ended && !memory.isBootROMEnabled())
    {
        boot_rom_ended = true;
        std::cout << "[BOOT ROM] Disabled and game starting at PC=0x" << std::hex << std::setw(4)
                  << std::setfill('0') << current_pc << std::endl;
    }

    // If stopped, nothing happens until button press (not implemented yet)
    if (stopped)
    {
        return 0;
    }

    // Handle pending IME enable (EI has 1 instruction delay)
    if (pendingImeEnable)
    {
        ime = true;
        pendingImeEnable = false;
    }

    // If halted and no interrupt, do nothing
    if (halted)
    {
        // Check for interrupts even while halted (can wake from halt)
        if (checkInterrupts())
        {
            // Interrupt was serviced, took 5 cycles (20 T-states)
            totalCycles += 5;
            return 5;
        }

        // Still halted with no interrupt
        // HALT bug: if IME=0 and interrupt pending, PC doesn't increment on next instruction
        // For now, we'll just consume 1 cycle
        totalCycles += 1;
        return 1;
    }

    // Fetch instruction
    uint16_t pc = machine.getPC();

    // Log instruction at 0x20B4 and nearby addresses to debug infinite loop - DISABLED
    // static uint32_t instruction_count = 0;
    // static uint16_t last_logged_pc = 0;
    // instruction_count++;
    //
    // if ((pc >= 0x20B0 && pc <= 0x20C0) && (instruction_count % 1000 == 0 || pc != last_logged_pc))
    // {
    //     uint8_t opcode = memory.read(pc);
    //     std::cout << "[CPU TRACE #" << instruction_count << "] PC=0x" << std::hex << std::setw(4)
    //               << std::setfill('0') << pc << " | Opcode: 0x" << std::setw(2) << (int)opcode
    //               << " | Cycles: " << std::dec << totalCycles << std::endl;
    //     last_logged_pc = pc;
    // }

    // Decode instruction
    std::unique_ptr<GBInstruction> instruction = GBInstructionFactory::create(memory, pc);

    if (!instruction)
    {
        uint8_t opcode = memory.read(pc);
        std::stringstream ss;
        ss << "Invalid opcode at address 0x" << std::hex << std::setw(4) << std::setfill('0') << pc
           << " - opcode: 0x" << std::setw(2) << std::setfill('0') << (int)opcode
           << " (check if PC jumped into data region)";
        throw std::runtime_error(ss.str());
    }

    // Advance PC by instruction size (BEFORE executing to get correct return address for interrupts)
    machine.setPC(pc + instruction->size());

    // Execute instruction
    uint8_t cycles = instruction->execute(machine, memory);

    // Sync VM state with machine state (for HALT and STOP instructions)
    halted = machine.isHalted();
    stopped = machine.isStopped();

    // Handle EI instruction's delayed interrupt enable
    // If instruction enabled IME on machine, set pending flag instead
    bool ei_executed = false;
    if (!ime && machine.getIME())
    {
        machine.setIME(false);   // Clear it from machine
        pendingImeEnable = true; // Set VM's pending flag for next instruction
        ei_executed = true;
    }

    // Handle RETI instruction (immediately enables IME)
    // RETI enables IME immediately, but interrupts won't be checked until next instruction
    // This provides the same 1-instruction delay as EI
    bool reti_executed = false;
    if (!ei_executed && machine.getIME())
    {
        ime = true;
        reti_executed = true;
    }

    // Check for interrupts AFTER execution (correct Game Boy behavior)
    // This ensures the correct return address is pushed (next instruction)
    // Skip interrupt check if RETI just executed (1-instruction delay like EI)
    if (!reti_executed && checkInterrupts())
    {
        // Interrupt was serviced, took 5 cycles (20 T-states)
        totalCycles += 5;

        // Step peripherals for interrupt handling cycles
        ppu.step(5 * 4); // 5 machine cycles = 20 T-states (dots)
        timer.step(5);   // Timer runs at CPU speed

        return 5;
    }

    // Accumulate cycles
    totalCycles += cycles;

    // Step peripherals
    ppu.step(cycles * 4);     // PPU runs at 4x CPU speed: 1 machine cycle = 4 dots
    timer.step(cycles);       // Timer runs at CPU speed
    serial.step(cycles);      // Serial runs at CPU speed
    apu.step(cycles);         // APU runs at CPU speed
    memory.updateRTC(cycles); // Update RTC for MBC3

    // Check for Timer interrupt
    if (timer.isInterruptPending())
    {
        requestInterrupt(GBInterrupt::TIMER);
        timer.clearInterruptPending();
    }

    // Check for Joypad interrupt
    if (joypad.isInterruptPending())
    {
        requestInterrupt(GBInterrupt::JOYPAD);
        joypad.clearInterruptPending();
    }

    // Check for Serial interrupt
    if (serial.isInterruptPending())
    {
        requestInterrupt(GBInterrupt::SERIAL);
        serial.clearInterruptPending();
    }

    // Check for Joypad interrupt
    if (joypad.isInterruptPending())
    {
        requestInterrupt(GBInterrupt::JOYPAD);
        joypad.clearInterruptPending();
    }

    return cycles;
}

uint64_t GBVM::run(uint64_t maxCycles)
{
    uint64_t cyclesExecuted = 0;

    while (cyclesExecuted < maxCycles)
    {
        uint8_t cycles = step();
        cyclesExecuted += cycles;

        // If stopped, halted, or no cycles executed, break
        if (cycles == 0 || halted || stopped)
        {
            break;
        }
    }

    return cyclesExecuted;
}

uint64_t GBVM::runUntil(std::function<bool(const GBVM &)> condition, uint64_t maxCycles)
{
    uint64_t cyclesExecuted = 0;

    while (!condition(*this))
    {
        // Check max cycles limit (0 = unlimited)
        if (maxCycles > 0 && cyclesExecuted >= maxCycles)
        {
            break;
        }

        uint8_t cycles = step();
        cyclesExecuted += cycles;

        // If stopped or halted with no interrupts, break
        if (cycles == 0)
        {
            break;
        }
    }

    return cyclesExecuted;
}

bool GBVM::checkInterrupts()
{
    // Read interrupt enable and interrupt flag registers
    const GBMemory &constMemory = memory;
    uint8_t ie = constMemory[IE_ADDR];
    uint8_t ifReg = constMemory[IF_ADDR];

    // Find pending interrupts (both enabled and requested)
    uint8_t pending = ie & ifReg;

    // If no interrupts pending, nothing to do
    if (pending == 0)
    {
        return false;
    }

    // If halted, wake up even if IME is disabled
    if (halted)
    {
        halted = false;

        // If IME is disabled, wake but don't service interrupt
        if (!ime)
        {
            return false;
        }
    }

    // If IME is disabled, don't service interrupt
    if (!ime)
    {
        return false;
    }

    // Service interrupts in priority order
    // Priority: VBlank > LCD STAT > Timer > Serial > Joypad

    if (pending & static_cast<uint8_t>(GBInterrupt::VBLANK))
    {
        serviceInterrupt(0, VBLANK_VECTOR);
        return true;
    }

    if (pending & static_cast<uint8_t>(GBInterrupt::LCD_STAT))
    {
        serviceInterrupt(1, LCD_STAT_VECTOR);
        return true;
    }

    if (pending & static_cast<uint8_t>(GBInterrupt::TIMER))
    {
        serviceInterrupt(2, TIMER_VECTOR);
        return true;
    }

    if (pending & static_cast<uint8_t>(GBInterrupt::SERIAL))
    {
        serviceInterrupt(3, SERIAL_VECTOR);
        return true;
    }

    if (pending & static_cast<uint8_t>(GBInterrupt::JOYPAD))
    {
        serviceInterrupt(4, JOYPAD_VECTOR);
        return true;
    }

    return false;
}

void GBVM::serviceInterrupt(uint8_t interruptBit, uint16_t vector)
{
    // Disable interrupts
    ime = false;
    pendingImeEnable = false;
    machine.setIME(false); // Sync with machine

    // Clear the interrupt flag
    uint8_t ifReg = memory[IF_ADDR];
    ifReg &= ~(1 << interruptBit);
    memory.write(IF_ADDR, ifReg);

    // Push current PC onto stack
    uint16_t pc = machine.getPC();
    uint16_t sp = machine.getSP();

    sp--;
    memory.write(sp, (pc >> 8) & 0xFF); // High byte
    sp--;
    memory.write(sp, pc & 0xFF); // Low byte

    machine.setSP(sp);

    // Jump to interrupt vector
    machine.setPC(vector);
}

void GBVM::requestInterrupt(GBInterrupt interrupt)
{
    const GBMemory &constMemory = memory;
    uint8_t ifReg = constMemory[IF_ADDR];
    ifReg |= static_cast<uint8_t>(interrupt);
    memory.write(IF_ADDR, ifReg);
}

void GBVM::loadProgram(const uint8_t *program, size_t size, uint16_t address)
{
    // For testing purposes, we need to write directly to ROM
    for (size_t i = 0; i < size; ++i)
    {
        if (address + i < 0x8000)
        {
            // ROM area - use writeROM to bypass MBC logic
            memory.writeROM(address + i, program[i]);
        }
        else
        {
            // Other areas - use normal write
            memory.write(address + i, program[i]);
        }
    }
}

// I/O callback functions for PPU register access
static uint8_t ppuIOReadCallback(uint16_t address, void *user_data)
{
    GBVM *vm = static_cast<GBVM *>(user_data);

    // PPU registers (0xFF40-0xFF4B)
    if (address >= 0xFF40 && address <= 0xFF4B)
    {
        return vm->getPPU().readRegister(address);
    }

    // Timer registers
    if (address == 0xFF04)
        return vm->getTimer().readDIV();
    if (address == 0xFF05)
        return vm->getTimer().readTIMA();
    if (address == 0xFF06)
        return vm->getTimer().readTMA();
    if (address == 0xFF07)
        return vm->getTimer().readTAC();

    // Joypad register
    if (address == 0xFF00)
        return vm->getJoypad().readP1();

    // Serial registers
    if (address == 0xFF01)
        return vm->getSerial().readSB();
    if (address == 0xFF02)
        return vm->getSerial().readSC();

    // APU registers (0xFF10-0xFF26, 0xFF30-0xFF3F)
    if ((address >= 0xFF10 && address <= 0xFF26) ||
        (address >= 0xFF30 && address <= 0xFF3F))
    {
        return vm->getAPU().readRegister(address);
    }

    // Not a PPU register, let memory handle it
    return 0xFF; // Will be ignored, memory will use its default handling
}

static void ppuIOWriteCallback(uint16_t address, uint8_t value, void *user_data)
{
    GBVM *vm = static_cast<GBVM *>(user_data);

    // PPU registers (0xFF40-0xFF4B)
    if (address >= 0xFF40 && address <= 0xFF4B)
    {
        vm->getPPU().writeRegister(address, value);
    }

    // Timer registers
    if (address == 0xFF04)
        vm->getTimer().writeDIV(value);
    else if (address == 0xFF05)
        vm->getTimer().writeTIMA(value);
    else if (address == 0xFF06)
        vm->getTimer().writeTMA(value);
    else if (address == 0xFF07)
        vm->getTimer().writeTAC(value);

    // Joypad register
    if (address == 0xFF00)
        vm->getJoypad().writeP1(value);

    // Serial registers
    if (address == 0xFF01)
        vm->getSerial().writeSB(value);
    else if (address == 0xFF02)
        vm->getSerial().writeSC(value);

    // APU registers (0xFF10-0xFF26, 0xFF30-0xFF3F)
    if ((address >= 0xFF10 && address <= 0xFF26) ||
        (address >= 0xFF30 && address <= 0xFF3F))
    {
        vm->getAPU().writeRegister(address, value);
    }

    // Not a PPU register, let memory handle it normally
}
