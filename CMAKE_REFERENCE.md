# CMake Recipes and Best Practices for GameBoyEmulator

This document contains reference implementations and best practices for the CMake build system.

## Modern CMake Best Practices Used

### 1. Using add_subdirectory for Modular Organization

Instead of having all sources in one CMakeLists.txt, we organize by subdirectory:

```cmake
add_subdirectory(src)
add_subdirectory(tests)
```

This keeps build logic modular and organized.

### 2. Using Libraries for Code Organization

The core emulation code is built as a static library:

```cmake
add_library(gbz80 STATIC
    gbz80/Cartridge.cpp
    gbz80/Memory.cpp
    ...
)
```

This approach allows:

- Reusable code between different executables
- Better organization of dependencies
- Clearer separation of concerns

### 3. Target-based Linking

Modern CMake uses `target_link_libraries` instead of global variables:

```cmake
target_link_libraries(gbemu PRIVATE gbz80)
```

Benefits:

- Clear dependencies
- Better encapsulation
- Easier to manage complex projects

### 4. Target Properties Instead of Global Settings

Instead of using global variables, we set properties per target:

```cmake
target_compile_options(gbz80 PRIVATE -Wall -Wextra)
```

### 5. Include Directory Management

Using `target_include_directories` ensures proper header discovery:

```cmake
target_include_directories(gbz80 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
```

## Build Configuration Details

### Multi-Configuration Generators

The build system supports both single-config (Unix Makefiles) and multi-config (Visual Studio) generators:

```bash
# Single-config (Unix)
cmake -DCMAKE_BUILD_TYPE=Release ..

# Multi-config (Visual Studio)
cmake -G "Visual Studio 16 2019" ..
cmake --build . --config Release
```

### Output Directory Structure

```cmake
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
```

All executables go to `build/bin/`, libraries to `build/lib/`.

### Compiler Flag Handling

Platform-specific compiler flags are applied correctly:

```cmake
if(MSVC)
    target_compile_options(gbz80 PRIVATE /W4)
else()
    target_compile_options(gbz80 PRIVATE -Wall -Wextra)
endif()
```

## Development Workflow

### Incremental Builds

CMake tracks which files need rebuilding:

```bash
cd build
cmake --build .
# Only changed files are recompiled
```

### Clean Build

```bash
rm -rf build
mkdir build
cd build
cmake ..
cmake --build .
```

### Installing Binaries

```bash
cmake --install . --prefix ~/.local
```

## Advanced CMake Features (Optional Future Enhancements)

These features can be added when the project grows:

### 1. Package Version Management

```cmake
cmake_minimum_required(VERSION 3.20)
project(GameBoyEmulator VERSION 1.0.0)
```

### 2. Config File Generation

For projects that expose a library interface:

```cmake
install(EXPORT GameBoyEmulatorTargets
    NAMESPACE GameBoyEmulator::
    DESTINATION lib/cmake/GameBoyEmulator
)
```

### 3. Feature Testing

```cmake
include(CheckCXXSourceCompiles)
check_cxx_source_compiles("
    #include <optional>
    int main() { std::optional<int> x; return 0; }
" HAS_OPTIONAL)
```

### 4. Conditional Compilation

```cmake
option(ENABLE_TESTS "Build test suite" ON)
if(ENABLE_TESTS)
    add_subdirectory(tests)
endif()
```

### 5. External Dependencies

When external libraries are needed:

```cmake
find_package(SomeLib REQUIRED)
target_link_libraries(gbemu PRIVATE SomeLib::SomeLib)
```

## Performance Optimization Tips

### 1. Parallel Builds

Enable parallel compilation:

```bash
cmake --build . --parallel 4
```

Or set default:

```cmake
set(CMAKE_BUILD_PARALLEL_LEVEL 4)
```

### 2. Link-Time Optimization

For Release builds:

```cmake
if(CMAKE_BUILD_TYPE STREQUAL Release)
    target_compile_options(gbz80 PRIVATE -flto)
    target_link_options(gbz80 PRIVATE -flto)
endif()
```

### 3. Precompiled Headers (Future)

```cmake
target_precompile_headers(gbz80 PRIVATE
    <array>
    <cstdint>
    <memory>
)
```

## Testing Integration

The build system integrates with CTest:

```bash
cd build
ctest                    # Run all tests
ctest -V                 # Verbose output
ctest -R CartridgeTests  # Run specific tests
```

## Troubleshooting CMake

### Verbose Build Output

```bash
cmake --build . --verbose
# or
make VERBOSE=1
```

### Cache Debugging

```bash
cmake -L ..  # List cache variables
cmake -LH .. # List with descriptions
```

### Dependency Debugging

```bash
cmake --build . --verbose -- VERBOSE=1
```

## Cross-Platform Considerations

### Windows (MSVC)

```bash
cmake -G "Visual Studio 16 2019" ..
cmake --build . --config Release
```

### macOS (Xcode)

```bash
cmake -G "Xcode" ..
cmake --build . --config Release
```

### Linux (Unix Makefiles)

```bash
cmake -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release ..
cmake --build .
```

## Compiler Warnings

The build enables strict compiler warnings:

**GCC/Clang:**

- `-Wall`: All common warnings
- `-Wextra`: Extra warnings
- `-Wpedantic`: Strict ISO C++ compliance

**MSVC:**

- `/W4`: Warning level 4 (highest)

These help catch bugs during development.

## Project Health

To check project health:

```bash
# Build with all warnings as errors
cmake -DCMAKE_CXX_FLAGS="-Wall -Wextra -Werror" ..
cmake --build .

# Run all tests with verbose output
ctest -V --output-on-failure

# Check code with static analysis (when available)
```

## Future CMake Enhancements

Potential improvements:

1. **Package configuration files** for library users
2. **FindGameBoyEmulator.cmake** for projects that depend on this
3. **CPack configuration** for binary distribution
4. **Sanitizer support** (-fsanitize flags)
5. **Code coverage** integration
6. **Documentation building** with Doxygen
7. **Continuous integration** helpers

## References

- [CMake Official Documentation](https://cmake.org/cmake/help/latest/)
- [Modern CMake Best Practices](https://cliutils.gitlab.io/modern-cmake/)
- [CPP Reference](https://en.cppreference.com/)
