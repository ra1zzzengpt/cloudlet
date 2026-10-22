//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_I_SERVER_GATEWAY_HPP
#define CLOUDLET_I_SERVER_GATEWAY_HPP
#include <expected>

#include "cloudlet-client/core/domain/error/core_error.hpp"

class IServerGateway
{
public:
    IServerGateway() = default;

    virtual ~IServerGateway() = default;

    virtual std::expected<void,CoreError> connect(std::string path_to_CA_file, std::string ip_address, std::uint16_t host) = 0;

    virtual std::expected<void,CoreError> disconnect() = 0;
};

#endif //CLOUDLET_I_SERVER_GATEWAY_HPP
