#pragma once

#include "VM.hpp"
#include <atomic>
#include <string>
#include <thread>
#include <vector>
#include <set>

namespace GBZ80
{

    class DebugServer
    {
    public:
        DebugServer(GBVM &vm, int port = 9999);
        ~DebugServer();

        // Start/stop the debug server
        void start();
        void stop();
        bool isRunning() const { return running_; }

        // Breakpoint management
        void addBreakpoint(uint16_t address);
        void removeBreakpoint(uint16_t address);
        bool hasBreakpoint(uint16_t address) const;

        // Step control
        void setSingleStep(bool enabled) { single_step_ = enabled; }
        bool isSingleStep() const { return single_step_; }
        void stepComplete();

    private:
        void serverThread();
        void handleClient(int client_socket);
        std::string processCommand(const std::string &command);

        // Command handlers
        std::string cmdHelp();
        std::string cmdRegisters();
        std::string cmdMemory(const std::vector<std::string> &args);
        std::string cmdVRAMPeek(const std::vector<std::string> &args);
        std::string cmdStep();
        std::string cmdContinue();
        std::string cmdBreak(const std::vector<std::string> &args);
        std::string cmdList();
        std::string cmdDisassemble(const std::vector<std::string> &args);
        std::string cmdStatus();
        std::string cmdButton(const std::vector<std::string> &args);

        GBVM &vm_;
        int port_;
        std::atomic<bool> running_;
        std::atomic<bool> single_step_;
        std::atomic<bool> step_ready_;
        std::thread server_thread_;
        int server_socket_;

        std::set<uint16_t> breakpoints_;
        mutable std::mutex breakpoints_mutex_;
    };

} // namespace GBZ80
