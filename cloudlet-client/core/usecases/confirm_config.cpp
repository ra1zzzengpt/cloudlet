#include "confirm_config.hpp"

#include <iostream>

#include "cloudlet-client/core/gateways/i_logging_gateway.hpp"

ConfirmConfig::ConfirmConfig(IConfigurationGateway &configuration_gateway, ILogsGateway &logs_gateway, std::shared_ptr<IConnectionGateway> connection_gateway, ILoggingGateway& logging_gateway) : configuration_gateway_(configuration_gateway), logs_gateway_(logs_gateway), connection_gateway_(connection_gateway), logging_gateway_(logging_gateway) { }

std::expected<void, CoreError> ConfirmConfig::exec(Config& config)
{
    // todo apply logging

    if (auto saved = configuration_gateway_.save_config(config); !saved.has_value())
    {
        return std::unexpected{saved.error()};
    }

    if (auto connected = connection_gateway_->connect(configuration_gateway_.get_config().path_to_CA,configuration_gateway_.get_config().server_ip_address,configuration_gateway_.get_config().server_host); !connected.has_value())
    {
        return std::unexpected{connected.error()};
    }

    logging_gateway_.start_handle_connection();

    return {};
}
