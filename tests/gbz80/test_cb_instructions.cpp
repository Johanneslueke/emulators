#include "../catch2/catch_amalgamated.hpp"
#include "../../src/gbz80/Machine.hpp"
#include "../../src/gbz80/Memory.hpp"
#include "../../src/gbz80/VM.hpp"
#include "../../src/gbz80/Instruction.hpp"
#include "../../src/gbz80/instructions/CBInstructions.hpp"

TEST_CASE("CB - Rotate Circular Instructions", "[cbrotate]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("RLC_R - Rotate Left Circular")
    {
        machine.setA(0b10110010); // A with MSB set
        machine.setCarryFlag(false);

        RLC_R rlc_a(GBRegister::A);
        rlc_a.execute(machine, memory);

        REQUIRE(machine.getA() == 0b01100101);   // Shifted left, MSB wraps to LSB
        REQUIRE(machine.getCarryFlag() == true); // MSB went to carry
        REQUIRE(machine.getZeroFlag() == false);
    }

    SECTION("RRC_R - Rotate Right Circular")
    {
        machine.setA(0b10110011); // A with LSB set
        machine.setCarryFlag(false);

        RRC_R rrc_a(GBRegister::A);
        rrc_a.execute(machine, memory);

        REQUIRE(machine.getA() == 0b11011001);   // Shifted right, LSB wraps to MSB
        REQUIRE(machine.getCarryFlag() == true); // LSB went to carry
    }

    SECTION("RL_R - Rotate Left through Carry")
    {
        machine.setB(0b10110010); // B register
        machine.setCarryFlag(true);

        RL_R rl_b(GBRegister::B);
        rl_b.execute(machine, memory);

        REQUIRE(machine.getB() == 0b01100101);   // Shifted left with carry
        REQUIRE(machine.getCarryFlag() == true); // Old MSB to carry
    }

    SECTION("RR_R - Rotate Right through Carry")
    {
        machine.setC(0b10110011); // C register
        machine.setCarryFlag(false);

        RR_R rr_c(GBRegister::C);
        rr_c.execute(machine, memory);

        REQUIRE(machine.getC() == 0b01011001);   // Shifted right with carry (0)
        REQUIRE(machine.getCarryFlag() == true); // Old LSB to carry
    }
}

TEST_CASE("CB - Shift Instructions", "[cbshift]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("SLA_R - Shift Left Arithmetic")
    {
        machine.setD(0b11010110); // D register

        SLA_R sla_d(GBRegister::D);
        sla_d.execute(machine, memory);

        REQUIRE(machine.getD() == 0b10101100);   // Shifted left, LSB = 0
        REQUIRE(machine.getCarryFlag() == true); // MSB went to carry
    }

    SECTION("SRA_R - Shift Right Arithmetic (preserves MSB)")
    {
        machine.setE(0b10110010); // E register with MSB set

        SRA_R sra_e(GBRegister::E);
        sra_e.execute(machine, memory);

        REQUIRE(machine.getE() == 0b11011001);    // Shifted right, MSB preserved
        REQUIRE(machine.getCarryFlag() == false); // LSB was 0
    }

    SECTION("SRL_R - Shift Right Logical (MSB = 0)")
    {
        machine.setH(0b10110010); // H register

        SRL_R srl_h(GBRegister::H);
        srl_h.execute(machine, memory);

        REQUIRE(machine.getH() == 0b01011001); // Shifted right, MSB = 0
        REQUIRE(machine.getCarryFlag() == false);
    }

    SECTION("SWAP_R - Swap Nibbles")
    {
        machine.setL(0xAB); // L register, nibbles: A=10, B=11

        SWAP_R swap_l(GBRegister::L);
        swap_l.execute(machine, memory);

        REQUIRE(machine.getL() == 0xBA);          // Nibbles swapped: B=11, A=10
        REQUIRE(machine.getCarryFlag() == false); // SWAP always clears carry
        REQUIRE(machine.getZeroFlag() == false);
    }
}

TEST_CASE("CB - Bit Test Instructions", "[cbbit]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("BIT_R - Test Bit Set")
    {
        machine.setA(0b00100000); // A with bit 5 set

        BIT_R bit5_a(5, GBRegister::A);
        bit5_a.execute(machine, memory);

        REQUIRE(machine.getZeroFlag() == false);     // Bit is set, so Z = 0
        REQUIRE(machine.getSubtractFlag() == false); // BIT clears N
        REQUIRE(machine.getHalfCarryFlag() == true); // BIT sets H
    }

    SECTION("BIT_R - Test Bit Clear")
    {
        machine.setB(0b00011111); // B with bit 5 clear

        BIT_R bit5_b(5, GBRegister::B);
        bit5_b.execute(machine, memory);

        REQUIRE(machine.getZeroFlag() == true); // Bit is clear, so Z = 1
    }
}

TEST_CASE("CB - Bit Set Instructions", "[cbset]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("SET_R - Set Bit")
    {
        machine.setC(0b00000000); // C register all zeros

        SET_R set3_c(3, GBRegister::C);
        set3_c.execute(machine, memory);

        REQUIRE(machine.getC() == 0b00001000); // Bit 3 set
    }

    SECTION("SET_R - Set Already Set Bit")
    {
        machine.setD(0b00001000); // D with bit 3 already set

        SET_R set3_d(3, GBRegister::D);
        set3_d.execute(machine, memory);

        REQUIRE(machine.getD() == 0b00001000); // Still just bit 3
    }
}

TEST_CASE("CB - Bit Reset Instructions", "[cbres]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("RES_R - Reset Bit")
    {
        machine.setE(0b11111111); // E register all ones

        RES_R res2_e(2, GBRegister::E);
        res2_e.execute(machine, memory);

        REQUIRE(machine.getE() == 0b11111011); // Bit 2 cleared
    }

    SECTION("RES_R - Reset Already Clear Bit")
    {
        machine.setH(0b11111011); // H with bit 2 already clear

        RES_R res2_h(2, GBRegister::H);
        res2_h.execute(machine, memory);

        REQUIRE(machine.getH() == 0b11111011); // Still clear
    }
}

TEST_CASE("CB - Memory (HL) Instructions", "[cbmemory]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("RLC (HL) - Rotate Left Circular at Memory")
    {
        machine.setHL(0x8000);
        memory.write(0x8000, 0b10110010);

        RLC_HL rlc_hl;
        rlc_hl.execute(machine, memory);

        REQUIRE(memory.read(0x8000) == 0b01100101);
        REQUIRE(machine.getCarryFlag() == true);
    }

    SECTION("SWAP (HL) - Swap Nibbles at Memory")
    {
        machine.setHL(0x8100);
        memory.write(0x8100, 0x3C);

        SWAP_HL swap_hl;
        swap_hl.execute(machine, memory);

        REQUIRE(memory.read(0x8100) == 0xC3);
        REQUIRE(machine.getZeroFlag() == false);
    }

    SECTION("BIT_HL - Test Bit at Memory")
    {
        machine.setHL(0x8200);
        memory.write(0x8200, 0b01000000);

        BIT_HL bit6_hl(6);
        bit6_hl.execute(machine, memory);

        REQUIRE(machine.getZeroFlag() == false);
        REQUIRE(machine.getHalfCarryFlag() == true);
    }

    SECTION("SET_HL - Set Bit at Memory")
    {
        machine.setHL(0x8300);
        memory.write(0x8300, 0b00000000);

        SET_HL set5_hl(5);
        set5_hl.execute(machine, memory);

        REQUIRE(memory.read(0x8300) == 0b00100000);
    }

    SECTION("RES_HL - Reset Bit at Memory")
    {
        machine.setHL(0x8400);
        memory.write(0x8400, 0b11111111);

        RES_HL res4_hl(4);
        res4_hl.execute(machine, memory);

        REQUIRE(memory.read(0x8400) == 0b11101111);
    }
}

TEST_CASE("CB - Instruction Factory Integration", "[cbfactory]")
{
    GBMachine machine;
    GBMemory memory;

    SECTION("Factory creates RLC A (CB 07)")
    {
        auto instr = GBInstructionFactory::create(0xCB, 0x07, 0x00);
        REQUIRE(instr != nullptr);
        REQUIRE(instr->mnemonic() == "RLC A");
        REQUIRE(instr->size() == 2); // CB prefix + operand
        REQUIRE(instr->cycles() == 8);
    }

    SECTION("Factory creates SWAP B (CB 38)")
    {
        auto instr = GBInstructionFactory::create(0xCB, 0x38, 0x00);
        REQUIRE(instr != nullptr);
        REQUIRE(instr->mnemonic() == "SWAP B");
    }

    SECTION("Factory creates BIT 0,C (CB 41)")
    {
        auto instr = GBInstructionFactory::create(0xCB, 0x41, 0x00);
        REQUIRE(instr != nullptr);
        REQUIRE(instr->mnemonic() == "BIT 0,C");
    }

    SECTION("Factory creates SET 3,D (CB DA)")
    {
        auto instr = GBInstructionFactory::create(0xCB, 0xDA, 0x00);
        REQUIRE(instr != nullptr);
        REQUIRE(instr->mnemonic() == "SET 3,D");
    }

    SECTION("Factory creates RES 7,E (CB BB)")
    {
        auto instr = GBInstructionFactory::create(0xCB, 0xBB, 0x00);
        REQUIRE(instr != nullptr);
        REQUIRE(instr->mnemonic() == "RES 7,E");
    }
}

TEST_CASE("CB - Program Execution with CB Instructions", "[cbprogram]")
{
    GBVM vm;

    SECTION("Rotate and test operation")
    {
        // Program: RLC A, BIT 0,A
        // Load 0x80 into A
        uint8_t program[] = {
            0x3E, 0x80, // LD A,0x80
            0xCB, 0x07, // RLC A (should become 0x01, carry=1)
            0xCB, 0x47, // BIT 0,A (bit 0 is now set, Z=0)
            0x00        // NOP
        };

        vm.loadProgram(program, sizeof(program));
        vm.run(1000);

        GBMachine &machine = vm.getMachine();
        REQUIRE(machine.getA() == 0x01);
        REQUIRE(machine.getCarryFlag() == true);
        REQUIRE(machine.getZeroFlag() == false); // Bit 0 is set
    }

    SECTION("Swap nibbles and test")
    {
        // Program: LD A,0xAB; SWAP A; BIT 0,A
        uint8_t program[] = {
            0x3E, 0xAB, // LD A,0xAB
            0xCB, 0x3F, // SWAP A (0xAB becomes 0xBA)
            0xCB, 0x47, // BIT 0,A (bit 0 of 0xBA is 0, so Z=1)
            0x00        // NOP
        };

        vm.loadProgram(program, sizeof(program));
        vm.run(1000);

        GBMachine &machine = vm.getMachine();
        REQUIRE(machine.getA() == 0xBA);
        REQUIRE(machine.getZeroFlag() == true); // Bit 0 is clear, so Z=1
    }

    SECTION("Set and reset bits")
    {
        // Program: LD A,0x00; SET 2,A; SET 5,A; RES 2,A
        uint8_t program[] = {
            0x3E, 0x00, // LD A,0x00
            0xCB, 0xD7, // SET 2,A
            0xCB, 0xEF, // SET 5,A
            0xCB, 0x97, // RES 2,A
            0x00        // NOP
        };

        vm.loadProgram(program, sizeof(program));
        vm.run(1000);

        GBMachine &machine = vm.getMachine();
        REQUIRE(machine.getA() == 0x20); // Only bit 5 set
    }
}
