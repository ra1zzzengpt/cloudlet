#include "connection.hpp"

#include <algorithm>
#include <utility>
#include <openssl/ssl.h>

Connection::Connection(Socket socket, SSL* ssl, std::string ip_address, std::uint16_t port, std::uint32_t connection_id) : socket_(std::move(socket)), ssl_(ssl), ip_address_(std::move(ip_address)), port_(port), connection_id_(connection_id) { }

Connection::~Connection()
{
    SSL_free(ssl_);
}

Connection::Connection(Connection &&other)  noexcept : socket_(std::move(other.socket_)), ssl_(std::exchange(other.ssl_, nullptr)), ip_address_(std::move(other.ip_address_)), port_(other.port_), connection_id_(other.connection_id_) { }

Connection &Connection::operator=(Connection &&other) noexcept
{
    if (this != &other)
    {
        socket_ = std::move(other.socket_);
        ssl_ = std::exchange(other.ssl_, nullptr);
    }
    return *this;
}

Socket& Connection::get_socket()
{
    return socket_;
}

SSL* Connection::get_ssl()
{
    return ssl_;
}

std::uint32_t Connection::get_connection_id()
{
    return connection_id_;
}
