#ifdef ENABLE_REALTIME_TIMER

#include <iostream>
#include <thread>
#include <chrono>
#include "Machine.hpp"
#include "CSR.hpp"

int main()
{
    std::cout << "=== Real-Time Timer Demo (Threading Mode) ===" << std::endl;
    std::cout << "This demo shows a timer running in a separate thread" << std::endl;
    std::cout << "independently from instruction execution.\n"
              << std::endl;

    Machine machine;

    // Setup timer interrupt handler at 0x80000000
    machine.writeCSR(CSR::MTVEC, 0x80000000);

    // Enable machine timer interrupt
    machine.writeCSR(CSR::MIE, 1U << InterruptBit::MTIP);
    machine.writeCSR(CSR::MSTATUS, 0x08); // Enable MIE

    // Set timer to fire after 2 seconds (2,000,000 microseconds at 1 MHz)
    machine.writeCSR(CSR::MTIMECMP, 2000000);

    std::cout << "Starting real-time timer at 1 MHz..." << std::endl;
    std::cout << "Timer will fire in 2 seconds (MTIMECMP = 2,000,000)\n"
              << std::endl;

    // Start the real-time timer thread
    machine.startRealtimeTimer(1000000); // 1 MHz

    std::cout << "Main thread continues while timer runs in background..." << std::endl;

    // Monitor timer progress
    for (int i = 0; i < 25; ++i)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        uint64_t time = machine.getCSR().getTime();
        uint32_t mip = machine.readCSR(CSR::MIP);
        bool interrupt_pending = (mip & (1U << InterruptBit::MTIP)) != 0;

        std::cout << "Time: " << time << " μs";
        if (interrupt_pending)
        {
            std::cout << " [TIMER INTERRUPT PENDING!]";
        }
        std::cout << std::endl;

        if (interrupt_pending && i > 20)
        {
            break; // Stop after interrupt fires
        }
    }

    std::cout << "\n=== Results ===" << std::endl;
    uint64_t final_time = machine.getCSR().getTime();
    uint32_t final_mip = machine.readCSR(CSR::MIP);
    bool interrupt_fired = (final_mip & (1U << InterruptBit::MTIP)) != 0;

    std::cout << "Final time: " << final_time << " μs" << std::endl;
    std::cout << "Timer interrupt: " << (interrupt_fired ? "FIRED ✓" : "not fired") << std::endl;

    // Check for pending interrupt
    uint32_t cause;
    if (machine.hasPendingInterrupt(cause))
    {
        std::cout << "Interrupt ready to handle: 0x" << std::hex << cause << std::dec << std::endl;
    }

    // Stop timer thread
    std::cout << "\nStopping real-time timer..." << std::endl;
    machine.stopRealtimeTimer();

    std::cout << "\n=== Concurrency Demonstration ===" << std::endl;
    std::cout << "The timer ran in a separate thread using:" << std::endl;
    std::cout << "- std::thread for concurrent execution" << std::endl;
    std::cout << "- std::mutex for thread-safe CSR access" << std::endl;
    std::cout << "- std::atomic for timer control" << std::endl;
    std::cout << "- std::chrono for precise timing" << std::endl;
    std::cout << "\nThis demonstrates real-world concurrent programming" << std::endl;
    std::cout << "even though it makes the emulator non-deterministic!" << std::endl;

    return 0;
}

#else

#include <iostream>

int main()
{
    std::cout << "Real-time timer demo requires ENABLE_REALTIME_TIMER flag." << std::endl;
    std::cout << "Rebuild with: make CXXFLAGS+='-DENABLE_REALTIME_TIMER -pthread'" << std::endl;
    return 1;
}

#endif
