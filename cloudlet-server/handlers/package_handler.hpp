#ifndef CLOUDLET_PACKAGE_HANDLER_HPP
#define CLOUDLET_PACKAGE_HANDLER_HPP

#include <expected>
#include <cloudlet-protocol/package/package.hpp>
#include <cloudlet-server/connection/controller/i_connection_controller_gateway.hpp>
#include <cloudlet-server/database/i_database_gateway.hpp>
#include <cloudlet-server/error/server_error.hpp>
#include <cloudlet-server/queue/send_queue.hpp>
#include <cloudlet-server/sockets/epoll_socket.hpp>
#include <cloudlet-server/storage/storage.hpp>

#include "crypto/i_crypto.hpp"

std::expected<void, ServerError> package_handler(Package& package, Connection& connection,
                                                 IConnectionControllerGateway& connection_controller, IDatabaseGateway& database, ISendQueueGateway& send_queue,
                                                 IStorageGateway& storage, EpollSocket& epoll_socket, ICrypto& crypto, std::uintmax_t filesize = 0);

#endif //CLOUDLET_PACKAGE_HANDLER_HPP
