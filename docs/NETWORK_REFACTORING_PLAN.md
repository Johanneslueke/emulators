# UDP Network Module Refactoring Plan

## Current State Analysis

### Problem Statement

The UDP socket is currently **tightly coupled** within the VideoDriver module:

- VideoDriver owns and manages the UDP socket
- InputDriver accesses it indirectly via `setNetworkSocket(fd)`
- Communication happens through getter methods on VideoDriver
- Socket lifecycle is buried in VideoDriver initialization/cleanup
- Hard to test, extend, or use in other contexts

### Current Architecture

```
main()
  ├── VideoDriver (creates UDP socket)
  │   ├── Socket creation
  │   ├── Address binding
  │   ├── Non-blocking setup
  │   └── Chunk size configuration
  │
  └── InputDriver (borrows socket)
      └── setNetworkSocket(fd) from VideoDriver
```

**Tight Coupling Issues:**

1. InputDriver depends on VideoDriver initialization order
2. No single point of control for network configuration
3. Socket state spread across two modules
4. Hard to add new modules needing network I/O
5. Testing requires creating entire VideoDriver just for socket

---

## Proposed Solution: `NetworkManager` Module

### Design Goals

1. **Single Responsibility**: Manage UDP socket lifecycle and configuration
2. **Dependency Injection**: Pass reference to modules needing network I/O
3. **Centralized Configuration**: All network settings in one place
4. **Clean Separation**: Distinct from rendering/input logic
5. **Testability**: Can instantiate and test independently

### Module Structure

```
src/gbz80/NetworkManager.hpp      (New)
src/gbz80/NetworkManager.cpp      (New)

Interfaces:
  - Socket creation/binding
  - Configuration from environment
  - Non-blocking operations
  - Error handling and logging
  - State queries
```

---

## Detailed Implementation Plan

### Phase 1: Create NetworkManager Class

#### Header: `NetworkManager.hpp`

```cpp
#pragma once

#include <cstdint>
#include <string>
#include <netinet/in.h>
#include <functional>

namespace GBZ80
{
    class NetworkManager
    {
    public:
        // Configuration struct
        struct Config
        {
            std::string host;           // Target UDP host (from GBEMU_UDP_HOST)
            uint16_t port;              // Target UDP port (from GBEMU_UDP_PORT)
            size_t chunk_size;          // Bytes per UDP packet (from GBEMU_UDP_CHUNK_SIZE)
            bool enabled;               // UDP enabled (from GBEMU_VIDEO_DRIVER=udp)
        };

        // Lifecycle
        explicit NetworkManager(const Config& config);
        ~NetworkManager();

        // Non-copyable
        NetworkManager(const NetworkManager&) = delete;
        NetworkManager& operator=(const NetworkManager&) = delete;

        // Initialization
        bool initialize();
        bool isInitialized() const { return initialized_; }
        bool isEnabled() const { return config_.enabled; }

        // Socket access
        int getSocket() const { return socket_fd_; }

        // Network operations
        ssize_t sendTo(const uint8_t* data, size_t len,
                       const std::string& host, uint16_t port);
        ssize_t recvFrom(uint8_t* buffer, size_t len,
                         std::string& src_host, uint16_t& src_port);
        ssize_t recv(uint8_t* buffer, size_t len);

        // Connection management
        bool connect(const std::string& host, uint16_t port);
        bool isConnected() const { return connected_; }
        void disconnect();

        // Configuration accessors
        const Config& getConfig() const { return config_; }
        size_t getChunkSize() const { return config_.chunk_size; }
        const std::string& getHost() const { return config_.host; }
        uint16_t getPort() const { return config_.port; }

        // Static helper to load configuration from environment
        static Config loadFromEnvironment();

    private:
        Config config_;
        int socket_fd_ = -1;
        bool initialized_ = false;
        bool connected_ = false;
        sockaddr_in remote_addr_;

        // Helper methods
        void setNonBlocking();
        void setReuseAddress();
        void logError(const std::string& context) const;
    };

} // namespace GBZ80
```

#### Implementation: `NetworkManager.cpp`

```cpp
#include "NetworkManager.hpp"
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cerrno>
#include <iostream>

namespace GBZ80
{
    NetworkManager::NetworkManager(const Config& config)
        : config_(config)
    {
    }

    NetworkManager::~NetworkManager()
    {
        if (socket_fd_ >= 0)
        {
            ::close(socket_fd_);
            socket_fd_ = -1;
        }
    }

    bool NetworkManager::initialize()
    {
        if (!config_.enabled)
        {
            return false;  // Not enabled, don't initialize
        }

        if (initialized_)
        {
            return true;  // Already initialized
        }

        // Create UDP socket
        socket_fd_ = ::socket(AF_INET, SOCK_DGRAM, 0);
        if (socket_fd_ < 0)
        {
            logError("socket creation failed");
            return false;
        }

        // Set non-blocking mode
        setNonBlocking();

        // Set reuse address
        setReuseAddress();

        // Bind to local address (allow receiving)
        sockaddr_in local_addr{};
        local_addr.sin_family = AF_INET;
        local_addr.sin_addr.s_addr = htonl(INADDR_ANY);
        local_addr.sin_port = 0;  // Let OS choose port

        if (::bind(socket_fd_, reinterpret_cast<sockaddr*>(&local_addr),
                   sizeof(local_addr)) < 0)
        {
            logError("bind failed");
            ::close(socket_fd_);
            socket_fd_ = -1;
            return false;
        }

        initialized_ = true;
        std::cerr << "[NetworkManager] Initialized UDP socket (fd=" << socket_fd_ << ")\n";
        return true;
    }

    bool NetworkManager::connect(const std::string& host, uint16_t port)
    {
        if (socket_fd_ < 0)
        {
            std::cerr << "[NetworkManager] Cannot connect: socket not initialized\n";
            return false;
        }

        // Resolve host
        std::memset(&remote_addr_, 0, sizeof(remote_addr_));
        remote_addr_.sin_family = AF_INET;
        remote_addr_.sin_port = htons(port);

        if (inet_pton(AF_INET, host.c_str(), &remote_addr_.sin_addr) <= 0)
        {
            std::cerr << "[NetworkManager] Invalid host: " << host << "\n";
            return false;
        }

        // Connect socket (for UDP, just sets default destination)
        if (::connect(socket_fd_, reinterpret_cast<sockaddr*>(&remote_addr_),
                      sizeof(remote_addr_)) < 0)
        {
            logError("connect failed");
            return false;
        }

        connected_ = true;
        std::cerr << "[NetworkManager] Connected to " << host << ":" << port << "\n";
        return true;
    }

    void NetworkManager::disconnect()
    {
        connected_ = false;
    }

    ssize_t NetworkManager::sendTo(const uint8_t* data, size_t len,
                                    const std::string& host, uint16_t port)
    {
        if (socket_fd_ < 0 || !initialized_)
        {
            return -1;
        }

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);

        if (inet_pton(AF_INET, host.c_str(), &addr.sin_addr) <= 0)
        {
            return -1;
        }

        ssize_t result = ::sendto(socket_fd_, data, len, MSG_DONTWAIT,
                                  reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
        if (result < 0)
        {
            // Don't log EAGAIN/EWOULDBLOCK (expected on non-blocking)
            if (errno != EAGAIN && errno != EWOULDBLOCK)
            {
                logError("sendto failed");
            }
        }
        return result;
    }

    ssize_t NetworkManager::recvFrom(uint8_t* buffer, size_t len,
                                      std::string& src_host, uint16_t& src_port)
    {
        if (socket_fd_ < 0 || !initialized_)
        {
            return -1;
        }

        sockaddr_in addr{};
        socklen_t addr_len = sizeof(addr);

        ssize_t result = ::recvfrom(socket_fd_, buffer, len, MSG_DONTWAIT,
                                    reinterpret_cast<sockaddr*>(&addr), &addr_len);
        if (result > 0)
        {
            char ip_str[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &addr.sin_addr, ip_str, sizeof(ip_str));
            src_host = ip_str;
            src_port = ntohs(addr.sin_port);
        }
        return result;
    }

    ssize_t NetworkManager::recv(uint8_t* buffer, size_t len)
    {
        if (socket_fd_ < 0 || !initialized_)
        {
            return -1;
        }

        ssize_t result = ::recv(socket_fd_, buffer, len, MSG_DONTWAIT);
        if (result < 0 && errno != EAGAIN && errno != EWOULDBLOCK)
        {
            logError("recv failed");
        }
        return result;
    }

    void NetworkManager::setNonBlocking()
    {
        int flags = ::fcntl(socket_fd_, F_GETFL, 0);
        if (flags >= 0)
        {
            ::fcntl(socket_fd_, F_SETFL, flags | O_NONBLOCK);
        }
    }

    void NetworkManager::setReuseAddress()
    {
        int reuse = 1;
        ::setsockopt(socket_fd_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    }

    void NetworkManager::logError(const std::string& context) const
    {
        std::cerr << "[NetworkManager] " << context << " (errno=" << errno << ")\n";
    }

    NetworkManager::Config NetworkManager::loadFromEnvironment()
    {
        Config cfg;
        cfg.host = std::getenv("GBEMU_UDP_HOST") ? std::getenv("GBEMU_UDP_HOST") : "localhost";

        const char* port_str = std::getenv("GBEMU_UDP_PORT");
        cfg.port = port_str ? std::stoi(port_str) : 5000;

        const char* chunk_str = std::getenv("GBEMU_UDP_CHUNK_SIZE");
        cfg.chunk_size = chunk_str ? std::stoi(chunk_str) : 1400;

        const char* driver = std::getenv("GBEMU_VIDEO_DRIVER");
        cfg.enabled = driver && std::string(driver) == "udp";

        return cfg;
    }

} // namespace GBZ80
```

---

### Phase 2: Refactor VideoDriver

#### Changes to VideoDriver

- Remove all UDP socket management code
- Remove `udp_fd_`, `udp_addr_`, `udp_enabled_`, `udp_bound_`, `udp_frame_id_`, `udp_chunk_size_`
- Accept `NetworkManager*` reference
- Use network manager for `sendTo()` operations
- Remove UDP configuration from environment

#### Updated Header Snippet

```cpp
class VideoDriver
{
public:
    explicit VideoDriver(NetworkManager* net_mgr = nullptr);

    // Remove these:
    // bool isUdpEnabled() const;
    // int getUdpSocket() const;

private:
    NetworkManager* net_mgr_ = nullptr;
    // Remove all UDP socket fields
};
```

#### Updated Render Method

```cpp
std::string VideoDriver::renderUdp(const std::array<uint8_t, 160 * 144>& framebuffer)
{
    if (!net_mgr_ || !net_mgr_->isConnected())
    {
        return "";
    }

    // Use net_mgr_->sendTo() instead of direct socket operations
    // net_mgr_->getChunkSize() instead of udp_chunk_size_
}
```

---

### Phase 3: Refactor InputDriver

#### Changes to InputDriver

- Remove `setNetworkSocket(int fd)` method
- Accept `NetworkManager*` reference instead
- Use network manager for `recv()` operations
- Implement `connect()` on first packet received

#### Updated Header Snippet

```cpp
class InputDriver
{
public:
    explicit InputDriver(NetworkManager* net_mgr = nullptr);

    // Remove this method:
    // void setNetworkSocket(int fd);

private:
    NetworkManager* net_mgr_ = nullptr;
    // Remove net_fd_, net_connected_
};
```

#### Updated Poll Method

```cpp
void InputDriver::pollInput(GBJoypad& joypad)
{
    // Keyboard polling...

    if (net_mgr_ && net_mgr_->isEnabled())
    {
        uint8_t buffer[256];
        std::string src_host;
        uint16_t src_port;

        ssize_t n = net_mgr_->recvFrom(buffer, sizeof(buffer), src_host, src_port);
        if (n > 0)
        {
            if (!net_mgr_->isConnected())
            {
                net_mgr_->connect(src_host, src_port);
            }
            handleNetworkPacket(buffer, n, joypad);
        }
    }
}
```

---

### Phase 4: Update main.cpp

#### Current Usage

```cpp
VideoDriver videoDriver;
InputDriver inputDriver;
inputDriver.enableRawMode();

if (enableVideo && videoDriver.isUdpEnabled() && videoDriver.getUdpSocket() >= 0)
{
    inputDriver.setNetworkSocket(videoDriver.getUdpSocket());
}
```

#### New Usage

```cpp
// Create network manager
auto net_config = NetworkManager::loadFromEnvironment();
NetworkManager net_manager(net_config);
net_manager.initialize();

// Create drivers with network manager
VideoDriver videoDriver(&net_manager);
InputDriver inputDriver(&net_manager);
inputDriver.enableRawMode();

// No need to manually wire socket anymore!
```

---

## Implementation Sequence

### Step 1: Create NetworkManager

- Implement `NetworkManager.hpp` and `.cpp`
- Add to CMakeLists.txt
- Compile and test in isolation

### Step 2: Update VideoDriver

- Modify constructor to accept `NetworkManager*`
- Update UDP rendering code
- Remove socket management
- Test rendering with network manager

### Step 3: Update InputDriver

- Modify constructor to accept `NetworkManager*`
- Remove `setNetworkSocket()` method
- Update network polling code
- Test input with network manager

### Step 4: Update main.cpp

- Create NetworkManager instance
- Pass to VideoDriver and InputDriver
- Remove manual socket wiring
- Test full application

### Step 5: Cleanup

- Remove old UDP code from VideoDriver
- Update documentation
- Add tests for NetworkManager

---

## Benefits of Refactoring

### 1. Separation of Concerns

- Network I/O isolated from rendering/input
- Each module has single responsibility
- Easier to understand and maintain

### 2. Testability

```cpp
// Before: Need full VideoDriver to test InputDriver networking
// After: Can test with just NetworkManager
NetworkManager::Config cfg;
cfg.enabled = true;
NetworkManager net_mgr(cfg);
InputDriver input(&net_mgr);
input.pollInput(joypad);
```

### 3. Reusability

- Easy to add new modules needing network I/O
- Can share network manager across multiple components
- No tight coupling to VideoDriver

### 4. Configuration Clarity

```cpp
// All network config in one place
NetworkManager::Config cfg = NetworkManager::loadFromEnvironment();
std::cout << "Host: " << cfg.host << "\n";
std::cout << "Port: " << cfg.port << "\n";
std::cout << "Chunk: " << cfg.chunk_size << "\n";
```

### 5. Error Handling

- Centralized logging
- Better error propagation
- Clearer socket lifecycle

### 6. Future Extensions

- Multi-client support (multiple InputDrivers)
- Separate output/input sockets
- UDP broadcast capabilities
- Custom protocol handlers

---

## Migration Path

### Non-Breaking Changes Phase

```cpp
// Step 1: Add NetworkManager alongside existing code
class VideoDriver
{
    // Old way (still works)
    int getUdpSocket() const { return net_mgr_->getSocket(); }

    // New way
    NetworkManager* getNetworkManager() { return net_mgr_; }

private:
    NetworkManager* net_mgr_;
};
```

### Gradual Adoption

- Keep old methods as deprecated (forward to NetworkManager)
- Update main.cpp to use new pattern
- Remove old methods in cleanup phase

---

## Risk Mitigation

### Risk: Breaking Changes

**Mitigation**: Provide deprecated methods temporarily

### Risk: Network Functionality Loss

**Mitigation**: NetworkManager implements same operations as old code

### Risk: Performance Impact

**Mitigation**: NetworkManager uses same non-blocking socket operations

### Risk: Initialization Order

**Mitigation**: NetworkManager initialization explicit via `initialize()`

---

## Estimated Effort

| Phase     | Task                          | Effort         |
| --------- | ----------------------------- | -------------- |
| 1         | NetworkManager implementation | 2-3 hours      |
| 2         | VideoDriver refactor          | 1-2 hours      |
| 3         | InputDriver refactor          | 1-2 hours      |
| 4         | main.cpp update               | 30 mins        |
| 5         | Testing & cleanup             | 1-2 hours      |
| **Total** |                               | **6-10 hours** |

---

## Success Criteria

- [ ] NetworkManager compiles and tests independently
- [ ] VideoDriver works with NetworkManager (UDP rendering)
- [ ] InputDriver works with NetworkManager (UDP input)
- [ ] main.cpp initializes both drivers with single NetworkManager
- [ ] All existing functionality preserved
- [ ] Network tests pass (ping-pong over UDP)
- [ ] Documentation updated
- [ ] No compiler warnings

---

## Alternative Approaches Considered

### Option A: Keep VideoDriver ownership (Current)

- ❌ Tight coupling
- ❌ Hard to test
- ❌ Limits extensibility

### Option B: Separate NetworkManager (Recommended)

- ✅ Clean separation
- ✅ Easy to test
- ✅ Highly extensible
- ✅ Single responsibility

### Option C: Global singleton network manager

- ❌ Hard to test multiple instances
- ❌ Global state issues
- ❌ Concurrency concerns

### Option D: Network module with factory

- ⚠️ More complex
- ⚠️ Abstraction overhead
- ✅ Very flexible

**Selected: Option B** - Best balance of simplicity and extensibility.

---

## Next Steps

1. **Review and Feedback**: Present plan to team
2. **Phase 1 Implementation**: Create NetworkManager
3. **Integration Testing**: Verify with existing code
4. **Documentation**: Update module docs and architecture
5. **Optional Enhancement**: Add networking tests
