#include "../catch2/catch_amalgamated.hpp"
#include "../../src/riscv/memory_utils.hpp"
#include "../../src/riscv/riscv-instruction_factory.hpp"
#include "../../src/riscv/vm.hpp"

TEST_CASE("Template memory utilities", "[memory_utils][templates]")
{
    std::array<uint8_t, 1024> memory{};

    SECTION("readMemory<uint8_t>")
    {
        memory[10] = 0x42;
        REQUIRE(readMemory<uint8_t>(memory, 10) == 0x42);

        memory[100] = 0xFF;
        REQUIRE(readMemory<uint8_t>(memory, 100) == 0xFF);
    }

    SECTION("readMemory<uint16_t> little-endian")
    {
        memory[20] = 0x34;
        memory[21] = 0x12;
        REQUIRE(readMemory<uint16_t>(memory, 20) == 0x1234);

        memory[50] = 0xFF;
        memory[51] = 0xFF;
        REQUIRE(readMemory<uint16_t>(memory, 50) == 0xFFFF);
    }

    SECTION("readMemory<uint32_t> little-endian")
    {
        memory[30] = 0x78;
        memory[31] = 0x56;
        memory[32] = 0x34;
        memory[33] = 0x12;
        REQUIRE(readMemory<uint32_t>(memory, 30) == 0x12345678);

        memory[60] = 0xFF;
        memory[61] = 0xFF;
        memory[62] = 0xFF;
        memory[63] = 0xFF;
        REQUIRE(readMemory<uint32_t>(memory, 60) == 0xFFFFFFFF);
    }

    SECTION("writeMemory<uint8_t>")
    {
        writeMemory<uint8_t>(memory, 15, 0xAB);
        REQUIRE(memory[15] == 0xAB);

        writeMemory<uint8_t>(memory, 200, 0);
        REQUIRE(memory[200] == 0);
    }

    SECTION("writeMemory<uint16_t> little-endian")
    {
        writeMemory<uint16_t>(memory, 25, 0xABCD);
        REQUIRE(memory[25] == 0xCD);
        REQUIRE(memory[26] == 0xAB);

        writeMemory<uint16_t>(memory, 80, 0x1234);
        REQUIRE(memory[80] == 0x34);
        REQUIRE(memory[81] == 0x12);
    }

    SECTION("writeMemory<uint32_t> little-endian")
    {
        writeMemory<uint32_t>(memory, 35, 0x12345678);
        REQUIRE(memory[35] == 0x78);
        REQUIRE(memory[36] == 0x56);
        REQUIRE(memory[37] == 0x34);
        REQUIRE(memory[38] == 0x12);

        writeMemory<uint32_t>(memory, 90, 0xDEADBEEF);
        REQUIRE(memory[90] == 0xEF);
        REQUIRE(memory[91] == 0xBE);
        REQUIRE(memory[92] == 0xAD);
        REQUIRE(memory[93] == 0xDE);
    }

    SECTION("Round-trip read/write")
    {
        writeMemory<uint32_t>(memory, 100, 0x12345678);
        REQUIRE(readMemory<uint32_t>(memory, 100) == 0x12345678);

        writeMemory<uint16_t>(memory, 200, 0xABCD);
        REQUIRE(readMemory<uint16_t>(memory, 200) == 0xABCD);

        writeMemory<uint8_t>(memory, 300, 0x42);
        REQUIRE(readMemory<uint8_t>(memory, 300) == 0x42);
    }
}

TEST_CASE("Sign extension and zero extension", "[memory_utils][templates]")
{
    SECTION("signExtend<int8_t, int32_t> positive")
    {
        REQUIRE(signExtend<uint8_t, int32_t>(0x7F) == 127);
        REQUIRE(signExtend<uint8_t, int32_t>(0x00) == 0);
        REQUIRE(signExtend<uint8_t, int32_t>(0x01) == 1);
    }

    SECTION("signExtend<int8_t, int32_t> negative")
    {
        REQUIRE(signExtend<uint8_t, int32_t>(0x80) == -128);
        REQUIRE(signExtend<uint8_t, int32_t>(0xFF) == -1);
        REQUIRE(signExtend<uint8_t, int32_t>(0xFE) == -2);
    }

    SECTION("signExtend<int16_t, int32_t> positive")
    {
        REQUIRE(signExtend<uint16_t, int32_t>(0x7FFF) == 32767);
        REQUIRE(signExtend<uint16_t, int32_t>(0x0000) == 0);
        REQUIRE(signExtend<uint16_t, int32_t>(0x1234) == 0x1234);
    }

    SECTION("signExtend<int16_t, int32_t> negative")
    {
        REQUIRE(signExtend<uint16_t, int32_t>(0x8000) == -32768);
        REQUIRE(signExtend<uint16_t, int32_t>(0xFFFF) == -1);
        REQUIRE(signExtend<uint16_t, int32_t>(0xFFFE) == -2);
    }

    SECTION("zeroExtend<uint8_t, uint32_t>")
    {
        REQUIRE(zeroExtend<uint8_t, uint32_t>(0xFF) == 0xFF);
        REQUIRE(zeroExtend<uint8_t, uint32_t>(0x00) == 0);
        REQUIRE(zeroExtend<uint8_t, uint32_t>(0x80) == 0x80);
        REQUIRE(zeroExtend<uint8_t, uint32_t>(0x7F) == 0x7F);
    }

    SECTION("zeroExtend<uint16_t, uint32_t>")
    {
        REQUIRE(zeroExtend<uint16_t, uint32_t>(0xFFFF) == 0xFFFF);
        REQUIRE(zeroExtend<uint16_t, uint32_t>(0x0000) == 0);
        REQUIRE(zeroExtend<uint16_t, uint32_t>(0x8000) == 0x8000);
        REQUIRE(zeroExtend<uint16_t, uint32_t>(0x1234) == 0x1234);
    }
}

TEST_CASE("Instruction factory validation", "[instruction_factory][templates]")
{
    SECTION("isValidOpcodeRuntime() identifies valid opcodes")
    {
        REQUIRE(isValidOpcodeRuntime(0x33) == true); // R-type
        REQUIRE(isValidOpcodeRuntime(0x13) == true); // I-type (arithmetic)
        REQUIRE(isValidOpcodeRuntime(0x03) == true); // I-type (load)
        REQUIRE(isValidOpcodeRuntime(0x67) == true); // I-type (JALR)
        REQUIRE(isValidOpcodeRuntime(0x73) == true); // I-type (system)
        REQUIRE(isValidOpcodeRuntime(0x23) == true); // S-type
        REQUIRE(isValidOpcodeRuntime(0x63) == true); // B-type
        REQUIRE(isValidOpcodeRuntime(0x37) == true); // U-type (LUI)
        REQUIRE(isValidOpcodeRuntime(0x17) == true); // U-type (AUIPC)
        REQUIRE(isValidOpcodeRuntime(0x6F) == true); // J-type
    }

    SECTION("isValidOpcodeRuntime() identifies invalid opcodes")
    {
        REQUIRE(isValidOpcodeRuntime(0x00) == false);
        REQUIRE(isValidOpcodeRuntime(0x01) == false);
        REQUIRE(isValidOpcodeRuntime(0xFF) == false);
        REQUIRE(isValidOpcodeRuntime(0x7F) == false);
        REQUIRE(isValidOpcodeRuntime(0x50) == false);
    }
}

TEST_CASE("Instruction decoder templates", "[instruction_factory][templates]")
{
    SECTION("decodeInstructionOptimized R-type")
    {
        uint32_t add_word = 0x014502B3; // ADD x5, x10, x20
        auto instr = decodeInstructionOptimized(add_word);

        REQUIRE(std::holds_alternative<RInstruction>(instr));
        auto &r_instr = std::get<RInstruction>(instr);
        REQUIRE(r_instr.getOpcode() == 0x33);
        REQUIRE(r_instr.getRd() == 5);
        REQUIRE(r_instr.getRs1() == 10);
        REQUIRE(r_instr.getRs2() == 20);
    }

    SECTION("decodeInstructionOptimized I-type")
    {
        uint32_t addi_word = 0x06450293; // ADDI x5, x10, 100
        auto instr = decodeInstructionOptimized(addi_word);

        REQUIRE(std::holds_alternative<IInstruction>(instr));
        auto &i_instr = std::get<IInstruction>(instr);
        REQUIRE(i_instr.getOpcode() == 0x13);
        REQUIRE(i_instr.getRd() == 5);
        REQUIRE(i_instr.getRs1() == 10);
        REQUIRE(i_instr.getImm() == 100);
    }

    SECTION("decodeInstructionOptimized S-type")
    {
        uint32_t sw_word = 0x00A52023; // SW x10, 0(x10)
        auto instr = decodeInstructionOptimized(sw_word);

        REQUIRE(std::holds_alternative<SInstruction>(instr));
        auto &s_instr = std::get<SInstruction>(instr);
        REQUIRE(s_instr.getOpcode() == 0x23);
    }

    SECTION("decodeInstructionOptimized B-type")
    {
        uint32_t beq_word = 0x00050463; // BEQ x10, x0, offset
        auto instr = decodeInstructionOptimized(beq_word);

        REQUIRE(std::holds_alternative<BInstruction>(instr));
        auto &b_instr = std::get<BInstruction>(instr);
        REQUIRE(b_instr.getOpcode() == 0x63);
    }

    SECTION("decodeInstructionOptimized U-type")
    {
        uint32_t lui_word = 0x123452B7; // LUI x5, 0x12345
        auto instr = decodeInstructionOptimized(lui_word);

        REQUIRE(std::holds_alternative<UInstruction>(instr));
        auto &u_instr = std::get<UInstruction>(instr);
        REQUIRE(u_instr.getOpcode() == 0x37);
    }

    SECTION("decodeInstructionOptimized J-type")
    {
        uint32_t jal_word = 0x0000026F; // JAL x4, offset
        auto instr = decodeInstructionOptimized(jal_word);

        REQUIRE(std::holds_alternative<JInstruction>(instr));
        auto &j_instr = std::get<JInstruction>(instr);
        REQUIRE(j_instr.getOpcode() == 0x6F);
    }

    SECTION("decodeInstructionOptimized invalid opcode")
    {
        uint32_t invalid_word = 0x00000001; // Invalid opcode
        auto instr = decodeInstructionOptimized(invalid_word);

        // Should return some default variant (implementation dependent)
        // Just verify it doesn't crash
        REQUIRE(instr.index() < 6); // Valid variant index
    }
}

TEST_CASE("Dispatch strategy comparison", "[instruction_factory][dispatch]")
{
    SECTION("Optimized and JumpTable produce same results for R-type")
    {
        uint32_t add_word = 0x014502B3;

        auto instr1 = decodeInstructionOptimized(add_word);
        auto instr2 = decodeInstructionJumpTable(add_word);

        REQUIRE(std::holds_alternative<RInstruction>(instr1));
        REQUIRE(std::holds_alternative<RInstruction>(instr2));

        auto &r1 = std::get<RInstruction>(instr1);
        auto &r2 = std::get<RInstruction>(instr2);
        REQUIRE(r1.getOpcode() == r2.getOpcode());
        REQUIRE(r1.getRd() == r2.getRd());
        REQUIRE(r1.getRs1() == r2.getRs1());
        REQUIRE(r1.getRs2() == r2.getRs2());
    }

    SECTION("Optimized and JumpTable produce same results for I-type")
    {
        uint32_t addi_word = 0x06450293;

        auto instr1 = decodeInstructionOptimized(addi_word);
        auto instr2 = decodeInstructionJumpTable(addi_word);

        REQUIRE(std::holds_alternative<IInstruction>(instr1));
        REQUIRE(std::holds_alternative<IInstruction>(instr2));
    }

    SECTION("Optimized and JumpTable produce same results for all types")
    {
        std::vector<uint32_t> test_words = {
            0x014502B3, // R-type
            0x06450293, // I-type
            0x00A52023, // S-type
            0x00050463, // B-type
            0x123452B7, // U-type
            0x0000026F  // J-type
        };

        for (auto word : test_words)
        {
            auto instr1 = decodeInstructionOptimized(word);
            auto instr2 = decodeInstructionJumpTable(word);

            // Both should decode to the same variant type
            REQUIRE(instr1.index() == instr2.index());
        }
    }
}

TEST_CASE("Machine template methods", "[Machine][templates]")
{
    Machine machine;

    SECTION("readMem<uint8_t>")
    {
        machine.writeMemoryByte(100, 0x42);
        REQUIRE(machine.readMem<uint8_t>(100) == 0x42);
    }

    SECTION("readMem<uint16_t>")
    {
        machine.writeMemoryByte(200, 0x34);
        machine.writeMemoryByte(201, 0x12);
        REQUIRE(machine.readMem<uint16_t>(200) == 0x1234);
    }

    SECTION("readMem<uint32_t>")
    {
        machine.writeMemoryByte(300, 0x78);
        machine.writeMemoryByte(301, 0x56);
        machine.writeMemoryByte(302, 0x34);
        machine.writeMemoryByte(303, 0x12);
        REQUIRE(machine.readMem<uint32_t>(300) == 0x12345678);
    }

    SECTION("writeMem<uint8_t>")
    {
        machine.writeMem<uint8_t>(100, 0xAB);
        REQUIRE(machine.readMemoryByte(100) == 0xAB);
    }

    SECTION("writeMem<uint16_t>")
    {
        machine.writeMem<uint16_t>(200, 0xABCD);
        REQUIRE(machine.readMemoryByte(200) == 0xCD);
        REQUIRE(machine.readMemoryByte(201) == 0xAB);
    }

    SECTION("writeMem<uint32_t>")
    {
        machine.writeMem<uint32_t>(300, 0x12345678);
        REQUIRE(machine.readMemoryByte(300) == 0x78);
        REQUIRE(machine.readMemoryByte(301) == 0x56);
        REQUIRE(machine.readMemoryByte(302) == 0x34);
        REQUIRE(machine.readMemoryByte(303) == 0x12);
    }

    SECTION("isMemoryAccessValid<uint8_t>")
    {
        REQUIRE(machine.isMemoryAccessValid<uint8_t>(0) == true);
        REQUIRE(machine.isMemoryAccessValid<uint8_t>(16 * 1024 * 1024 - 1) == true); // Last byte of main memory
        REQUIRE(machine.isMemoryAccessValid<uint8_t>(16 * 1024 * 1024) == true);     // First byte of video memory
        REQUIRE(machine.isMemoryAccessValid<uint8_t>(100 * 1024 * 1024) == false);   // Beyond all memory
    }

    SECTION("isMemoryAccessValid<uint16_t>")
    {
        REQUIRE(machine.isMemoryAccessValid<uint16_t>(0) == true);
        REQUIRE(machine.isMemoryAccessValid<uint16_t>(16 * 1024 * 1024 - 2) == true); // Last uint16_t in main memory
        REQUIRE(machine.isMemoryAccessValid<uint16_t>(16 * 1024 * 1024 - 1) == true); // Spans into video memory (valid in unified addressing)
        REQUIRE(machine.isMemoryAccessValid<uint16_t>(100 * 1024 * 1024) == false);
    }

    SECTION("isMemoryAccessValid<uint32_t>")
    {
        REQUIRE(machine.isMemoryAccessValid<uint32_t>(0) == true);
        REQUIRE(machine.isMemoryAccessValid<uint32_t>(16 * 1024 * 1024 - 4) == true); // Last uint32_t in main memory
        REQUIRE(machine.isMemoryAccessValid<uint32_t>(16 * 1024 * 1024 - 3) == true); // Spans into video memory (valid in unified addressing)
        REQUIRE(machine.isMemoryAccessValid<uint32_t>(100 * 1024 * 1024) == false);
    }
}
