#include <cloudlet-server/sockets/listening_socket/listening_socket.hpp>

#include <sys/fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

std::expected<Socket, ServerError> listening_socket(const std::string& server_ip, const std::uint16_t& server_port, const std::int32_t& backlog)
{
    Socket sock(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));

    constexpr int reuse = 1;
    if (setsockopt(sock.get_fd(),SOL_SOCKET,SO_REUSEADDR,&reuse,sizeof(reuse)) == -1)
    {
        return std::unexpected{ServerError::create(ErrType::SET_SOCKET_OPTIONS, "socket reuse_reuseaddr failed.")};
    }

    sockaddr_in serv_addr{};
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(server_port);

    if (inet_pton(AF_INET, server_ip.c_str(), &serv_addr.sin_addr) == -1)
    {
        return std::unexpected{ServerError::create(ErrType::NETWORK_TO_PRESENTATION, "inet_pton failed.")};
    }

    if (bind(sock.get_fd(),reinterpret_cast<sockaddr*>(&serv_addr),sizeof(serv_addr)) == -1)
    {
        return std::unexpected{ServerError::create(ErrType::BIND, "bind failed.")};
    }

    if (listen(sock.get_fd(),backlog) == -1)
    {
        return std::unexpected{ServerError::create(ErrType::LISTEN, "listen failed.")};
    }

    sock.make_nonblocking();

    return sock;
}
