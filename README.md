# Virtual Machine C++ Project

A simple C++ project using CMake and Conan package manager.

## Prerequisites

- CMake 3.15 or higher
- C++ compiler (g++, clang++, or MSVC)
- Conan 2.x (install with: `pip install conan`)

## Building

### First-time setup with Conan:

```bash
# Install dependencies (if you add any to conanfile.txt)
conan install . --output-folder=build --build=missing

# Configure
cmake --preset conan-release

# Build
cmake --build --preset conan-release
```

### Without Conan (simple build):

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

## Running

```bash
./build/bin/VirtualMachine
```

## Adding Dependencies

Edit `conanfile.txt` and add packages under `[requires]`, then rebuild.

## Testing

### Running Tests

```bash
# Run all tests
make test

# Run with verbose output
make test-verbose

# Run specific test categories
make test-instruction  # Instruction decoding tests
make test-parser       # Parser tests
make test-vm          # VM execution tests
```

### Test Framework

Uses Catch2 v3 for unit testing. See [tests/README.md](tests/README.md) for more details.

### Test Coverage

- **88 assertions** across **11 test cases**
- Instruction decoding (R, I, S, B, U, J types)
- ByteCodeParser functionality
- Virtual Machine execution
- Type safety with std::variant
- Edge cases and boundary conditions

## Project Structure

```
cpp/
├── src/
│   └── main.cpp           # Main VM implementation
├── tests/
│   ├── test_main.cpp      # Unit tests
│   ├── catch2/            # Catch2 test framework
│   └── README.md          # Testing documentation
├── CMakeLists.txt         # CMake build configuration
├── Makefile              # Build automation
├── conanfile.txt         # Package dependencies
└── README.md             # This file
```
