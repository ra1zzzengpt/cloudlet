#ifndef CLOUDLET_SERVER_LISTENING_SOCKET_HPP
#define CLOUDLET_SERVER_LISTENING_SOCKET_HPP

#include <cstdint>
#include <expected>

#include <cloudlet-server/sockets/socket.hpp>
#include <cloudlet-server/error/server_error.hpp>

std::expected<Socket, ServerError> listening_socket(const std::string& server_ip, const std::uint16_t& server_port, const std::int32_t& backlog);

#endif // CLOUDLET_SERVER_LISTENING_SOCKET_HPP
