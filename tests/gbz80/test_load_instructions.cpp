#define CATCH_CONFIG_MAIN
#include "../../tests/catch2/catch_amalgamated.hpp"
#include "../src/gbz80/instructions/LoadInstructions.hpp"
#include "../src/gbz80/Machine.hpp"
#include "../src/gbz80/Memory.hpp"

TEST_CASE("LD r,r' - Load register to register", "[gbz80][instructions][load]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("LD A,B")
    {
        machine.setB(0x42);
        LD_R_R instr(GBRegister::A, GBRegister::B);

        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x42);
        REQUIRE(cycles == 4);
        REQUIRE(instr.size() == 1);
        REQUIRE(instr.mnemonic() == "LD A,B");
    }

    SECTION("LD D,E")
    {
        machine.setE(0xFF);
        LD_R_R instr(GBRegister::D, GBRegister::E);

        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getD() == 0xFF);
        REQUIRE(cycles == 4);
    }

    SECTION("LD H,L")
    {
        machine.setL(0x12);
        LD_R_R instr(GBRegister::H, GBRegister::L);

        instr.execute(machine, memory);

        REQUIRE(machine.getH() == 0x12);
    }
}

TEST_CASE("LD r,n - Load immediate to register", "[gbz80][instructions][load]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("LD A,42")
    {
        LD_R_N instr(GBRegister::A, 0x42);

        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x42);
        REQUIRE(cycles == 8);
        REQUIRE(instr.size() == 2);
        REQUIRE(instr.mnemonic() == "LD A,$42");
    }

    SECTION("LD C,FF")
    {
        LD_R_N instr(GBRegister::C, 0xFF);

        instr.execute(machine, memory);

        REQUIRE(machine.getC() == 0xFF);
    }
}

TEST_CASE("LD r,(HL) - Load from memory at HL", "[gbz80][instructions][load]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setHL(0xC000);
    memory.write(0xC000, 0x55);

    LD_R_HL instr(GBRegister::A);
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(machine.getA() == 0x55);
    REQUIRE(cycles == 8);
    REQUIRE(instr.size() == 1);
    REQUIRE(instr.mnemonic() == "LD A,(HL)");
}

TEST_CASE("LD (HL),r - Load register to memory at HL", "[gbz80][instructions][load]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setHL(0xC000);
    machine.setB(0xAA);

    LD_HL_R instr(GBRegister::B);
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(memory.read(0xC000) == 0xAA);
    REQUIRE(cycles == 8);
    REQUIRE(instr.mnemonic() == "LD (HL),B");
}

TEST_CASE("LD (HL),n - Load immediate to memory at HL", "[gbz80][instructions][load]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setHL(0xC000);

    LD_HL_N instr(0x33);
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(memory.read(0xC000) == 0x33);
    REQUIRE(cycles == 12);
    REQUIRE(instr.size() == 2);
}

TEST_CASE("LD A,(BC) and LD A,(DE)", "[gbz80][instructions][load]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("LD A,(BC)")
    {
        machine.setBC(0xC100);
        memory.write(0xC100, 0x77);

        LD_A_BC instr;
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x77);
        REQUIRE(cycles == 8);
    }

    SECTION("LD A,(DE)")
    {
        machine.setDE(0xC200);
        memory.write(0xC200, 0x88);

        LD_A_DE instr;
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x88);
    }
}

TEST_CASE("LD (BC),A and LD (DE),A", "[gbz80][instructions][load]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setA(0x99);

    SECTION("LD (BC),A")
    {
        machine.setBC(0xC100);

        LD_BC_A instr;
        instr.execute(machine, memory);

        REQUIRE(memory.read(0xC100) == 0x99);
    }

    SECTION("LD (DE),A")
    {
        machine.setDE(0xC200);

        LD_DE_A instr;
        instr.execute(machine, memory);

        REQUIRE(memory.read(0xC200) == 0x99);
    }
}

TEST_CASE("LD A,(nn) and LD (nn),A", "[gbz80][instructions][load]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("LD A,(nn)")
    {
        memory.write(0xC050, 0xBB);

        LD_A_NN instr(0xC050);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0xBB);
        REQUIRE(cycles == 16);
        REQUIRE(instr.size() == 3);
    }

    SECTION("LD (nn),A")
    {
        machine.setA(0xCC);

        LD_NN_A instr(0xC060);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(memory.read(0xC060) == 0xCC);
        REQUIRE(cycles == 16);
    }
}

TEST_CASE("LDH - High memory operations", "[gbz80][instructions][load]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("LDH A,(n)")
    {
        memory.write(0xFF80, 0xEE);

        LDH_A_N instr(0x80);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0xEE);
        REQUIRE(cycles == 12);
    }

    SECTION("LDH (n),A")
    {
        machine.setA(0xDD);

        LDH_N_A instr(0x90);
        instr.execute(machine, memory);

        REQUIRE(memory.read(0xFF90) == 0xDD);
    }

    SECTION("LDH A,(C)")
    {
        machine.setC(0x44);
        memory.write(0xFF44, 0x11);

        LDH_A_C instr;
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x11);
        REQUIRE(cycles == 8);
    }

    SECTION("LDH (C),A")
    {
        machine.setC(0x45);
        machine.setA(0x22);

        LDH_C_A instr;
        instr.execute(machine, memory);

        REQUIRE(memory.read(0xFF45) == 0x22);
    }
}

TEST_CASE("LDI and LDD - Load with auto increment/decrement", "[gbz80][instructions][load]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("LDI (HL),A")
    {
        machine.setHL(0xC000);
        machine.setA(0x11);

        LDI_HL_A instr;
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(memory.read(0xC000) == 0x11);
        REQUIRE(machine.getHL() == 0xC001);
        REQUIRE(cycles == 8);
    }

    SECTION("LDI A,(HL)")
    {
        machine.setHL(0xC000);
        memory.write(0xC000, 0x22);

        LDI_A_HL instr;
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x22);
        REQUIRE(machine.getHL() == 0xC001);
    }

    SECTION("LDD (HL),A")
    {
        machine.setHL(0xC000);
        machine.setA(0x33);

        LDD_HL_A instr;
        instr.execute(machine, memory);

        REQUIRE(memory.read(0xC000) == 0x33);
        REQUIRE(machine.getHL() == 0xBFFF);
    }

    SECTION("LDD A,(HL)")
    {
        machine.setHL(0xC000);
        memory.write(0xC000, 0x44);

        LDD_A_HL instr;
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0x44);
        REQUIRE(machine.getHL() == 0xBFFF);
    }
}

TEST_CASE("LD rr,nn - Load 16-bit immediate", "[gbz80][instructions][load]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("LD BC,1234")
    {
        LD_RR_NN instr(LD_RR_NN::RegisterPair::BC, 0x1234);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getBC() == 0x1234);
        REQUIRE(cycles == 12);
        REQUIRE(instr.size() == 3);
        REQUIRE(instr.mnemonic() == "LD BC,$1234");
    }

    SECTION("LD DE,5678")
    {
        LD_RR_NN instr(LD_RR_NN::RegisterPair::DE, 0x5678);
        instr.execute(machine, memory);

        REQUIRE(machine.getDE() == 0x5678);
    }

    SECTION("LD HL,ABCD")
    {
        LD_RR_NN instr(LD_RR_NN::RegisterPair::HL, 0xABCD);
        instr.execute(machine, memory);

        REQUIRE(machine.getHL() == 0xABCD);
    }

    SECTION("LD SP,FFFE")
    {
        LD_RR_NN instr(LD_RR_NN::RegisterPair::SP, 0xFFFE);
        instr.execute(machine, memory);

        REQUIRE(machine.getSP() == 0xFFFE);
    }
}

TEST_CASE("LD (nn),SP - Store SP in memory", "[gbz80][instructions][load]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setSP(0x1234);

    LD_NN_SP instr(0xC000);
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(memory.read(0xC000) == 0x34); // Low byte
    REQUIRE(memory.read(0xC001) == 0x12); // High byte
    REQUIRE(cycles == 20);
    REQUIRE(instr.size() == 3);
}

TEST_CASE("LD SP,HL - Load HL to SP", "[gbz80][instructions][load]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setHL(0xC0FF);

    LD_SP_HL instr;
    uint8_t cycles = instr.execute(machine, memory);

    REQUIRE(machine.getSP() == 0xC0FF);
    REQUIRE(cycles == 8);
}

TEST_CASE("PUSH rr - Push to stack", "[gbz80][instructions][load]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setSP(0xFFFE);

    SECTION("PUSH BC")
    {
        machine.setBC(0x1234);

        PUSH_RR instr(PUSH_RR::RegisterPair::BC);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getSP() == 0xFFFC);
        REQUIRE(memory.read(0xFFFC) == 0x34); // Low byte
        REQUIRE(memory.read(0xFFFD) == 0x12); // High byte
        REQUIRE(cycles == 16);
        REQUIRE(instr.mnemonic() == "PUSH BC");
    }

    SECTION("PUSH AF")
    {
        machine.setAF(0x5670); // F register only uses upper 4 bits

        PUSH_RR instr(PUSH_RR::RegisterPair::AF);
        instr.execute(machine, memory);

        REQUIRE(machine.getSP() == 0xFFFC);
        REQUIRE(memory.read(0xFFFC) == 0x70); // Low byte (F)
        REQUIRE(memory.read(0xFFFD) == 0x56); // High byte (A)
    }
}

TEST_CASE("POP rr - Pop from stack", "[gbz80][instructions][load]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setSP(0xFFFC);
    memory.write(0xFFFC, 0x34);
    memory.write(0xFFFD, 0x12);

    SECTION("POP DE")
    {
        POP_RR instr(POP_RR::RegisterPair::DE);
        uint8_t cycles = instr.execute(machine, memory);

        REQUIRE(machine.getDE() == 0x1234);
        REQUIRE(machine.getSP() == 0xFFFE);
        REQUIRE(cycles == 12);
        REQUIRE(instr.mnemonic() == "POP DE");
    }

    SECTION("POP AF - F register masking")
    {
        memory.write(0xFFFC, 0xF5); // Lower 4 bits should be masked
        memory.write(0xFFFD, 0xAB);

        POP_RR instr(POP_RR::RegisterPair::AF);
        instr.execute(machine, memory);

        REQUIRE(machine.getA() == 0xAB);
        REQUIRE(machine.getF() == 0xF0); // Lower 4 bits masked
        REQUIRE(machine.getAF() == 0xABF0);
    }
}

TEST_CASE("Stack operations - PUSH then POP", "[gbz80][instructions][load]")
{
    GBMachine machine;
    GBMemory memory;

    machine.setSP(0xFFFE);
    machine.setHL(0xABCD);

    // Push HL
    PUSH_RR push(PUSH_RR::RegisterPair::HL);
    push.execute(machine, memory);

    // Modify HL
    machine.setHL(0x0000);
    REQUIRE(machine.getHL() == 0x0000);

    // Pop back to BC
    POP_RR pop(POP_RR::RegisterPair::BC);
    pop.execute(machine, memory);

    REQUIRE(machine.getBC() == 0xABCD);
    REQUIRE(machine.getSP() == 0xFFFE);
}
