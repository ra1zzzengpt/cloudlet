#ifndef CLOUDLET_SERVER_LISTENING_SOCKET_HPP
#define CLOUDLET_SERVER_LISTENING_SOCKET_HPP

#include <cstdint>
#include <expected>

#include <sockets/socket.hpp>
#include <error/error.hpp>

std::expected<Socket,Error> listening_socket(const std::string& server_ip, const std::uint16_t& server_port, const std::int32_t& backlog);

#endif // CLOUDLET_SERVER_LISTENING_SOCKET_HPP
