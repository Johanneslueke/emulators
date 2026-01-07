#pragma once
void printCatridgeType(GBZ80::Cartridge &cartridge);

void debug(GBZ80::DebugServer *debugServer, GBVM &vm, uint64_t &cyclesRun, uint64_t &instructionsExecuted, bool enableVideo, std::condition_variable &frameCV, int &retFlag);

void render(bool enableVideo, GBVM &vm, std::chrono::_V2::system_clock::time_point &lastFrameTime, const std::chrono::duration<double> &frameDuration, std::condition_variable &frameCV);

void reportProgress(uint64_t cyclesRun, GBVM &vm, uint64_t &lastReportCycle, const uint64_t reportInterval, uint64_t maxCycles, bool enableVideo, uint64_t instructionsExecuted);

void printStats(uint64_t cyclesRun, uint64_t instructionsExecuted, bool enableVideo, uint64_t frameCount);
