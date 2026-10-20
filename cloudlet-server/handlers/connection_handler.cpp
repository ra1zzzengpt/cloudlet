#include "connection_handler.hpp"
#include <array>
#include <iostream>

#include <cloudlet-protocol/recv/recv.hpp>

#include <cloudlet-protocol/error/protocol_error.hpp>

std::expected<void,Error> connection_handler(std::shared_ptr<Connection> connection, ConnectionController& connection_controller)
{
    std::array<std::byte,1024> buffer{};

    if (std::expected<std::size_t,ProtocolError> received = recvPart(connection->get_ssl(),std::span(buffer)); !received.has_value())
    {
        if (received.error().type == WouldBlock)
        {
            return {};
        }
        if (received.error().type == ConnectionClosed)
        {
            connection_controller.remove_connection(connection->get_connection_id());
            return {};
        }
        std::cout << received.error().to_string() << std::endl;
    } else
    {
        for (std::size_t i = 0; i < received.value(); ++i)
        {
            std::cout << std::hex << static_cast<int>(buffer[i]) << std::endl;
        }
    }

    connection_controller.remove_connection(connection->get_connection_id());
    return {};
}
