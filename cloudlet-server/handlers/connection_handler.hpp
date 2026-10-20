#ifndef CLOUDLET_CONNECTION_HANDLER_HPP
#define CLOUDLET_CONNECTION_HANDLER_HPP
#include <expected>
#include <memory>

#include <error/error.hpp>

#include <connection/connection.hpp>
#include <connection/controller/connection_controller.hpp>

std::expected<void,Error> connection_handler(std::shared_ptr<Connection> connection, ConnectionController& connection_controller);

#endif //CLOUDLET_CONNECTION_HANDLER_HPP
