//
// Created by arch on 10/21/26.
//

#ifndef CLOUDLET_ACCEPT_HPP
#define CLOUDLET_ACCEPT_HPP

#include <expected>

#include <cloudlet-server/connection/connection.hpp>
#include <cloudlet-server/error/server_error.hpp>

#include <cloudlet-server/sockets/epoll_socket.hpp>

#include <cloudlet-server/connection/controller/connection_controller.hpp>

std::expected<void, ServerError> accept_connection(SSL_CTX* ctx, Socket& listening_socket, EpollSocket& epoll_socket, ConnectionController& connection_controller);

#endif //CLOUDLET_ACCEPT_HPP
