#include <cloudlet-server/connection/controller/connection_controller.hpp>

#include <ranges>
#include <bits/fs_fwd.h>
#include <boost/asio/detail/socket_ops.hpp>

void ConnectionController::add_connection(std::shared_ptr<Connection> connection)
{
    connections_.emplace(connection->get_connection_id(), std::move(connection));
}

std::uint32_t ConnectionController::get_next_connection_id()
{
    return ++current_connection_id_;
}

std::shared_ptr<Connection> ConnectionController::get_connection_by_fd(const std::int32_t &fd)
{
    for (auto connection : connections_ | std::views::values)
    {
        if (connection->get_socket().get_fd() == fd)
        {
            return connection;
        }
    }
    return nullptr;
}

std::shared_ptr<Connection> ConnectionController::get_connection(const std::uint32_t &id)
{
    if (connections_.contains(id))
    {
        return connections_.at(id);
    }
    return nullptr;
}

void ConnectionController::remove_connection(std::uint32_t connection_id)
{
    connections_.erase(connection_id);
}

const std::unordered_map<std::uint32_t, std::shared_ptr<Connection> > &ConnectionController::get_connections()
{
    return connections_;
}
