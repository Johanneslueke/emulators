#include "NetworkManager.hpp"
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <cerrno>
#include <iostream>

namespace GBZ80
{

    NetworkManager::NetworkManager(const Config &config)
        : config_(config)
    {
        // Auto-initialize if enabled
        if (config_.enabled)
        {
            initialize();
        }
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
            return false; // Not enabled, don't initialize
        }

        if (initialized_)
        {
            return true; // Already initialized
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
        local_addr.sin_port = htons(config_.bind_port); // Use configured bind port (0=auto)

        if (::bind(socket_fd_, reinterpret_cast<sockaddr *>(&local_addr),
                   sizeof(local_addr)) < 0)
        {
            logError("bind failed");
            ::close(socket_fd_);
            socket_fd_ = -1;
            return false;
        }

        initialized_ = true;
        std::cerr << "[NetworkManager] Initialized UDP socket (fd=" << socket_fd_ 
                  << ", listening on port " << config_.bind_port << ")\n";
        return true;
    }

    bool NetworkManager::connect(const std::string &host, uint16_t port)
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
        if (::connect(socket_fd_, reinterpret_cast<sockaddr *>(&remote_addr_),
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

    ssize_t NetworkManager::sendTo(const uint8_t *data, size_t len,
                                   const std::string &host, uint16_t port)
    {
        if (socket_fd_ < 0 || !initialized_)
        {
            return -1;
        }

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);

        // Try direct IP address first
        if (inet_pton(AF_INET, host.c_str(), &addr.sin_addr) <= 0)
        {
            // Not an IP address, try hostname resolution
            struct addrinfo hints{};
            struct addrinfo *result = nullptr;
            hints.ai_family = AF_INET;
            hints.ai_socktype = SOCK_DGRAM;

            if (getaddrinfo(host.c_str(), nullptr, &hints, &result) != 0)
            {
                return -1;
            }

            // Use first result
            if (result && result->ai_family == AF_INET)
            {
                addr.sin_addr = reinterpret_cast<sockaddr_in *>(result->ai_addr)->sin_addr;
            }
            else
            {
                freeaddrinfo(result);
                return -1;
            }
            freeaddrinfo(result);
        }

        ssize_t result = ::sendto(socket_fd_, data, len, MSG_DONTWAIT,
                                  reinterpret_cast<sockaddr *>(&addr), sizeof(addr));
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

    ssize_t NetworkManager::recvFrom(uint8_t *buffer, size_t len,
                                     std::string &src_host, uint16_t &src_port)
    {
        if (socket_fd_ < 0 || !initialized_)
        {
            static bool logged = false;
            if (!logged)
            {
                std::cerr << "[NetworkManager] recvFrom failed: socket_fd=" << socket_fd_
                          << ", initialized=" << initialized_ << std::endl;
                logged = true;
            }
            return -1;
        }

        sockaddr_in addr{};
        socklen_t addr_len = sizeof(addr);

        ssize_t result = ::recvfrom(socket_fd_, buffer, len, MSG_DONTWAIT,
                                    reinterpret_cast<sockaddr *>(&addr), &addr_len);
        if (result > 0)
        {
            char ip_str[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &addr.sin_addr, ip_str, sizeof(ip_str));
            src_host = ip_str;
            src_port = ntohs(addr.sin_port);
        }
        return result;
    }

    ssize_t NetworkManager::recv(uint8_t *buffer, size_t len)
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

    void NetworkManager::logError(const std::string &context) const
    {
        std::cerr << "[NetworkManager] " << context << " (errno=" << errno << ")\n";
    }

    NetworkManager::Config NetworkManager::loadFromEnvironment()
    {
        Config cfg;

        const char *host_env = std::getenv("GBEMU_UDP_HOST");
        cfg.host = host_env ? host_env : "localhost";

        const char *port_str = std::getenv("GBEMU_UDP_PORT");
        cfg.port = port_str ? std::stoi(port_str) : 5000;

        const char *bind_str = std::getenv("GBEMU_UDP_BIND");
        cfg.bind_port = bind_str ? std::stoi(bind_str) : 10000;

        const char *chunk_str = std::getenv("GBEMU_UDP_CHUNK_SIZE");
        cfg.chunk_size = chunk_str ? std::stoi(chunk_str) : 1400;

        const char *driver = std::getenv("GBEMU_VIDEO_DRIVER");
        cfg.enabled = driver && std::string(driver) == "udp";

        return cfg;
    }

} // namespace GBZ80
