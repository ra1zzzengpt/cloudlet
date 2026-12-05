#include <cloudlet-server/handlers/accept.hpp>
#include <cstdint>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <cloudlet-server/connection/connection.hpp>
#include <cloudlet-server/error/server_error.hpp>
#include <openssl/ssl.h>
#include <iostream>

#include <cloudlet-server/connection/controller/connection_controller.hpp>

std::expected<void, ServerError> accept_connection(SSL_CTX* ctx, Socket& listening_socket, EpollSocket& epoll_socket, ConnectionController& connection_controller)
{
    sockaddr_in client_sockaddr{};
    socklen_t len = sizeof(client_sockaddr);

    std::int32_t accepted = accept(listening_socket.get_fd(),reinterpret_cast<sockaddr*>(&client_sockaddr),&len);

    if (accepted == -1 && (errno == EWOULDBLOCK || errno == EAGAIN))
    {
        return std::unexpected{ServerError::create(ErrType::EPOLL_BLOCK, "")};
    }

    if (accepted == -1)
    {
        return std::unexpected{ServerError::create(ErrType::TCP_ACCEPT, "tcp accept failed.")};
    }

    char ip_buffer[INET_ADDRSTRLEN];
    auto ip_address = inet_ntop(AF_INET, &client_sockaddr.sin_addr, ip_buffer, INET_ADDRSTRLEN);
    std::string ip;
    if (ip_address == nullptr)
    {
        ip = "0.0.0.0";
    } else
    {
        ip = ip_address;
    }
    std::uint16_t port = ntohs(client_sockaddr.sin_port);

    Socket client_socket{accepted};

    SSL* ssl = SSL_new(ctx);

    SSL_set_fd(ssl, client_socket.get_fd());

    if (std::int32_t handshake_result = SSL_accept(ssl); handshake_result <= 0)
    {
        SSL_free(ssl);
        return std::unexpected{ServerError::create(ErrType::SSL_HANDSHAKE, "SSL handshake failed.")};
    }

    client_socket.make_nonblocking();

    if (auto res = epoll_socket.add(client_socket.get_fd(),EPOLLIN); !res.has_value())
    {
        return std::unexpected{res.error()};
    }

    std::shared_ptr<Connection> establish_connection = std::make_shared<Connection>(std::move(client_socket),ssl,ip,port,connection_controller.get_next_connection_id());

    connection_controller.add_connection(establish_connection);

    return {};
}
