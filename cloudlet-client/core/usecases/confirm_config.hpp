//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_SET_CONFIG_HPP
#define CLOUDLET_SET_CONFIG_HPP
#include "cloudlet-client/core/gateways/i_configuration_gateway.hpp"
#include "cloudlet-client/core/gateways/i_logs_gateway.hpp"
#include "cloudlet-client/core/gateways/i_connection_gateway.hpp"
#include "cloudlet-client/core/gateways/i_logging_gateway.hpp"
#include "cloudlet-client/core/gateways/i_recv_gateway.hpp"


class ConfirmConfig
{
public:
    ConfirmConfig(IConfigurationGateway& configuration_gateway, ILogsGateway& logs_gateway, std::shared_ptr<IConnectionGateway> connection_gateway, ILoggingGateway& logging_gateway);

    std::expected<void,CoreError> exec(Config& config);
private:
    IConfigurationGateway& configuration_gateway_;
    ILogsGateway& logs_gateway_;
    std::shared_ptr<IConnectionGateway> connection_gateway_;
    // TODO TEMP ONLY FOR TEST!!! LOGGING GATEWAY CAN'T BE HERE
    ILoggingGateway& logging_gateway_;
};


#endif //CLOUDLET_SET_CONFIG_HPP
