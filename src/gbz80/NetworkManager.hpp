#pragma once

#include <cstdint>
#include <string>
#include <netinet/in.h>

namespace GBZ80
{
    /**
     * @brief Manages UDP network communication for the emulator
     *
     * Handles socket creation, binding, and both sending and receiving UDP packets.
     * Designed to be shared across multiple modules (VideoDriver, InputDriver) that
     * need network I/O capabilities.
     *
     * Usage:
     *   auto cfg = NetworkManager::loadFromEnvironment();
     *   NetworkManager net_mgr(cfg);
     *   net_mgr.initialize();
     *
     *   VideoDriver video(&net_mgr);
     *   InputDriver input(&net_mgr);
     */
    class NetworkManager
    {
    public:
        /// @brief Configuration for network manager
        struct Config
        {
            std::string host;  ///< Target UDP host (GBEMU_UDP_HOST)
            uint16_t port;     ///< Target UDP port (GBEMU_UDP_PORT)
            uint16_t bind_port; ///< Local bind port for receiving (GBEMU_UDP_BIND, 0=auto)
            size_t chunk_size; ///< Bytes per UDP packet (GBEMU_UDP_CHUNK_SIZE)
            bool enabled;      ///< UDP enabled (GBEMU_VIDEO_DRIVER == "udp")
        };

        /**
         * @brief Create network manager with given configuration
         * @param config Network configuration
         */
        explicit NetworkManager(const Config &config);

        /**
         * @brief Destructor - closes socket if open
         */
        ~NetworkManager();

        // Non-copyable (socket ownership is exclusive)
        NetworkManager(const NetworkManager &) = delete;
        NetworkManager &operator=(const NetworkManager &) = delete;

        /**
         * @brief Initialize the network manager
         *
         * Creates UDP socket, sets non-blocking mode, and binds to local address.
         * Must be called before using network operations.
         *
         * @return true if initialization successful (or disabled), false on error
         */
        bool initialize();

        /**
         * @brief Check if network manager is initialized
         * @return true if socket created and bound
         */
        bool isInitialized() const { return initialized_; }

        /**
         * @brief Check if network is enabled
         * @return true if enabled in config
         */
        bool isEnabled() const { return config_.enabled; }

        /**
         * @brief Get raw socket file descriptor
         * @return Socket fd, or -1 if not initialized
         */
        int getSocket() const { return socket_fd_; }

        /**
         * @brief Send data to specific address
         * @param data Pointer to data buffer
         * @param len Number of bytes to send
         * @param host Destination IP address (dotted quad)
         * @param port Destination UDP port
         * @return Bytes sent, or -1 on error
         */
        ssize_t sendTo(const uint8_t *data, size_t len,
                       const std::string &host, uint16_t port);

        /**
         * @brief Receive data from any source
         * @param buffer Pointer to receive buffer
         * @param len Maximum bytes to receive
         * @param src_host (output) Source IP address
         * @param src_port (output) Source UDP port
         * @return Bytes received, or -1 on error/no data available
         */
        ssize_t recvFrom(uint8_t *buffer, size_t len,
                         std::string &src_host, uint16_t &src_port);

        /**
         * @brief Receive data from connected peer
         * @param buffer Pointer to receive buffer
         * @param len Maximum bytes to receive
         * @return Bytes received, or -1 on error/no data available
         */
        ssize_t recv(uint8_t *buffer, size_t len);

        /**
         * @brief Connect socket to remote address
         *
         * Sets the default destination for send operations.
         * For UDP, this is mostly for convenience and filtering.
         *
         * @param host Destination IP address (dotted quad)
         * @param port Destination UDP port
         * @return true if connect successful, false otherwise
         */
        bool connect(const std::string &host, uint16_t port);

        /**
         * @brief Check if socket is connected to a peer
         * @return true if connect() was successful
         */
        bool isConnected() const { return connected_; }

        /**
         * @brief Disconnect from peer
         */
        void disconnect();

        /**
         * @brief Get configuration
         * @return const reference to config
         */
        const Config &getConfig() const { return config_; }

        /**
         * @brief Get chunk size for UDP packets
         * @return Configured chunk size in bytes
         */
        size_t getChunkSize() const { return config_.chunk_size; }

        /**
         * @brief Get target host
         * @return Configured hostname/IP
         */
        const std::string &getHost() const { return config_.host; }

        /**
         * @brief Get target port
         * @return Configured UDP port
         */
        uint16_t getPort() const { return config_.port; }

        /**
         * @brief Load configuration from environment variables
         *
         * Reads:
         *   GBEMU_UDP_HOST (default: "localhost")
         *   GBEMU_UDP_PORT (default: 5000)
         *   GBEMU_UDP_CHUNK_SIZE (default: 1400)
         *   GBEMU_VIDEO_DRIVER (enabled if == "udp")
         *
         * @return Configuration loaded from environment
         */
        static Config loadFromEnvironment();

    private:
        Config config_;
        int socket_fd_ = -1;
        bool initialized_ = false;
        bool connected_ = false;
        sockaddr_in remote_addr_{};

        /// @brief Set socket to non-blocking mode
        void setNonBlocking();

        /// @brief Enable SO_REUSEADDR socket option
        void setReuseAddress();

        /// @brief Log socket error with errno
        void logError(const std::string &context) const;
    };

} // namespace GBZ80
