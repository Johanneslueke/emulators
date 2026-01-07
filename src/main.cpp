#include <iostream>
#include <fstream>
#include <cstring>
#include <thread>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <chrono>
#include "gbz80/Cartridge.hpp"
#include "gbz80/VM.hpp"
#include "gbz80/VideoDriver.hpp"
#include "gbz80/InputDriver.hpp"
#include "gbz80/NetworkManager.hpp"
#include "gbz80/AudioDriver.hpp"
#include "gbz80/DebugServer.hpp"
#include "main.h"

using namespace GBZ80;

void printUsage(const char *programName)
{
    std::cout << "Game Boy Emulator" << std::endl;
    std::cout << "Usage: " << programName << " <rom_file> [options]" << std::endl;
    std::cout << "\nOptions:" << std::endl;
    // std::cout << "  -c, --cycles <count>    Run for specified number of cycles (default: 1000000)" << std::endl;
    std::cout << "  -v, --video             Enable video output in terminal" << std::endl;
    std::cout << "  -d, --debug [port]      Enable debug server (default port: 9999)" << std::endl;
    std::cout << "  -h, --help              Display this help message" << std::endl;
    std::cout << "\nExample:" << std::endl;
    std::cout << "  " << programName << " game.gb -c 10000000 -v" << std::endl;
    std::cout << "  " << programName << " game.gb -v -d 8888" << std::endl;
}

int main(int argc, char *argv[])
{
    // Parse command line arguments
    const char *romPath = nullptr;
    uint64_t maxCycles = 1000000; // Default: 1 million cycles
    bool enableVideo = false;
    bool enableDebug = false;
    int debugPort = 9999;

    for (int i = 1; i < argc; ++i)
    {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0)
        {
            printUsage(argv[0]);
            return 0;
        }
        // else if ((strcmp(argv[i], "-c") == 0 || strcmp(argv[i], "--cycles") == 0) && i + 1 < argc)
        // {
        //     maxCycles = std::strtoul(argv[++i], nullptr, 10);
        // }
        else if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--video") == 0)
        {
            enableVideo = true;
        }
        else if (strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--debug") == 0)
        {
            enableDebug = true;
            if (i + 1 < argc && argv[i + 1][0] != '-')
            {
                debugPort = std::atoi(argv[++i]);
            }
        }
        else if (!romPath)
        {
            romPath = argv[i];
        }
    }

    if (!romPath)
    {
        std::cerr << "Error: No ROM file specified" << std::endl;
        printUsage(argv[0]);
        return 1;
    }

    // Load cartridge
    std::cout << "Loading cartridge: " << romPath << std::endl;

    Cartridge cartridge;
    if (!cartridge.loadROM(romPath))
    {
        std::cerr << "Error: Failed to load ROM file" << std::endl;
        return 1;
    }

    // Validate cartridge
    if (!cartridge.validate())
    {
        std::cerr << "Error: Cartridge validation failed" << std::endl;
        return 1;
    }

    // Print cartridge information

    printCatridgeType(cartridge);

    // Initialize VM
    std::cout << "\nInitializing Game Boy VM..." << std::endl;
    GBVM vm;
    vm.reset();

    // Load ROM into memory
    const auto &romData = cartridge.getROMData();

    vm.getMemory().loadROM(romData);
    std::cout << "ROM loaded into memory (" << romData.size() << " bytes)" << std::endl;

    // Initialize debug server if enabled
    DebugServer *debugServer = nullptr;
    if (enableDebug)
    {
        debugServer = new DebugServer(vm, debugPort);
        debugServer->start();
        std::cout << "Debug server enabled on port " << debugPort << std::endl;
        std::cout << "Connect with: telnet localhost " << debugPort << std::endl;
    }

    // Initialize network manager for video/input communication
    NetworkManager::Config netConfig = NetworkManager::loadFromEnvironment();
    NetworkManager networkManager(netConfig);
    
    if (netConfig.enabled)
    {
        std::cout << "Network manager enabled: " << netConfig.host << ":" << netConfig.port << std::endl;
    }

    // Initialize video driver if enabled (pass network manager for UDP output)
    VideoDriver videoDriver(&networkManager);
    if (enableVideo)
    {
        std::cout << "Video output enabled" << std::endl;
        VideoDriver::clearScreen();
    }

    // Initialize input driver for keyboard input (pass network manager for UDP input)
    InputDriver inputDriver(&networkManager);
    inputDriver.enableRawMode();
    std::cout << "Keyboard input enabled (WASD=directions, ZX=A/B, Enter=Start, Space=Select, ESC/Q=quit)" << std::endl;

    // Initialize audio driver (UDP mu-law streaming)
    AudioDriver audioDriver(&networkManager);
    // Match APU sample rate to audio driver config
    vm.getAPU().setSampleRate(audioDriver.config().sample_rate);
    std::cerr << "[Main] Audio driver config: enabled=" << audioDriver.config().enabled
              << " host=" << audioDriver.config().host << " port=" << audioDriver.config().port
              << " sr=" << audioDriver.config().sample_rate << std::endl;
    audioDriver.start();

    // Rendering thread variables
    std::atomic<bool> renderThreadRunning{false};
    std::atomic<bool> shouldExit{false};
    std::mutex frameMutex;
    std::condition_variable frameCV;
    std::thread renderThread;
    uint64_t frameCount = 0;

    // Input polling thread variables
    std::atomic<bool> inputThreadRunning{true};
    std::thread inputThread;

    // Audio collection thread variables
    std::atomic<bool> audioThreadRunning{true};
    std::thread audioThread;

    // Start input polling thread
    inputThread = std::thread([&]()
                              {
        std::cerr << "[Main] Input thread started" << std::endl;
        while (inputThreadRunning)
        {
            inputDriver.pollInput(vm.getJoypad());
            std::this_thread::sleep_for(std::chrono::milliseconds(1)); // Poll every 1ms
        } });

    // Start audio collection thread
    audioThread = std::thread([&]()
                              {
        std::cerr << "[Main] Audio thread started" << std::endl;
        while (audioThreadRunning)
        {
            std::vector<int16_t> audioBatch;
            vm.getAPU().collectSamples(audioBatch);
            if (!audioBatch.empty())
            {
                audioDriver.enqueueSamples(audioBatch.data(), audioBatch.size());
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10)); // Collect every 10ms
        } });

    // Start rendering thread if video is enabled
    if (enableVideo)
    {
        renderThreadRunning = true;
        renderThread = std::thread([&]()
                                   {
            while (renderThreadRunning)
            {
                std::unique_lock<std::mutex> lock(frameMutex);
                frameCV.wait(lock, [&]() { return !renderThreadRunning || vm.getPPU().isFrameReady(); });
                
                if (!renderThreadRunning)
                    break;

                if (vm.getPPU().isFrameReady())
                {
                    std::string frame = videoDriver.renderFrame(vm.getPPU());
                    std::cout << frame;
                    std::cout.flush();
                    vm.getPPU().clearFrameReady();
                    frameCount++;
                }
            } });
    }

    // Run emulation
    std::cout << "\nStarting emulation..." << std::endl;

    uint64_t cyclesRun = 0;
    uint64_t instructionsExecuted = 0;
    const uint64_t reportInterval = 100000; // Report progress every 100k cycles

    uint64_t lastReportCycle = 0;

    // Game Boy native refresh rate timing
    const double targetFPS = 120;                                              // hz
    const auto frameDuration = std::chrono::duration<double>(1.0 / targetFPS); // ~8.33ms per frame
    auto lastFrameTime = std::chrono::high_resolution_clock::now();

    while (true)
    {
        // Check for debugger control
        int retFlag;
        debug(debugServer, vm, cyclesRun, instructionsExecuted, enableVideo, frameCV, retFlag);
        if (retFlag == 3)
            continue;

        uint8_t cycles = vm.step();
        cyclesRun += cycles;
        instructionsExecuted++;

        render(enableVideo, vm, lastFrameTime, frameDuration, frameCV);

        reportProgress(cyclesRun, vm, lastReportCycle, reportInterval, maxCycles, enableVideo, instructionsExecuted);

        // Stop if CPU is halted (waiting for interrupt)
        if (cycles == 0)
        {
            std::cout << "CPU halted at cycle " << cyclesRun << std::endl;
            break;
        }
    }

    // Stop input thread
    if (inputThread.joinable())
    {
        inputThreadRunning = false;
        inputThread.join();
        inputDriver.disableRawMode();
    }

    // Stop audio collection thread
    if (audioThread.joinable())
    {
        audioThreadRunning = false;
        audioThread.join();
    }

    // Stop rendering thread
    if (enableVideo && renderThread.joinable())
    {
        renderThreadRunning = false;
        frameCV.notify_all();
        renderThread.join();
    }

    // Stop debug server
    if (debugServer)
    {
        debugServer->stop();
        delete debugServer;
        debugServer = nullptr;
    }

    // Stop audio driver
    audioDriver.stop();

    // Print final statistics
    printStats(cyclesRun, instructionsExecuted, enableVideo, frameCount);

    std::cout << "\nGame Boy Emulator terminated successfully" << std::endl;

    return 0;
}

void printStats(uint64_t cyclesRun, uint64_t instructionsExecuted, bool enableVideo, uint64_t frameCount)
{
    std::cout << "\nEmulation complete" << std::endl;
    std::cout << "Final Statistics:" << std::endl;
    std::cout << "  Total cycles: " << cyclesRun << std::endl;
    std::cout << "  Instructions executed: " << instructionsExecuted << std::endl;
    std::cout << "  Average cycles per instruction: " << (cyclesRun / static_cast<double>(instructionsExecuted)) << std::endl;

    if (enableVideo)
    {
        std::cout << "  Frames rendered: " << frameCount << std::endl;
    }
}

void reportProgress(uint64_t cyclesRun, GBVM &vm, uint64_t &lastReportCycle, const uint64_t reportInterval, uint64_t maxCycles, bool enableVideo, uint64_t instructionsExecuted)
{
    // Debug: Print progress every 100k cycles
    if (cyclesRun % 1000000 == 0)
    {
        std::cerr << "[EMU] " << cyclesRun << " cycles, PC=0x" << std::hex << vm.getPC() << std::dec << std::endl;
    }
    // Report progress periodically
    if (cyclesRun - lastReportCycle >= reportInterval)
    {
        double progressPercent = (cyclesRun / static_cast<double>(maxCycles)) * 100.0;
        if (!enableVideo)
        {
            std::cout << "Progress: " << cyclesRun << " cycles (" << progressPercent << "%), "
                      << instructionsExecuted << " instructions executed" << std::endl;
        }
        lastReportCycle = cyclesRun;
    }
}

void render(bool enableVideo, GBVM &vm, std::chrono::_V2::system_clock::time_point &lastFrameTime, const std::chrono::duration<double> &frameDuration, std::condition_variable &frameCV)
{
    // Notify rendering thread if frame is ready
    if (enableVideo && vm.getPPU().isFrameReady())
    {
        // Maintain proper Game Boy timing
        auto currentTime = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - lastFrameTime);

        // Sleep to maintain frame rate
        if (elapsed < frameDuration)
        {
            std::this_thread::sleep_for(frameDuration - elapsed);
        }

        lastFrameTime = std::chrono::high_resolution_clock::now();
        frameCV.notify_one();
    }
}

void debug(GBZ80::DebugServer *debugServer, GBVM &vm, uint64_t &cyclesRun, uint64_t &instructionsExecuted, bool enableVideo, std::condition_variable &frameCV, int &retFlag)
{
    retFlag = 1;
    if (debugServer)
    {
        // Check if we hit a breakpoint
        if (debugServer->hasBreakpoint(vm.getPC()))
        {
            debugServer->setSingleStep(true);
            std::cout << "\n[Debugger] Breakpoint hit at 0x" << std::hex << vm.getPC() << std::dec << std::endl;
        }

        // If single-stepping, wait for debugger to allow next step
        if (debugServer->isSingleStep())
        {
            // Wait a bit for debugger commands
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            if (!debugServer->isSingleStep())
            {
                // Continue was called, keep running
            }
            else
            {
                // Still in single-step mode, execute one instruction then notify
                uint8_t cycles = vm.step();
                cyclesRun += cycles;
                instructionsExecuted++;
                debugServer->stepComplete();

                // Handle frame notification
                if (enableVideo && vm.getPPU().isFrameReady())
                {
                    frameCV.notify_one();
                }
                {
                    retFlag = 3;
                    return;
                };
            }
        }
    }
}

void printCatridgeType(GBZ80::Cartridge &cartridge)
{
    std::cout << "\nCartridge Information:" << std::endl;
    std::cout << "  Title: " << cartridge.getTitle() << std::endl;
    std::cout << "  Type: " << (int)cartridge.getType() << " (";
    switch (cartridge.getType())
    {
    case CartridgeType::ROM_ONLY:
        std::cout << "ROM Only";
        break;
    case CartridgeType::ROM_MBC1:
    case CartridgeType::ROM_MBC1_RAM:
    case CartridgeType::ROM_MBC1_RAM_BATT:
        std::cout << "MBC1";
        break;
    case CartridgeType::ROM_MBC3:
    case CartridgeType::ROM_MBC3_RAM:
    case CartridgeType::ROM_MBC3_RAM_BATT:
    case CartridgeType::ROM_MBC3_TIMER_BATT:
    case CartridgeType::ROM_MBC3_TIMER_RAM_BATT:
        std::cout << "MBC3";
        break;
    case CartridgeType::ROM_MBC5:
    case CartridgeType::ROM_MBC5_RAM:
    case CartridgeType::ROM_MBC5_RAM_BATT:
    case CartridgeType::ROM_MBC5_RUMBLE:
    case CartridgeType::ROM_MBC5_RUMBLE_SRAM:
    case CartridgeType::ROM_MBC5_RUMBLE_SRAM_BATT:
        std::cout << "MBC5";
        break;
    default:
        std::cout << "Unknown";
        break;
    }

    std::cout << ")" << std::endl;
    std::cout << "  ROM Banks: " << cartridge.getROMBankCount() << std::endl;
    std::cout << "  RAM Banks: " << cartridge.getRAMBankCount() << std::endl;

    if (cartridge.hasRTC())
    {
        std::cout << "  Features: Real-Time Clock" << std::endl;
    }

    if (cartridge.hasRumble())
    {
        std::cout << "  Features: Rumble Motor" << std::endl;
    }
}
