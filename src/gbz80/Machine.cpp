#include "Machine.hpp"
#include <array>
#include <iostream>
#include <iomanip>
#include <cstring>

// Implementation class (PIMPL)
class GBMachine::Impl
{
public:
    // Register count constant
    static constexpr size_t REGISTER_COUNT = 8;

    // 8-bit registers stored in array
    // Order: B, C, D, E, H, L, F, A
    std::array<uint8_t, REGISTER_COUNT> registers{};

    // 16-bit registers
    uint16_t pc = 0x0100; // Program counter (starts at 0x0100 after boot ROM)
    uint16_t sp = 0xFFFE; // Stack pointer (starts at top of memory)

    // Interrupt state
    bool ime = false;      // Interrupt Master Enable
    uint8_t ie = 0x00;     // Interrupt Enable (0xFFFF)
    uint8_t if_reg = 0x00; // Interrupt Flag (0xFF0F)

    // CPU state
    bool halted = false;
    bool stopped = false;

    // Cycle counter
    uint64_t cycles = 0;

    // GBC specific
    bool double_speed = false;
    uint8_t key1 = 0x00; // Speed switch register

    Impl() = default;
};

// Constructor
GBMachine::GBMachine()
    : pImpl(std::make_unique<Impl>())
{
}

// Destructor
GBMachine::~GBMachine() = default;

// Copy constructor
GBMachine::GBMachine(const GBMachine &other)
    : pImpl(std::make_unique<Impl>(*other.pImpl))
{
}

// Copy assignment
GBMachine &GBMachine::operator=(const GBMachine &other)
{
    if (this != &other)
    {
        *pImpl = *other.pImpl;
    }
    return *this;
}

// Move constructor
GBMachine::GBMachine(GBMachine &&other) noexcept = default;

// Move assignment
GBMachine &GBMachine::operator=(GBMachine &&other) noexcept = default;

// === 8-bit Register Access ===
uint8_t GBMachine::getRegister(GBRegister reg) const
{
    uint8_t value = pImpl->registers[static_cast<size_t>(reg)];
    // F register always has lower 4 bits masked
    if (reg == GBRegister::F)
    {
        return value & 0xF0;
    }
    return value;
}

void GBMachine::setRegister(GBRegister reg, uint8_t value)
{
    // F register always has lower 4 bits masked
    if (reg == GBRegister::F)
    {
        pImpl->registers[static_cast<size_t>(reg)] = value & 0xF0;
    }
    else
    {
        pImpl->registers[static_cast<size_t>(reg)] = value;
    }
}

uint8_t GBMachine::getA() const { return pImpl->registers[static_cast<size_t>(GBRegister::A)]; }
void GBMachine::setA(uint8_t value) { pImpl->registers[static_cast<size_t>(GBRegister::A)] = value; }

uint8_t GBMachine::getF() const { return pImpl->registers[static_cast<size_t>(GBRegister::F)] & 0xF0; }
void GBMachine::setF(uint8_t value) { pImpl->registers[static_cast<size_t>(GBRegister::F)] = value & 0xF0; }

uint8_t GBMachine::getB() const { return pImpl->registers[static_cast<size_t>(GBRegister::B)]; }
void GBMachine::setB(uint8_t value) { pImpl->registers[static_cast<size_t>(GBRegister::B)] = value; }

uint8_t GBMachine::getC() const { return pImpl->registers[static_cast<size_t>(GBRegister::C)]; }
void GBMachine::setC(uint8_t value) { pImpl->registers[static_cast<size_t>(GBRegister::C)] = value; }

uint8_t GBMachine::getD() const { return pImpl->registers[static_cast<size_t>(GBRegister::D)]; }
void GBMachine::setD(uint8_t value) { pImpl->registers[static_cast<size_t>(GBRegister::D)] = value; }

uint8_t GBMachine::getE() const { return pImpl->registers[static_cast<size_t>(GBRegister::E)]; }
void GBMachine::setE(uint8_t value) { pImpl->registers[static_cast<size_t>(GBRegister::E)] = value; }

uint8_t GBMachine::getH() const { return pImpl->registers[static_cast<size_t>(GBRegister::H)]; }
void GBMachine::setH(uint8_t value) { pImpl->registers[static_cast<size_t>(GBRegister::H)] = value; }

uint8_t GBMachine::getL() const { return pImpl->registers[static_cast<size_t>(GBRegister::L)]; }
void GBMachine::setL(uint8_t value) { pImpl->registers[static_cast<size_t>(GBRegister::L)] = value; }

// === 16-bit Register Pair Access ===
uint16_t GBMachine::getAF() const
{
    return (static_cast<uint16_t>(pImpl->registers[static_cast<size_t>(GBRegister::A)]) << 8) |
           (pImpl->registers[static_cast<size_t>(GBRegister::F)] & 0xF0);
}

void GBMachine::setAF(uint16_t value)
{
    pImpl->registers[static_cast<size_t>(GBRegister::A)] = static_cast<uint8_t>(value >> 8);
    pImpl->registers[static_cast<size_t>(GBRegister::F)] = static_cast<uint8_t>(value & 0xF0);
}

uint16_t GBMachine::getBC() const
{
    return (static_cast<uint16_t>(pImpl->registers[static_cast<size_t>(GBRegister::B)]) << 8) |
           pImpl->registers[static_cast<size_t>(GBRegister::C)];
}

void GBMachine::setBC(uint16_t value)
{
    pImpl->registers[static_cast<size_t>(GBRegister::B)] = static_cast<uint8_t>(value >> 8);
    pImpl->registers[static_cast<size_t>(GBRegister::C)] = static_cast<uint8_t>(value & 0xFF);
}

uint16_t GBMachine::getDE() const
{
    return (static_cast<uint16_t>(pImpl->registers[static_cast<size_t>(GBRegister::D)]) << 8) |
           pImpl->registers[static_cast<size_t>(GBRegister::E)];
}

void GBMachine::setDE(uint16_t value)
{
    pImpl->registers[static_cast<size_t>(GBRegister::D)] = static_cast<uint8_t>(value >> 8);
    pImpl->registers[static_cast<size_t>(GBRegister::E)] = static_cast<uint8_t>(value & 0xFF);
}

uint16_t GBMachine::getHL() const
{
    return (static_cast<uint16_t>(pImpl->registers[static_cast<size_t>(GBRegister::H)]) << 8) |
           pImpl->registers[static_cast<size_t>(GBRegister::L)];
}

void GBMachine::setHL(uint16_t value)
{
    pImpl->registers[static_cast<size_t>(GBRegister::H)] = static_cast<uint8_t>(value >> 8);
    pImpl->registers[static_cast<size_t>(GBRegister::L)] = static_cast<uint8_t>(value & 0xFF);
}

// === Special Registers ===
uint16_t GBMachine::getPC() const { return pImpl->pc; }
void GBMachine::setPC(uint16_t value) { pImpl->pc = value; }

uint16_t GBMachine::getSP() const { return pImpl->sp; }
void GBMachine::setSP(uint16_t value) { pImpl->sp = value; }

// === Flag Operations ===
bool GBMachine::getZeroFlag() const
{
    return (pImpl->registers[static_cast<size_t>(GBRegister::F)] & GBFlags::ZERO) != 0;
}

void GBMachine::setZeroFlag(bool value)
{
    uint8_t &f = pImpl->registers[static_cast<size_t>(GBRegister::F)];
    if (value)
        f |= GBFlags::ZERO;
    else
        f &= ~GBFlags::ZERO;
}

bool GBMachine::getSubtractFlag() const
{
    return (pImpl->registers[static_cast<size_t>(GBRegister::F)] & GBFlags::SUBTRACT) != 0;
}

void GBMachine::setSubtractFlag(bool value)
{
    uint8_t &f = pImpl->registers[static_cast<size_t>(GBRegister::F)];
    if (value)
        f |= GBFlags::SUBTRACT;
    else
        f &= ~GBFlags::SUBTRACT;
}

bool GBMachine::getHalfCarryFlag() const
{
    return (pImpl->registers[static_cast<size_t>(GBRegister::F)] & GBFlags::HALF_CARRY) != 0;
}

void GBMachine::setHalfCarryFlag(bool value)
{
    uint8_t &f = pImpl->registers[static_cast<size_t>(GBRegister::F)];
    if (value)
        f |= GBFlags::HALF_CARRY;
    else
        f &= ~GBFlags::HALF_CARRY;
}

bool GBMachine::getCarryFlag() const
{
    return (pImpl->registers[static_cast<size_t>(GBRegister::F)] & GBFlags::CARRY) != 0;
}

void GBMachine::setCarryFlag(bool value)
{
    uint8_t &f = pImpl->registers[static_cast<size_t>(GBRegister::F)];
    if (value)
        f |= GBFlags::CARRY;
    else
        f &= ~GBFlags::CARRY;
}

// === Interrupt Management ===
bool GBMachine::getIME() const { return pImpl->ime; }
void GBMachine::setIME(bool value) { pImpl->ime = value; }

uint8_t GBMachine::getIE() const { return pImpl->ie; }
void GBMachine::setIE(uint8_t value) { pImpl->ie = value; }

uint8_t GBMachine::getIF() const { return pImpl->if_reg; }
void GBMachine::setIF(uint8_t value) { pImpl->if_reg = value; }

void GBMachine::requestInterrupt(GBInterrupt interrupt)
{
    pImpl->if_reg |= static_cast<uint8_t>(interrupt);
}

bool GBMachine::hasInterruptPending() const
{
    return (pImpl->ie & pImpl->if_reg & 0x1F) != 0;
}

GBInterrupt GBMachine::getHighestPriorityInterrupt() const
{
    uint8_t pending = pImpl->ie & pImpl->if_reg & 0x1F;

    // Priority order: VBlank > LCD > Timer > Serial > Joypad
    if (pending & static_cast<uint8_t>(GBInterrupt::VBLANK))
        return GBInterrupt::VBLANK;
    if (pending & static_cast<uint8_t>(GBInterrupt::LCD_STAT))
        return GBInterrupt::LCD_STAT;
    if (pending & static_cast<uint8_t>(GBInterrupt::TIMER))
        return GBInterrupt::TIMER;
    if (pending & static_cast<uint8_t>(GBInterrupt::SERIAL))
        return GBInterrupt::SERIAL;
    if (pending & static_cast<uint8_t>(GBInterrupt::JOYPAD))
        return GBInterrupt::JOYPAD;

    return GBInterrupt::VBLANK; // Shouldn't reach here
}

// === CPU State ===
bool GBMachine::isHalted() const { return pImpl->halted; }
void GBMachine::setHalted(bool value) { pImpl->halted = value; }

bool GBMachine::isStopped() const { return pImpl->stopped; }
void GBMachine::setStopped(bool value) { pImpl->stopped = value; }

// === Cycle Management ===
uint64_t GBMachine::getCycles() const { return pImpl->cycles; }

void GBMachine::advanceCycles(uint8_t cycles)
{
    pImpl->cycles += cycles;
}

void GBMachine::resetCycles()
{
    pImpl->cycles = 0;
}

// === GBC Specific ===
bool GBMachine::isDoubleSpeed() const { return pImpl->double_speed; }
void GBMachine::setDoubleSpeed(bool value) { pImpl->double_speed = value; }

uint8_t GBMachine::getSpeedSwitch() const { return pImpl->key1; }
void GBMachine::setSpeedSwitch(uint8_t value) { pImpl->key1 = value; }

// === Debugging ===
void GBMachine::printState() const
{
    std::cout << "=== Game Boy CPU State ===" << std::endl;
    std::cout << std::hex << std::uppercase << std::setfill('0');

    std::cout << "AF: " << std::setw(4) << getAF()
              << " (A:" << std::setw(2) << static_cast<int>(getA())
              << " F:" << std::setw(2) << static_cast<int>(getF()) << ")" << std::endl;

    std::cout << "BC: " << std::setw(4) << getBC()
              << " (B:" << std::setw(2) << static_cast<int>(getB())
              << " C:" << std::setw(2) << static_cast<int>(getC()) << ")" << std::endl;

    std::cout << "DE: " << std::setw(4) << getDE()
              << " (D:" << std::setw(2) << static_cast<int>(getD())
              << " E:" << std::setw(2) << static_cast<int>(getE()) << ")" << std::endl;

    std::cout << "HL: " << std::setw(4) << getHL()
              << " (H:" << std::setw(2) << static_cast<int>(getH())
              << " L:" << std::setw(2) << static_cast<int>(getL()) << ")" << std::endl;

    std::cout << "PC: " << std::setw(4) << getPC() << std::endl;
    std::cout << "SP: " << std::setw(4) << getSP() << std::endl;

    std::cout << std::endl
              << "Flags: ";
    std::cout << (getZeroFlag() ? "Z" : "-");
    std::cout << (getSubtractFlag() ? "N" : "-");
    std::cout << (getHalfCarryFlag() ? "H" : "-");
    std::cout << (getCarryFlag() ? "C" : "-");
    std::cout << std::endl;

    std::cout << std::endl
              << "IME: " << (getIME() ? "1" : "0") << std::endl;
    std::cout << "IE:  " << std::setw(2) << static_cast<int>(getIE()) << std::endl;
    std::cout << "IF:  " << std::setw(2) << static_cast<int>(getIF()) << std::endl;

    std::cout << std::dec << std::endl;
    std::cout << "Cycles: " << getCycles() << std::endl;
    std::cout << "Halted: " << (isHalted() ? "Yes" : "No") << std::endl;
    std::cout << "Stopped: " << (isStopped() ? "Yes" : "No") << std::endl;

    if (isDoubleSpeed())
    {
        std::cout << "Speed: Double" << std::endl;
    }

    std::cout << "==========================" << std::endl;
}
