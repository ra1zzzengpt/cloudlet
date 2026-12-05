#ifndef CLOUDLET_CONNECTION_CONTROLLER_HPP
#define CLOUDLET_CONNECTION_CONTROLLER_HPP
#include <memory>
#include <unordered_map>

#include <cloudlet-server/connection/controller/i_connection_controller_gateway.hpp>
#include <cloudlet-server/connection/connection.hpp>

class ConnectionController : public IConnectionControllerGateway
{
public:
    ConnectionController() = default;

    void add_connection(std::shared_ptr<Connection> connection) override;

    void remove_connection(std::uint32_t connection_id) override;

    std::shared_ptr<Connection> get_connection(const std::uint32_t& id) override;

    std::shared_ptr<Connection> get_connection_by_fd(const std::int32_t& fd) override;

    std::uint32_t get_next_connection_id() override;

    const std::unordered_map<std::uint32_t,std::shared_ptr<Connection>>& get_connections() override;

private:
    // [CONNECTION ID]/[SHARED PTR TO CONNECTION]
    std::unordered_map<std::uint32_t,std::shared_ptr<Connection>> connections_;
    static inline std::uint32_t current_connection_id_{0};
};

#endif //CLOUDLET_CONNECTION_CONTROLLER_HPP
