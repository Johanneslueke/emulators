# RISC-V Virtual Machine - Unit Tests

This directory contains unit tests for the RISC-V Virtual Machine implementation.

## Test Framework

We use [Catch2](https://github.com/catchorg/Catch2) v3 for unit testing.

## Installing Catch2

### Option 1: Using package manager (Ubuntu/Debian)

```bash
sudo apt-get install catch2
```

### Option 2: Header-only (manual)

```bash
# Download Catch2 header
mkdir -p catch2
cd catch2
wget https://github.com/catchorg/Catch2/releases/download/v3.5.0/catch_amalgamated.hpp
wget https://github.com/catchorg/Catch2/releases/download/v3.5.0/catch_amalgamated.cpp
```

## Building and Running Tests

### Compile tests

```bash
# From the cpp directory
g++ -std=c++17 -Wall -Wextra -I. -o tests/test_runner tests/test_main.cpp -lcatch2
```

### Or if using header-only Catch2:

```bash
g++ -std=c++17 -Wall -Wextra -I. -Itests/catch2 -o tests/test_runner tests/test_main.cpp tests/catch2/catch_amalgamated.cpp
```

### Run tests

```bash
./tests/test_runner
```

### Run specific test cases

```bash
./tests/test_runner "[RInstruction]"
./tests/test_runner "[ByteCodeParser]"
```

### Run with verbose output

```bash
./tests/test_runner -s  # Show successful tests
./tests/test_runner -d yes  # Show durations
```

## Test Coverage

The test suite covers:

- **Instruction Decoding Tests**
  - R-type instructions (ADD, SUB, etc.)
  - I-type instructions (ADDI, LOAD, etc.)
  - S-type instructions (STORE)
  - B-type instructions (BRANCH)
  - U-type instructions (LUI, AUIPC)
  - J-type instructions (JAL)
- **ByteCodeParser Tests**
  - Empty bytecode
  - Single instruction parsing
  - Multiple instruction parsing
  - Incomplete instructions
  - Unknown opcodes
  - Opcode routing
- **Virtual Machine Tests**
  - Empty execution
  - Single instruction execution
  - Multiple instruction execution
- **Type Safety Tests**
  - std::variant type checking
  - std::visit pattern
  - Type extraction
- **Edge Cases**
  - Maximum register values
  - Sign extension
  - Boundary conditions
  - Incomplete bytecode

## Adding New Tests

To add new tests, add a new `TEST_CASE` block in `test_main.cpp`:

```cpp
TEST_CASE("Your test description", "[YourTag]") {
    SECTION("Specific test case") {
        // Arrange
        YourClass obj;

        // Act
        auto result = obj.method();

        // Assert
        REQUIRE(result == expected_value);
    }
}
```
