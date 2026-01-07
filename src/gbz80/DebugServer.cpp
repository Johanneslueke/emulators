#include "DebugServer.hpp"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <algorithm>

namespace GBZ80
{

    DebugServer::DebugServer(GBVM &vm, int port)
        : vm_(vm), port_(port), running_(false), single_step_(false),
          step_ready_(false), server_socket_(-1)
    {
    }

    DebugServer::~DebugServer()
    {
        stop();
    }

    void DebugServer::start()
    {
        if (running_)
            return;

        running_ = true;
        server_thread_ = std::thread(&DebugServer::serverThread, this);
    }

    void DebugServer::stop()
    {
        if (!running_)
            return;

        running_ = false;

        if (server_socket_ >= 0)
        {
            close(server_socket_);
            server_socket_ = -1;
        }

        if (server_thread_.joinable())
        {
            server_thread_.join();
        }
    }

    void DebugServer::addBreakpoint(uint16_t address)
    {
        std::lock_guard<std::mutex> lock(breakpoints_mutex_);
        breakpoints_.insert(address);
    }

    void DebugServer::removeBreakpoint(uint16_t address)
    {
        std::lock_guard<std::mutex> lock(breakpoints_mutex_);
        breakpoints_.erase(address);
    }

    bool DebugServer::hasBreakpoint(uint16_t address) const
    {
        std::lock_guard<std::mutex> lock(breakpoints_mutex_);
        return breakpoints_.find(address) != breakpoints_.end();
    }

    void DebugServer::stepComplete()
    {
        step_ready_ = true;
    }

    void DebugServer::serverThread()
    {
        // Create socket
        server_socket_ = socket(AF_INET, SOCK_STREAM, 0);
        if (server_socket_ < 0)
        {
            std::cerr << "[DebugServer] Failed to create socket" << std::endl;
            running_ = false;
            return;
        }

        // Set socket options to reuse address
        int opt = 1;
        setsockopt(server_socket_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

        // Bind to port
        struct sockaddr_in server_addr;
        memset(&server_addr, 0, sizeof(server_addr));
        server_addr.sin_family = AF_INET;
        server_addr.sin_addr.s_addr = INADDR_ANY;
        server_addr.sin_port = htons(port_);

        if (bind(server_socket_, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
        {
            std::cerr << "[DebugServer] Failed to bind to port " << port_ << std::endl;
            close(server_socket_);
            server_socket_ = -1;
            running_ = false;
            return;
        }

        // Listen for connections
        if (listen(server_socket_, 1) < 0)
        {
            std::cerr << "[DebugServer] Failed to listen on socket" << std::endl;
            close(server_socket_);
            server_socket_ = -1;
            running_ = false;
            return;
        }

        std::cout << "[DebugServer] Listening on port " << port_ << std::endl;

        // Accept connections
        while (running_)
        {
            struct sockaddr_in client_addr;
            socklen_t client_len = sizeof(client_addr);

            int client_socket = accept(server_socket_, (struct sockaddr *)&client_addr, &client_len);
            if (client_socket < 0)
            {
                if (running_)
                {
                    std::cerr << "[DebugServer] Failed to accept connection" << std::endl;
                }
                continue;
            }

            // Enable TCP keepalive to prevent connection timeout
            int keepalive = 1;
            setsockopt(client_socket, SOL_SOCKET, SO_KEEPALIVE, &keepalive, sizeof(keepalive));

            // Set keepalive parameters (start after 60s idle, probe every 10s, 5 probes before timeout)
            int keepidle = 60;  // Start keepalive after 60 seconds of inactivity
            int keepintvl = 10; // Send keepalive probe every 10 seconds
            int keepcnt = 5;    // Close connection after 5 failed probes
            setsockopt(client_socket, IPPROTO_TCP, TCP_KEEPIDLE, &keepidle, sizeof(keepidle));
            setsockopt(client_socket, IPPROTO_TCP, TCP_KEEPINTVL, &keepintvl, sizeof(keepintvl));
            setsockopt(client_socket, IPPROTO_TCP, TCP_KEEPCNT, &keepcnt, sizeof(keepcnt));

            std::cout << "[DebugServer] Client connected from "
                      << inet_ntoa(client_addr.sin_addr) << std::endl;

            handleClient(client_socket);

            close(client_socket);
            std::cout << "[DebugServer] Client disconnected" << std::endl;
        }
    }

    void DebugServer::handleClient(int client_socket)
    {
        const char *welcome = "Game Boy Z80 Debugger\nType 'help' for commands\n> ";
        send(client_socket, welcome, strlen(welcome), 0);

        char buffer[1024];
        std::string command_buffer;

        while (running_)
        {
            memset(buffer, 0, sizeof(buffer));
            int bytes_read = recv(client_socket, buffer, sizeof(buffer) - 1, 0);

            if (bytes_read <= 0)
            {
                break; // Client disconnected
            }

            command_buffer += buffer;

            // Process complete lines
            size_t newline_pos;
            while ((newline_pos = command_buffer.find('\n')) != std::string::npos)
            {
                std::string line = command_buffer.substr(0, newline_pos);
                command_buffer = command_buffer.substr(newline_pos + 1);

                // Remove carriage return if present
                if (!line.empty() && line.back() == '\r')
                {
                    line.pop_back();
                }

                // Trim whitespace
                line.erase(0, line.find_first_not_of(" \t"));
                line.erase(line.find_last_not_of(" \t") + 1);

                if (!line.empty())
                {
                    std::string response = processCommand(line);
                    response += "\n> ";
                    send(client_socket, response.c_str(), response.length(), 0);
                }
                else
                {
                    const char *prompt = "> ";
                    send(client_socket, prompt, strlen(prompt), 0);
                }
            }
        }
    }

    std::string DebugServer::processCommand(const std::string &command)
    {
        std::istringstream iss(command);
        std::vector<std::string> args;
        std::string token;

        while (iss >> token)
        {
            args.push_back(token);
        }

        if (args.empty())
        {
            return "";
        }

        std::string cmd = args[0];
        std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::tolower);

        if (cmd == "help" || cmd == "h")
        {
            return cmdHelp();
        }
        else if (cmd == "reg" || cmd == "registers")
        {
            return cmdRegisters();
        }
        else if (cmd == "mem" || cmd == "memory")
        {
            return cmdMemory(args);
        }
        else if (cmd == "vram" || cmd == "vp")
        {
            return cmdVRAMPeek(args);
        }
        else if (cmd == "step" || cmd == "s")
        {
            return cmdStep();
        }
        else if (cmd == "continue" || cmd == "c")
        {
            return cmdContinue();
        }
        else if (cmd == "break" || cmd == "b")
        {
            return cmdBreak(args);
        }
        else if (cmd == "list" || cmd == "l")
        {
            return cmdList();
        }
        else if (cmd == "disasm" || cmd == "dis")
        {
            return cmdDisassemble(args);
        }
        else if (cmd == "status" || cmd == "st")
        {
            return cmdStatus();
        }
        else if (cmd == "button" || cmd == "btn")
        {
            return cmdButton(args);
        }
        else if (cmd == "quit" || cmd == "exit" || cmd == "q")
        {
            return "Goodbye!";
        }
        else
        {
            return "Unknown command: " + cmd + "\nType 'help' for available commands";
        }
    }

    std::string DebugServer::cmdHelp()
    {
        std::ostringstream oss;
        oss << "Available commands:\n";
        oss << "  help, h                 - Show this help message\n";
        oss << "  reg, registers          - Display CPU registers\n";
        oss << "  mem <addr> [len]        - Display memory at address (default 16 bytes)\n";
        oss << "  vram <addr> [len], vp   - Display VRAM directly (bypasses LCD restrictions)\n";
        oss << "  step, s                 - Enable single-step mode (step one instruction)\n";
        oss << "  continue, c             - Disable single-step mode (continue execution)\n";
        oss << "  break <addr>, b <addr>  - Set breakpoint at address\n";
        oss << "  list, l                 - List all breakpoints\n";
        oss << "  disasm <addr> [len]     - Disassemble instructions at address\n";
        oss << "  status, st              - Show emulator status\n";
        oss << "  button <btn> [p|r], btn - Press (p) or release (r) button (a,b,start,select,up,down,left,right)\n";
        oss << "  quit, exit, q           - Disconnect from debugger";
        return oss.str();
    }

    std::string DebugServer::cmdRegisters()
    {
        std::ostringstream oss;
        oss << std::hex << std::uppercase << std::setfill('0');

        oss << "CPU Registers:\n";
        oss << "  PC: 0x" << std::setw(4) << vm_.getPC() << "\n";
        oss << "  SP: 0x" << std::setw(4) << vm_.getSP() << "\n";
        oss << "  A:  0x" << std::setw(2) << (int)vm_.getMachine().getA() << "\n";
        oss << "  F:  0x" << std::setw(2) << (int)vm_.getMachine().getF()
            << " [Z:" << ((vm_.getMachine().getF() & 0x80) ? "1" : "0")
            << " N:" << ((vm_.getMachine().getF() & 0x40) ? "1" : "0")
            << " H:" << ((vm_.getMachine().getF() & 0x20) ? "1" : "0")
            << " C:" << ((vm_.getMachine().getF() & 0x10) ? "1" : "0") << "]\n";
        oss << "  B:  0x" << std::setw(2) << (int)vm_.getMachine().getB() << "\n";
        oss << "  C:  0x" << std::setw(2) << (int)vm_.getMachine().getC() << "\n";
        oss << "  D:  0x" << std::setw(2) << (int)vm_.getMachine().getD() << "\n";
        oss << "  E:  0x" << std::setw(2) << (int)vm_.getMachine().getE() << "\n";
        oss << "  H:  0x" << std::setw(2) << (int)vm_.getMachine().getH() << "\n";
        oss << "  L:  0x" << std::setw(2) << (int)vm_.getMachine().getL();

        return oss.str();
    }

    std::string DebugServer::cmdMemory(const std::vector<std::string> &args)
    {
        if (args.size() < 2)
        {
            return "Usage: mem <address> [length]\nExample: mem 0x0100 32";
        }

        uint16_t addr;
        try
        {
            addr = std::stoul(args[1], nullptr, 0);
        }
        catch (...)
        {
            return "Invalid address: " + args[1];
        }

        int length = 16;
        if (args.size() >= 3)
        {
            try
            {
                length = std::stoi(args[2], nullptr, 0);
                if (length < 1 || length > 1024)
                {
                    return "Length must be between 1 and 1024";
                }
            }
            catch (...)
            {
                return "Invalid length: " + args[2];
            }
        }

        std::ostringstream oss;
        oss << std::hex << std::uppercase << std::setfill('0');

        for (int i = 0; i < length; i += 16)
        {
            oss << "0x" << std::setw(4) << (addr + i) << ":  ";

            // Hex values
            for (int j = 0; j < 16 && (i + j) < length; j++)
            {
                oss << std::setw(2) << (int)vm_.getMemory().read(addr + i + j) << " ";
                if (j == 7)
                    oss << " ";
            }

            // ASCII representation
            oss << " |";
            for (int j = 0; j < 16 && (i + j) < length; j++)
            {
                uint8_t byte = vm_.getMemory().read(addr + i + j);
                if (byte >= 32 && byte < 127)
                {
                    oss << (char)byte;
                }
                else
                {
                    oss << ".";
                }
            }
            oss << "|";

            if (i + 16 < length)
            {
                oss << "\n";
            }
        }

        return oss.str();
    }

    std::string DebugServer::cmdVRAMPeek(const std::vector<std::string> &args)
    {
        if (args.size() < 2)
        {
            return "Usage: vram <address> [length]\nExample: vram 0x8000 256";
        }

        uint16_t addr;
        try
        {
            addr = std::stoul(args[1], nullptr, 0);
        }
        catch (...)
        {
            return "Invalid address: " + args[1];
        }

        // Constrain to VRAM range
        if (addr < 0x8000 || addr > 0x9FFF)
        {
            addr = 0x8000;
        }

        int length = 16;
        if (args.size() >= 3)
        {
            try
            {
                length = std::stoi(args[2], nullptr, 0);
                if (length < 1 || length > 0x2000) // Max VRAM size
                {
                    return "Length must be between 1 and 8192";
                }
            }
            catch (...)
            {
                return "Invalid length: " + args[2];
            }
        }

        std::ostringstream oss;
        oss << std::hex << std::uppercase << std::setfill('0');

        for (int i = 0; i < length; i += 16)
        {
            oss << "0x" << std::setw(4) << (addr + i) << ":  ";

            // Hex values
            for (int j = 0; j < 16 && (i + j) < length && (addr + i + j) <= 0x9FFF; j++)
            {
                oss << std::setw(2) << (int)vm_.getPPU().peekVRAM(addr + i + j) << " ";
                if (j == 7)
                    oss << " ";
            }

            // ASCII representation
            oss << " |";
            for (int j = 0; j < 16 && (i + j) < length && (addr + i + j) <= 0x9FFF; j++)
            {
                uint8_t byte = vm_.getPPU().peekVRAM(addr + i + j);
                if (byte >= 32 && byte < 127)
                {
                    oss << (char)byte;
                }
                else
                {
                    oss << ".";
                }
            }
            oss << "|";

            if (i + 16 < length)
            {
                oss << "\n";
            }
        }

        return oss.str();
    }

    std::string DebugServer::cmdStep()
    {
        single_step_ = true;
        step_ready_ = false;
        return "Single-step mode enabled. Emulator will step one instruction.";
    }

    std::string DebugServer::cmdContinue()
    {
        single_step_ = false;
        return "Single-step mode disabled. Emulator running normally.";
    }

    std::string DebugServer::cmdBreak(const std::vector<std::string> &args)
    {
        if (args.size() < 2)
        {
            return "Usage: break <address>\nExample: break 0x0150";
        }

        uint16_t addr;
        try
        {
            addr = std::stoul(args[1], nullptr, 0);
        }
        catch (...)
        {
            return "Invalid address: " + args[1];
        }

        addBreakpoint(addr);

        std::ostringstream oss;
        oss << "Breakpoint set at 0x" << std::hex << std::uppercase
            << std::setw(4) << std::setfill('0') << addr;
        return oss.str();
    }

    std::string DebugServer::cmdList()
    {
        std::lock_guard<std::mutex> lock(breakpoints_mutex_);

        if (breakpoints_.empty())
        {
            return "No breakpoints set";
        }

        std::ostringstream oss;
        oss << "Breakpoints:\n";
        oss << std::hex << std::uppercase << std::setfill('0');

        for (uint16_t addr : breakpoints_)
        {
            oss << "  0x" << std::setw(4) << addr << "\n";
        }

        // Remove trailing newline
        std::string result = oss.str();
        if (!result.empty() && result.back() == '\n')
        {
            result.pop_back();
        }

        return result;
    }

    std::string DebugServer::cmdDisassemble(const std::vector<std::string> &args)
    {
        if (args.size() < 2)
        {
            return "Usage: disasm <address> [count]\nExample: disasm 0x0100 10";
        }

        uint16_t addr;
        try
        {
            addr = std::stoul(args[1], nullptr, 0);
        }
        catch (...)
        {
            return "Invalid address: " + args[1];
        }

        int count = 8;
        if (args.size() >= 3)
        {
            try
            {
                count = std::stoi(args[2], nullptr, 0);
                if (count < 1 || count > 32)
                {
                    return "Count must be between 1 and 32";
                }
            }
            catch (...)
            {
                return "Invalid count: " + args[2];
            }
        }

        std::ostringstream oss;
        oss << std::hex << std::uppercase << std::setfill('0');

        oss << "Disassembly at 0x" << std::setw(4) << addr << ":\n";

        uint16_t current_addr = addr;
        for (int i = 0; i < count && current_addr < 0xFFFF; i++)
        {
            uint8_t opcode = vm_.getMemory().read(current_addr);
            oss << "0x" << std::setw(4) << current_addr << ":  ";
            oss << std::setw(2) << (int)opcode;

            // Basic opcode display (could be enhanced with full disassembly)
            oss << "  ; opcode\n";
            current_addr++;
        }

        // Remove trailing newline
        std::string result = oss.str();
        if (!result.empty() && result.back() == '\n')
        {
            result.pop_back();
        }

        return result;
    }

    std::string DebugServer::cmdStatus()
    {
        std::ostringstream oss;
        oss << "Emulator Status:\n";
        oss << "  Single-step: " << (single_step_ ? "Enabled" : "Disabled") << "\n";
        oss << "  Breakpoints: " << breakpoints_.size() << "\n";
        oss << "  PC: 0x" << std::hex << std::uppercase << std::setw(4)
            << std::setfill('0') << vm_.getPC();

        return oss.str();
    }

    std::string DebugServer::cmdButton(const std::vector<std::string> &args)
    {
        if (args.size() < 2)
        {
            return "Usage: button <btn> [p|r]\nButtons: a, b, start, select, up, down, left, right\nActions: p=press (default), r=release\nExample: button a p";
        }

        std::string button_name = args[1];
        std::transform(button_name.begin(), button_name.end(), button_name.begin(), ::tolower);

        std::string action = "p";
        if (args.size() >= 3)
        {
            action = args[2];
            std::transform(action.begin(), action.end(), action.begin(), ::tolower);
        }

        GBZ80::JoypadButton button;
        if (button_name == "a")
            button = GBZ80::JoypadButton::A;
        else if (button_name == "b")
            button = GBZ80::JoypadButton::B;
        else if (button_name == "start")
            button = GBZ80::JoypadButton::Start;
        else if (button_name == "select")
            button = GBZ80::JoypadButton::Select;
        else if (button_name == "up")
            button = GBZ80::JoypadButton::Up;
        else if (button_name == "down")
            button = GBZ80::JoypadButton::Down;
        else if (button_name == "left")
            button = GBZ80::JoypadButton::Left;
        else if (button_name == "right")
            button = GBZ80::JoypadButton::Right;
        else
            return "Unknown button: " + button_name;

        if (action == "p" || action == "press")
        {
            vm_.getJoypad().pressButton(button);
            return "Button '" + button_name + "' pressed";
        }
        else if (action == "r" || action == "release")
        {
            vm_.getJoypad().releaseButton(button);
            return "Button '" + button_name + "' released";
        }
        else
        {
            return "Unknown action: " + action + " (use 'p' or 'r')";
        }
    }

} // namespace GBZ80
