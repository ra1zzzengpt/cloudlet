//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_SET_CONFIG_HPP
#define CLOUDLET_SET_CONFIG_HPP
#include "cloudlet-client/core/gateways/i_configuration_gateway.hpp"
#include "cloudlet-client/core/gateways/i_logs_gateway.hpp"
#include "cloudlet-client/core/gateways/i_server_gateway.hpp"


class ConfirmConfig
{
public:
    ConfirmConfig(IConfigurationGateway& configuration_gateway, ILogsGateway& logs_gateway, IServerGateway& server_gateway);

    std::expected<void,CoreError> exec(Config& config);
private:
    IConfigurationGateway& configuration_gateway_;
    ILogsGateway& logs_gateway_;
    IServerGateway& server_gateway_;
};


#endif //CLOUDLET_SET_CONFIG_HPP
