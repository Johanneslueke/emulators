# PIMPL Pattern Implementation for Machine Class

## Overview

The Machine class now implements the **PIMPL (Pointer to Implementation)** idiom, also known as the "opaque pointer" pattern. This is a C++ technique for hiding implementation details and reducing compilation dependencies.

## Architecture

### Header File (vm.hpp)

- **MachineImpl**: Forward-declared implementation class
- **Machine**: Public interface class with:
  - `std::unique_ptr<MachineImpl> pImpl`: Pointer to implementation
  - Public interface methods for all operations
  - Reference members for backward compatibility (`pc`, `sp`, `registers`, `memory`, `storage`)
  - Template method declarations with explicit specializations

### Implementation File (Machine.cpp)

- **MachineImpl**: Complete definition with all data members:
  - `uint32_t pc`: Program counter
  - `uint32_t sp`: Stack pointer
  - `std::array<uint32_t, 32> registers`: Register file
  - `std::array<uint8_t, 64KB> memory`: Main memory
  - `std::array<uint8_t, 64KB> storage`: Storage space

## Benefits

### 1. **Compilation Firewall**

Changes to Machine's internal implementation don't require recompiling dependent code, only relinking.

### 2. **Binary Compatibility**

The Machine class size and layout remain stable across updates, maintaining ABI compatibility.

### 3. **Encapsulation**

Implementation details are completely hidden from header users.

### 4. **Reduced Header Dependencies**

The header only needs forward declarations, reducing compile times.

## Implementation Details

### Constructor

```cpp
Machine::Machine()
    : pImpl(std::make_unique<MachineImpl>()),
      pc(pImpl->pc),
      sp(pImpl->sp),
      registers(pImpl->registers),
      memory(pImpl->memory),
      storage(pImpl->storage)
{}
```

- Creates the implementation object
- Initializes reference members to point to implementation data
- Ensures zero-initialization of all data

### Copy Semantics

```cpp
Machine::Machine(const Machine& other)
    : pImpl(std::make_unique<MachineImpl>(*other.pImpl)),
      pc(pImpl->pc), ...
```

- Deep copy of implementation
- Properly rebound references

### Move Semantics

```cpp
Machine::Machine(Machine&& other) noexcept
    : pImpl(std::move(other.pImpl)),
      pc(pImpl->pc), ...
```

- Efficient transfer of ownership
- No data copying

### Template Specializations

Template methods are explicitly specialized for:

- `uint8_t` (byte access)
- `uint16_t` (halfword access)
- `uint32_t` (word access)

This ensures:

- Type safety at compile time
- Efficient memory operations
- Proper endianness handling

## Backward Compatibility

### Direct Field Access

The class maintains reference members that allow existing code to access fields directly:

```cpp
machine.pc = 0x1000;           // Still works
machine.registers[5] = 42;     // Still works
machine.memory[100] = 0xFF;    // Still works
```

### API Compatibility

All existing methods remain unchanged:

- `readRegister()` / `writeRegister()`
- `readMem<T>()` / `writeMem<T>()`
- `isMemoryAccessValid<T>()`

## Performance Considerations

### Minimal Overhead

- Single pointer indirection for data access
- Inline accessors minimize function call overhead
- Template specializations enable compiler optimizations

### Memory Layout

```
Machine object (stack):
  - pImpl: 8 bytes (pointer)
  - pc, sp, registers, memory, storage: 40 bytes (references)
  Total: ~48 bytes

MachineImpl (heap):
  - Actual data: ~128KB
```

### Cost-Benefit Analysis

**Costs:**

- One extra indirection per data access
- Heap allocation for implementation
- ~48 bytes overhead per Machine instance

**Benefits:**

- Faster compilation (no header dependencies)
- Better encapsulation
- ABI stability
- Easier testing and mocking

## Testing

All 403 tests pass successfully:

- ✅ Template utilities tests
- ✅ Edge case tests
- ✅ Instruction coverage tests
- ✅ Fetch-execute cycle tests
- ✅ Demo program execution

## Files Modified

1. **src/vm.hpp**: Machine class interface with PIMPL pattern
2. **src/Machine.cpp**: New file with Machine implementation
3. **Makefile**: Updated to include Machine.cpp in compilation

## Usage Example

```cpp
// Create a machine (heap allocation happens internally)
Machine machine;

// Access via methods (recommended)
machine.writeRegister(5, 42);
uint32_t val = machine.readRegister(5);

// Or via direct field access (legacy compatibility)
machine.pc = 0x1000;
machine.registers[10] = 100;

// Template-based memory access
machine.writeMem<uint32_t>(0x2000, 0xDEADBEEF);
uint32_t data = machine.readMem<uint32_t>(0x2000);
```

## Conclusion

The PIMPL pattern successfully:

- Hides implementation complexity
- Maintains full backward compatibility
- Passes all 403 test assertions
- Provides a clean, maintainable architecture
- Enables future optimizations without breaking ABI
