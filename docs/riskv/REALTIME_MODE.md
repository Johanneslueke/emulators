# Real-Time Timer Mode (Experimental)

## Overview

The emulator now supports an **experimental real-time timer mode** that runs the timer in a separate thread using wall-clock time instead of instruction-based timing. This feature is controlled by the `ENABLE_REALTIME_TIMER` compile-time flag.

⚠️ **Warning**: This feature makes the emulator **non-deterministic** and should only be used for experimentation and learning about concurrency.

## Default Behavior (Deterministic)

By default, the timer advances based on instruction count:

- `TIME` increments by 1 for each executed instruction
- Completely deterministic and reproducible
- All 579 tests pass reliably

## Real-Time Mode (Non-Deterministic)

When enabled, the timer runs in a separate thread:

- `TIME` advances based on wall-clock time (1 MHz by default)
- Timer thread checks `MTIMECMP` and sets `MTIP` automatically
- Thread-safe CSR access using `std::mutex`
- Demonstrates C++ threading patterns

## Building

### Default mode (deterministic):

```bash
make test
```

### Real-time mode (experimental):

```bash
make demo-realtime
./demo_realtime_timer
```

## Architecture

### Threading Components

When `ENABLE_REALTIME_TIMER` is defined:

```cpp
// In Machine::Impl
std::atomic<bool> timer_running{false};   // Control flag
std::thread timer_thread;                 // Background thread
std::mutex csr_mutex;                     // Protects CSR access
uint64_t timer_frequency_hz{1000000};     // 1 MHz default
```

### Thread Safety

All CSR reads/writes are protected when timer is running:

```cpp
uint32_t Machine::readCSR(uint16_t addr) const {
#ifdef ENABLE_REALTIME_TIMER
    if (pImpl->timer_running) {
        std::lock_guard<std::mutex> lock(pImpl->csr_mutex);
        return pImpl->csr.read(addr);
    }
#endif
    return pImpl->csr.read(addr);
}
```

### Timer Thread

The timer thread:

1. Updates `TIME` based on elapsed wall-clock microseconds
2. Checks if `TIME >= MTIMECMP`
3. Sets `MTIP` in `MIP` register when condition met
4. Sleeps for 10μs between checks

## API

```cpp
// Start real-time timer at specified frequency (Hz)
machine.startRealtimeTimer(1000000);  // 1 MHz

// Check if timer is running
bool running = machine.isRealtimeTimerRunning();

// Stop timer (also called automatically in destructor)
machine.stopRealtimeTimer();
```

## Use Cases

### ✅ Good For:

- Learning C++ threading patterns (`std::thread`, `std::mutex`, `std::atomic`)
- Experimenting with concurrent peripherals
- Demonstrating real-time system behavior
- Testing interrupt timing edge cases

### ❌ Not Good For:

- Production emulation (non-deterministic)
- Automated testing (timing varies)
- Debugging (race conditions)
- Reproducible results

## Example Output

```
Starting real-time timer at 1 MHz...
Timer will fire in 2 seconds (MTIMECMP = 2,000,000)

Main thread continues while timer runs in background...
Time: 100109 μs
Time: 200175 μs
...
Time: 2001880 μs [TIMER INTERRUPT PENDING!]

Timer interrupt: FIRED ✓
```

## Implementation Notes

### Copy Semantics

- Timer thread is **not copied** during Machine copy/assignment
- Original timer is stopped before copy
- New machine starts with timer in stopped state

### Clean Shutdown

- Destructor automatically stops timer thread
- Ensures proper thread cleanup on exit
- Safe to destroy Machine while timer running

### Synchronization

- Mutex only locked when timer is actually running
- Default mode has zero threading overhead
- Atomic flag for lock-free timer state checks

## Performance Impact

### Default Mode (ENABLE_REALTIME_TIMER not defined):

- **Zero overhead** - no threading code compiled
- All threading includes/members completely absent
- Binary size unchanged

### Real-Time Mode (ENABLE_REALTIME_TIMER defined):

- Minimal overhead: mutex lock on every CSR access
- Timer thread wakes every 10μs to check condition
- ~0.01% CPU usage for timer thread

## Technical Details

### Precision

- Timer frequency: 1 MHz (1 microsecond resolution)
- Thread sleep: 10 μs per iteration
- Clock source: `std::chrono::steady_clock` (monotonic)

### Race Conditions

All CSR operations are protected by mutex when timer running, preventing:

- Torn reads of 64-bit TIME register
- Inconsistent MTIMECMP updates
- Race between TIME increment and MTIP check

## Future Enhancements

Potential additions (not implemented):

- Configurable timer frequency per machine
- Pausing/resuming timer
- Multiple concurrent timers
- Performance counters for thread metrics
- Event-based synchronization (condition variables)

## Conclusion

This feature demonstrates how to add optional threading to a deterministic emulator while preserving the default single-threaded behavior. It's an educational tool for learning about:

- C++ threading primitives
- Thread-safe design patterns
- Feature flags and conditional compilation
- Trade-offs between determinism and realism
