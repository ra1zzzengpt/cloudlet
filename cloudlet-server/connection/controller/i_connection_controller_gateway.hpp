//
// Created by arch on 11/27/26.
//

#ifndef CLOUDLET_I_CONNECTION_CONTROLLER_HPP
#define CLOUDLET_I_CONNECTION_CONTROLLER_HPP

#include <memory>
#include <cstdint>
#include <unordered_map>

class Connection;

class IConnectionControllerGateway
{
public:
    IConnectionControllerGateway() = default;

    virtual ~IConnectionControllerGateway() = default;

    virtual void add_connection(std::shared_ptr<Connection> connection) = 0;

    virtual void remove_connection(std::uint32_t connection_id) = 0;

    virtual std::shared_ptr<Connection> get_connection(const std::uint32_t& id) = 0;

    virtual std::shared_ptr<Connection> get_connection_by_fd(const std::int32_t& fd) = 0;

    virtual std::uint32_t get_next_connection_id() = 0;

    virtual const std::unordered_map<std::uint32_t,std::shared_ptr<Connection>>& get_connections() = 0;
};

#endif //CLOUDLET_I_CONNECTION_CONTROLLER_HPP
