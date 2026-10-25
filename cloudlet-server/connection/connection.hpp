//
// Created by arch on 10/21/26.
//

#ifndef CLOUDLET_CONNECTION_HPP
#define CLOUDLET_CONNECTION_HPP

#include <cstdint>
#include <string>
#include <openssl/types.h>
#include <sockets/socket.hpp>
#include <array>
#include <expected>
#include <vector>

#include "cloudlet-protocol/package/package.hpp"
#include "database/database.hpp"
#include "error/error.hpp"

class ConnectionController;

enum class ConnectionState
{
    Length,
    Payload,
    ReadyToProcess,
};

// Connection RAII
class Connection final
{
public:
    Connection(Socket socket, SSL* ssl, std::string ip_address, std::uint16_t port, std::uint32_t connection_id);
    ~Connection();

    Connection(Connection&) = delete;
    Connection& operator=(Connection&) = delete;

    Connection(Connection&& other) noexcept;
    Connection& operator=(Connection&& other) noexcept;

    [[nodiscard]] Socket& get_socket();

    [[nodiscard]] SSL* get_ssl();

    [[nodiscard]] std::uint32_t get_connection_id();

    [[nodiscard]] std::uint32_t get_account_id();

    // Handling current connection state
    [[nodiscard]] std::expected<void,Error> handle_connection(ConnectionController& controller, Database& database);

    [[nodiscard]] std::expected<void,Error> send(Package& package, ConnectionController& connection_controller);

    void set_account_id(std::uint32_t new_id);

    std::chrono::system_clock::time_point get_last_activity();
private:
    Socket socket_;
    SSL* ssl_;

    std::string ip_address_;
    std::uint16_t port_;

    std::uint32_t account_id_;

    std::uint32_t connection_id_;

    ConnectionState connection_state_;

    std::uint32_t received_length_bytes_;
    std::array<std::byte,8> receive_length_buffer_;
    std::uint64_t length_;

    std::uint64_t received_payload_bytes_;
    std::vector<std::byte> receive_payload_buffer_;

    // todo make ping model with dynamic maximum last activity
    std::chrono::system_clock::time_point last_activity_;
};


#endif //CLOUDLET_CONNECTION_HPP
