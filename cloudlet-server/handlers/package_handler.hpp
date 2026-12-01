#ifndef CLOUDLET_PACKAGE_HANDLER_HPP
#define CLOUDLET_PACKAGE_HANDLER_HPP

#include <expected>
#include "cloudlet-protocol/package/package.hpp"
#include "connection/controller/i_connection_controller_gateway.hpp"
#include "database/i_database_gateway.hpp"
#include "error/error.hpp"
#include "queue/send_queue.hpp"
#include "sockets/epoll_socket.hpp"
#include "storage/storage.hpp"

std::expected<void, Error> package_handler(Package& package, Connection& connection, IConnectionControllerGateway& connection_controller, IDatabaseGateway& database, ISendQueueGateway& send_queue, IStorageGateway& storage, EpollSocket& epoll_socket, std::uintmax_t filesize = 0);

#endif //CLOUDLET_PACKAGE_HANDLER_HPP
