//
// Created by arch on 10/29/26.
//

#ifndef CLOUDLET_CONNECTION_HPP
#define CLOUDLET_CONNECTION_HPP
#include <cstdint>
#include <expected>
#include <memory>
#include <span>
#include <vector>
#include <openssl/types.h>

#include "socket.hpp"
#include "cloudlet-client/core/domain/error/core_error.hpp"
#include "cloudlet-client/core/gateways/i_connection_gateway.hpp"
#include "cloudlet-client/core/gateways/i_package_tracer.hpp"

enum class ConnectionState
{
    Length,
    Payload,
    Ready
};

// connection Object (contains SSL* and client socket)
class Connection final : public std::enable_shared_from_this<Connection>, public IConnectionGateway
{
public:
    Connection() = default;

    ~Connection() override;

    Connection(Connection&) = delete;
    Connection& operator=(Connection&) = delete;

    Connection(Connection&& other) noexcept;

    std::expected<void,CoreError> connect(std::string& path_to_CA_file, std::string& ip_address, std::uint16_t host) override;

    std::expected<void,CoreError> send(std::span<std::byte> payload) override;

    std::expected<void,CoreError> recv(IPackageTracer& package_tracer) override;

    const Socket& get_socket() const;

private:

    ConnectionState state_{ConnectionState::Length};

    std::array<std::byte,8192> base_receive_buffer_;

    std::uint64_t length_;
    std::array<std::byte,8> length_buffer_{};
    std::uint32_t length_received_{0};

    std::vector<std::byte> payload_buffer_{};
    std::uint64_t payload_received_{0};

    SSL_CTX* ctx_{nullptr};
    SSL* ssl_{nullptr};
    Socket socket_{-1};
};


#endif //CLOUDLET_CONNECTION_HPP
