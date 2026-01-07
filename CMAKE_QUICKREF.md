# Quick CMake Reference Card

## Basic Build

```bash
# Create build directory
mkdir -p build
cd build

# Configure (Release)
cmake -DCMAKE_BUILD_TYPE=Release ..

# Build
cmake --build .

# Result: Binaries in build/bin/
```

## Common Tasks

| Task | Command |
|------|---------|
| **Clean build** | `rm -rf build && mkdir build && cd build && cmake .. && cmake --build .` |
| **Build Debug** | `cmake -DCMAKE_BUILD_TYPE=Debug ..` |
| **Parallel build** | `cmake --build . --parallel 4` |
| **Verbose output** | `cmake --build . --verbose` |
| **Run emulator** | `./build/bin/gbemu game.gb -c 1000000 -v` |
| **Run tests** | `./build/bin/gbemu_tests` |
| **Run specific test** | `./build/bin/gbemu_tests -tc "test_name"` |
| **Install** | `cmake --install . --prefix ~/.local` |
| **CMake help** | `cmake --help-property-list` |

## Build Types

```bash
# Release (Optimized, fast, ~340KB binary)
cmake -DCMAKE_BUILD_TYPE=Release ..

# Debug (With symbols, slow, larger binary)
cmake -DCMAKE_BUILD_TYPE=Debug ..

# MinSizeRel (Optimized for size)
cmake -DCMAKE_BUILD_TYPE=MinSizeRel ..

# RelWithDebInfo (Optimized with debug symbols)
cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo ..
```

## Platform-Specific

```bash
# Linux/Unix
cmake -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release ..
cmake --build .

# macOS
cmake -G "Xcode" -DCMAKE_BUILD_TYPE=Release ..
cmake --build . --config Release

# Windows (Visual Studio)
cmake -G "Visual Studio 16 2019" ..
cmake --build . --config Release
```

## Testing

```bash
# Run all tests
ctest

# Run with verbose output
ctest -V

# Run specific test
ctest -R CartridgeTests

# Run with output on failure
ctest --output-on-failure
```

## Troubleshooting

```bash
# Clear CMake cache
rm -rf build

# See CMake variables
cmake -L ..

# See all cache variables with descriptions
cmake -LH ..

# Verbose build output
cmake --build . --verbose
```

## Project Structure

```
cpp/
├── CMakeLists.txt              ← Root configuration
├── src/
│   ├── CMakeLists.txt
│   ├── main.cpp
│   └── gbz80/*.cpp/hpp
├── tests/
│   ├── CMakeLists.txt
│   ├── gbz80/*.cpp
│   └── catch2/*.cpp/hpp
└── build/
    ├── bin/
    │   ├── gbemu              ← Main executable
    │   └── gbemu_tests        ← Test executable
    └── lib/
        └── libgbz80.a         ← Core library
```

## Useful CMake Variables

```cmake
CMAKE_BUILD_TYPE          # Debug, Release, MinSizeRel, RelWithDebInfo
CMAKE_CXX_COMPILER        # C++ compiler to use
CMAKE_CXX_FLAGS           # Global C++ flags
CMAKE_INSTALL_PREFIX      # Installation root directory
CMAKE_VERBOSE_MAKEFILE    # Show full commands during build
```

## Common Errors & Solutions

**CMake not found:**
```bash
sudo apt-get install cmake    # Ubuntu/Debian
brew install cmake            # macOS
choco install cmake           # Windows (with Chocolatey)
```

**C++ compiler not found:**
```bash
sudo apt-get install build-essential  # Ubuntu/Debian
xcode-select --install                # macOS (Xcode)
# Windows: Use Visual Studio installer
```

**"CMake is not in PATH":**
```bash
# Add to PATH or use full path
/usr/bin/cmake --version
```

**Build fails with C++20 errors:**
```bash
# Verify compiler supports C++20
g++ --version              # Need GCC 10+
clang --version            # Need Clang 10+
```

## Environment Variables

```bash
# Use custom C++ compiler
CC=/usr/bin/gcc-11 CXX=/usr/bin/g++-11 cmake ..

# Use specific compiler flags
CXXFLAGS="-march=native -O3" cmake ..

# Parallel build jobs
export CMAKE_BUILD_PARALLEL_LEVEL=8
cmake --build .
```

## Installation

```bash
# Install to system location
sudo cmake --install . --prefix /usr/local

# Install to user home
cmake --install . --prefix ~/.local

# After installation, binaries at:
# /usr/local/bin/gbemu
# /usr/local/bin/gbemu_tests
```

## Example Full Workflow

```bash
# Clone/navigate to project
cd ~/projects/gameboy-emulator/cpp

# Create clean build
rm -rf build
mkdir build
cd build

# Configure for Release
cmake -DCMAKE_BUILD_TYPE=Release ..

# Build
cmake --build .

# Run tests
./bin/gbemu_tests

# Run emulator
./bin/gbemu ../test_rom.gb -c 100000 -v

# Optional: Install
cmake --install . --prefix ~/.local
```

## Development Workflow

```bash
# Setup once
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Debug ..

# After code changes
cmake --build .           # Incremental rebuild
./bin/gbemu_tests         # Run tests
ctest -V                  # Or use ctest

# When done
cd ..
rm -rf build              # Clean up
```

## Performance Tips

```bash
# Parallel compilation
cmake --build . --parallel $(nproc)

# Precompiled headers (when supported)
cmake -DCMAKE_PRECOMPILE_HEADERS=ON ..

# Link-time optimization
cmake -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=ON ..
```

## Further Help

```bash
# CMake help
cmake --help
cmake --help-command add_executable
cmake --help-variable CMAKE_BUILD_TYPE

# Project-specific docs
cat CMAKE_BUILD_GUIDE.md
cat CMAKE_REFERENCE.md
```

---
**Note:** All commands assume you're in the project root directory or build/ subdirectory.
