#ifndef CLOUDLET_CONNECTION_CONTROLLER_HPP
#define CLOUDLET_CONNECTION_CONTROLLER_HPP
#include <memory>
#include <unordered_map>

#include "connection/connection.hpp"
#include "connection/connection.hpp"

class ConnectionController
{
public:
    ConnectionController() = default;

    void add_connection(std::shared_ptr<Connection> connection);

    void remove_connection(std::uint32_t connection_id);

    std::shared_ptr<Connection> get_connection(const std::uint32_t& id);
    std::shared_ptr<Connection> get_connection_by_fd(const std::int32_t& fd);

    static std::uint32_t get_next_connection_id();

    const std::unordered_map<std::uint32_t,std::shared_ptr<Connection>>& get_connections();
private:
    // [CONNECTION ID]/[SHARED PTR TO CONNECTION]
    std::unordered_map<std::uint32_t,std::shared_ptr<Connection>> connections_;
    static inline std::uint32_t current_connection_id_{0};
};

#endif //CLOUDLET_CONNECTION_CONTROLLER_HPP
