# Game Boy Emulator - CMake Build Guide

## Overview

This project uses CMake 3.15+ to build the Game Boy emulator and test suite. The build system is properly configured to:

- Build the main `gbemu` executable
- Build the `gbemu_tests` test suite
- Install binaries to standard locations
- Support both Debug and Release builds
- Generate proper output directories

## Quick Start

### Build

```bash
cd /path/to/project
mkdir -p build
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build .
```

### Run Emulator

```bash
./bin/gbemu game.gb -c 1000000 -v
```

### Run Tests

```bash
./bin/gbemu_tests
```

## Directory Structure

```
cpp/
├── CMakeLists.txt          # Root CMake configuration
├── src/
│   ├── CMakeLists.txt      # Source build configuration
│   ├── main.cpp            # Emulator executable entry point
│   └── gbz80/
│       ├── *.hpp/*.cpp     # Core emulator components
│       └── instructions/   # CPU instruction implementations
├── tests/
│   ├── CMakeLists.txt      # Test build configuration
│   ├── gbz80/
│   │   ├── test_cartridge.cpp
│   │   └── test_mbc.cpp
│   └── catch2/
│       ├── catch_amalgamated.hpp
│       └── catch_amalgamated.cpp
└── build/
    └── bin/
        ├── gbemu           # Main executable
        └── gbemu_tests     # Test executable
```

## CMake Build Options

### Standard Options

- `-DCMAKE_BUILD_TYPE=Release` - Build with optimizations
- `-DCMAKE_BUILD_TYPE=Debug` - Build with debug symbols
- `-DCMAKE_INSTALL_PREFIX=/usr/local` - Installation prefix

### Example Configurations

**Release Build (Optimized):**

```bash
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . --config Release
```

**Debug Build (With Symbols):**

```bash
cmake -DCMAKE_BUILD_TYPE=Debug ..
cmake --build . --config Debug
```

**Install to System:**

```bash
cmake --install . --prefix /usr/local
```

## Build Targets

### gbz80 (Static Library)

Core Game Boy emulation library containing:

- CPU and memory management
- Cartridge and ROM loading
- MBC0-5 banking support
- PPU (graphics) implementation
- APU (audio) implementation
- Instruction execution
- Video driver

### gbemu (Executable)

Main Game Boy emulator with CLI interface:

- ROM loading and validation
- Cycle-based execution
- Terminal video output
- Progress reporting

### gbemu_tests (Executable)

Comprehensive test suite with 25 test cases and 1067 assertions:

- Cartridge validation tests
- MBC banking tests (MBC0, MBC1, MBC3, MBC5)
- RTC functionality tests
- Integration tests

## Command-line Usage

### Emulator

```bash
./bin/gbemu <rom_file> [options]

Options:
  -c, --cycles <count>    Run for specified number of cycles (default: 1000000)
  -v, --video             Enable video output in terminal
  -h, --help              Display this help message

Examples:
  ./bin/gbemu game.gb
  ./bin/gbemu game.gb -c 10000000
  ./bin/gbemu game.gb -c 1000000 -v
```

### Test Suite

```bash
./bin/gbemu_tests [options]

Examples:
  ./bin/gbemu_tests
  ./bin/gbemu_tests -s    # Show successful tests
  ./bin/gbemu_tests -tc <testcase>  # Run specific test case
```

## Building from Different Directories

```bash
# Out-of-source build (recommended)
mkdir -p ~/build/gameboy
cd ~/build/gameboy
cmake /path/to/cpp
cmake --build .

# Clean build
rm -rf build
mkdir build
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build .
```

## Compiler Support

Requires C++20 capable compiler:

- GCC 10+
- Clang 10+
- MSVC 2019+

## Project Structure Details

### Core Components

- **Memory**: 64KB address space with memory mapping
- **CPU**: GBZ80 processor with instruction set
- **Cartridge**: ROM/RAM bank management (MBC0-5)
- **PPU**: Pixel Processing Unit for graphics
- **APU**: Audio Processing Unit
- **Timers**: Timer and counter management
- **Interrupts**: Interrupt handling system
- **VideoDriver**: Terminal-based display output

### Instruction Families

- ArithmeticInstructions: ADD, SUB, ADC, SBC, INC, DEC
- ControlFlowInstructions: JP, JR, CALL, RET, RETI, RST
- LoadInstructions: LD, LDH, PUSH, POP
- CBInstructions: RLC, RRC, RL, RR, SLA, SRA, SRL, SWAP, BIT, RES, SET

## Build Targets and Their Dependencies

```
gbemu (executable)
  └─ gbz80 (static library)
      ├─ Cartridge.cpp/hpp
      ├─ Memory.cpp/hpp
      ├─ Machine.cpp/hpp (CPU)
      ├─ VM.cpp/hpp
      ├─ GBPPU.cpp/hpp
      ├─ GBAPU.cpp/hpp
      ├─ GBTimer.cpp/hpp
      ├─ GBJoypad.cpp/hpp
      ├─ GBSerial.cpp/hpp
      ├─ RTC.cpp/hpp
      ├─ InstructionFactory.cpp
      ├─ Instructions/*
      └─ VideoDriver.cpp/hpp

gbemu_tests (executable)
  ├─ gbz80 (static library)
  ├─ test_cartridge.cpp
  ├─ test_mbc.cpp
  └─ catch2/catch_amalgamated.cpp
```

## Troubleshooting

### CMake Not Found

```bash
sudo apt-get install cmake  # Ubuntu/Debian
brew install cmake          # macOS
```

### C++ Compiler Not Found

```bash
sudo apt-get install build-essential  # Ubuntu/Debian
xcode-select --install                # macOS
```

### Out-of-date Build Files

```bash
rm -rf build
mkdir build
cd build
cmake ..
cmake --build .
```

### Missing Header Files

Ensure all header paths are correct:

```bash
cmake -DCMAKE_VERBOSE_MAKEFILE=ON ..
cmake --build .
```

## Testing the Build

After building, verify installation:

```bash
# Check binaries exist
ls -la build/bin/

# Run help
./build/bin/gbemu --help

# Run tests
./build/bin/gbemu_tests

# Test with ROM
./build/bin/gbemu test_rom.gb -c 10000
```

## Performance Notes

The Release build (-DCMAKE_BUILD_TYPE=Release) includes compiler optimizations:

- `-O3` optimization level
- No debug symbols
- Smaller binary size
- Better runtime performance

Debug build (-DCMAKE_BUILD_TYPE=Debug) includes:

- `-g` debug symbols
- `-O0` no optimization
- Larger binary size
- Better for debugging

## Additional Resources

- CMake Documentation: https://cmake.org/cmake/help/latest/
- C++ Standard Reference: https://en.cppreference.com/
- Game Boy Documentation: https://gbdev.io/

## Notes

- All paths are relative to the build directory
- The `gbz80` library is built as a static library (`.a` on Unix, `.lib` on Windows)
- Output binaries are placed in `build/bin/`
- The project uses standard C++20 features exclusively
- No external dependencies (uses standard library only)
