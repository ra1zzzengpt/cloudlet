//
// Created by arch on 10/21/26.
//

#ifndef CLOUDLET_CONNECTION_HPP
#define CLOUDLET_CONNECTION_HPP

#include <cstdint>
#include <string>
#include <openssl/types.h>
#include <sockets/socket.hpp>

class Connection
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

private:
    // todo add more flags like auth read/write state
    Socket socket_;
    SSL* ssl_;

    std::string ip_address_;
    std::uint16_t port_;

    std::uint32_t connection_id_;
};


#endif //CLOUDLET_CONNECTION_HPP
