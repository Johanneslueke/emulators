#include "LoadInstructions.hpp"
#include <sstream>
#include <iomanip>

// Helper function to get register name string
static std::string getRegisterName(GBRegister reg)
{
    switch (reg)
    {
        case GBRegister::A: return "A";
        case GBRegister::F: return "F";
        case GBRegister::B: return "B";
        case GBRegister::C: return "C";
        case GBRegister::D: return "D";
        case GBRegister::E: return "E";
        case GBRegister::H: return "H";
        case GBRegister::L: return "L";
        default: return "?";
    }
}

// LD r,r'
uint8_t LD_R_R::execute(GBMachine& machine, GBMemory& memory)
{
    (void)memory;
    machine.setRegister(dest, machine.getRegister(src));
    return cycles();
}

std::string LD_R_R::mnemonic() const
{
    return "LD " + getRegisterName(dest) + "," + getRegisterName(src);
}

// LD r,n
uint8_t LD_R_N::execute(GBMachine& machine, GBMemory& memory)
{
    (void)memory;
    machine.setRegister(dest, value);
    return cycles();
}

std::string LD_R_N::mnemonic() const
{
    std::stringstream ss;
    ss << "LD " << getRegisterName(dest) << ",$" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(value);
    return ss.str();
}

// LD r,(HL)
uint8_t LD_R_HL::execute(GBMachine& machine, GBMemory& memory)
{
    uint8_t value = memory.read(machine.getHL());
    machine.setRegister(dest, value);
    return cycles();
}

std::string LD_R_HL::mnemonic() const
{
    return "LD " + getRegisterName(dest) + ",(HL)";
}

// LD (HL),r
uint8_t LD_HL_R::execute(GBMachine& machine, GBMemory& memory)
{
    memory.write(machine.getHL(), machine.getRegister(src));
    return cycles();
}

std::string LD_HL_R::mnemonic() const
{
    return "LD (HL)," + getRegisterName(src);
}

// LD (HL),n
uint8_t LD_HL_N::execute(GBMachine& machine, GBMemory& memory)
{
    memory.write(machine.getHL(), value);
    return cycles();
}

std::string LD_HL_N::mnemonic() const
{
    std::stringstream ss;
    ss << "LD (HL),$" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(value);
    return ss.str();
}

// LD A,(BC)
uint8_t LD_A_BC::execute(GBMachine& machine, GBMemory& memory)
{
    machine.setA(memory.read(machine.getBC()));
    return cycles();
}

// LD A,(DE)
uint8_t LD_A_DE::execute(GBMachine& machine, GBMemory& memory)
{
    machine.setA(memory.read(machine.getDE()));
    return cycles();
}

// LD (BC),A
uint8_t LD_BC_A::execute(GBMachine& machine, GBMemory& memory)
{
    memory.write(machine.getBC(), machine.getA());
    return cycles();
}

// LD (DE),A
uint8_t LD_DE_A::execute(GBMachine& machine, GBMemory& memory)
{
    memory.write(machine.getDE(), machine.getA());
    return cycles();
}

// LD A,(nn)
uint8_t LD_A_NN::execute(GBMachine& machine, GBMemory& memory)
{
    machine.setA(memory.read(address));
    return cycles();
}

std::string LD_A_NN::mnemonic() const
{
    std::stringstream ss;
    ss << "LD A,($" << std::hex << std::setw(4) << std::setfill('0') << address << ")";
    return ss.str();
}

// LD (nn),A
uint8_t LD_NN_A::execute(GBMachine& machine, GBMemory& memory)
{
    memory.write(address, machine.getA());
    return cycles();
}

std::string LD_NN_A::mnemonic() const
{
    std::stringstream ss;
    ss << "LD ($" << std::hex << std::setw(4) << std::setfill('0') << address << "),A";
    return ss.str();
}

// LDH A,(FF00+n)
uint8_t LDH_A_N::execute(GBMachine& machine, GBMemory& memory)
{
    machine.setA(memory.read(0xFF00 + offset));
    return cycles();
}

std::string LDH_A_N::mnemonic() const
{
    std::stringstream ss;
    ss << "LDH A,($" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(offset) << ")";
    return ss.str();
}

// LDH (FF00+n),A
uint8_t LDH_N_A::execute(GBMachine& machine, GBMemory& memory)
{
    memory.write(0xFF00 + offset, machine.getA());
    return cycles();
}

std::string LDH_N_A::mnemonic() const
{
    std::stringstream ss;
    ss << "LDH ($" << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(offset) << "),A";
    return ss.str();
}

// LDH A,(FF00+C)
uint8_t LDH_A_C::execute(GBMachine& machine, GBMemory& memory)
{
    machine.setA(memory.read(0xFF00 + machine.getC()));
    return cycles();
}

// LDH (FF00+C),A
uint8_t LDH_C_A::execute(GBMachine& machine, GBMemory& memory)
{
    memory.write(0xFF00 + machine.getC(), machine.getA());
    return cycles();
}

// LDI (HL),A
uint8_t LDI_HL_A::execute(GBMachine& machine, GBMemory& memory)
{
    memory.write(machine.getHL(), machine.getA());
    machine.setHL(machine.getHL() + 1);
    return cycles();
}

// LDI A,(HL)
uint8_t LDI_A_HL::execute(GBMachine& machine, GBMemory& memory)
{
    machine.setA(memory.read(machine.getHL()));
    machine.setHL(machine.getHL() + 1);
    return cycles();
}

// LDD (HL),A
uint8_t LDD_HL_A::execute(GBMachine& machine, GBMemory& memory)
{
    memory.write(machine.getHL(), machine.getA());
    machine.setHL(machine.getHL() - 1);
    return cycles();
}

// LDD A,(HL)
uint8_t LDD_A_HL::execute(GBMachine& machine, GBMemory& memory)
{
    machine.setA(memory.read(machine.getHL()));
    machine.setHL(machine.getHL() - 1);
    return cycles();
}

// LD rr,nn
uint8_t LD_RR_NN::execute(GBMachine& machine, GBMemory& memory)
{
    (void)memory;
    switch (dest)
    {
        case RegisterPair::BC: machine.setBC(value); break;
        case RegisterPair::DE: machine.setDE(value); break;
        case RegisterPair::HL: machine.setHL(value); break;
        case RegisterPair::SP: machine.setSP(value); break;
    }
    return cycles();
}

std::string LD_RR_NN::mnemonic() const
{
    std::stringstream ss;
    std::string reg;
    switch (dest)
    {
        case RegisterPair::BC: reg = "BC"; break;
        case RegisterPair::DE: reg = "DE"; break;
        case RegisterPair::HL: reg = "HL"; break;
        case RegisterPair::SP: reg = "SP"; break;
    }
    ss << "LD " << reg << ",$" << std::hex << std::setw(4) << std::setfill('0') << value;
    return ss.str();
}

// LD (nn),SP
uint8_t LD_NN_SP::execute(GBMachine& machine, GBMemory& memory)
{
    uint16_t sp = machine.getSP();
    memory.write(address, static_cast<uint8_t>(sp & 0xFF));
    memory.write(address + 1, static_cast<uint8_t>(sp >> 8));
    return cycles();
}

std::string LD_NN_SP::mnemonic() const
{
    std::stringstream ss;
    ss << "LD ($" << std::hex << std::setw(4) << std::setfill('0') << address << "),SP";
    return ss.str();
}

// LD SP,HL
uint8_t LD_SP_HL::execute(GBMachine& machine, GBMemory& memory)
{
    (void)memory;
    machine.setSP(machine.getHL());
    return cycles();
}

// PUSH rr
uint8_t PUSH_RR::execute(GBMachine& machine, GBMemory& memory)
{
    uint16_t value;
    switch (src)
    {
        case RegisterPair::BC: value = machine.getBC(); break;
        case RegisterPair::DE: value = machine.getDE(); break;
        case RegisterPair::HL: value = machine.getHL(); break;
        case RegisterPair::AF: value = machine.getAF(); break;
    }
    
    machine.setSP(machine.getSP() - 2);
    memory.write(machine.getSP(), static_cast<uint8_t>(value & 0xFF));
    memory.write(machine.getSP() + 1, static_cast<uint8_t>(value >> 8));
    return cycles();
}

std::string PUSH_RR::mnemonic() const
{
    std::string reg;
    switch (src)
    {
        case RegisterPair::BC: reg = "BC"; break;
        case RegisterPair::DE: reg = "DE"; break;
        case RegisterPair::HL: reg = "HL"; break;
        case RegisterPair::AF: reg = "AF"; break;
    }
    return "PUSH " + reg;
}

// POP rr
uint8_t POP_RR::execute(GBMachine& machine, GBMemory& memory)
{
    uint8_t low = memory.read(machine.getSP());
    uint8_t high = memory.read(machine.getSP() + 1);
    uint16_t value = (static_cast<uint16_t>(high) << 8) | low;
    
    switch (dest)
    {
        case RegisterPair::BC: machine.setBC(value); break;
        case RegisterPair::DE: machine.setDE(value); break;
        case RegisterPair::HL: machine.setHL(value); break;
        case RegisterPair::AF: machine.setAF(value); break;
    }
    
    machine.setSP(machine.getSP() + 2);
    return cycles();
}

std::string POP_RR::mnemonic() const
{
    std::string reg;
    switch (dest)
    {
        case RegisterPair::BC: reg = "BC"; break;
        case RegisterPair::DE: reg = "DE"; break;
        case RegisterPair::HL: reg = "HL"; break;
        case RegisterPair::AF: reg = "AF"; break;
    }
    return "POP " + reg;
}
