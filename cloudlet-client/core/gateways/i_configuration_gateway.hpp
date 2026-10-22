//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_I_CONFIGURATION_GATEWAY_HPP
#define CLOUDLET_I_CONFIGURATION_GATEWAY_HPP
#include <expected>

#include "cloudlet-client/core/domain/config.hpp"
#include "cloudlet-client/core/domain/error/core_error.hpp"

class IConfigurationGateway
{
public:
    IConfigurationGateway() = default;

    virtual ~IConfigurationGateway() = default;

    virtual std::expected<void,CoreError> load_config() = 0;

    virtual std::expected<void,CoreError> save_config(Config& config) = 0;

    virtual Config& get_config() = 0;

    virtual bool config_has_defaults() = 0;
};

#endif //CLOUDLET_I_CONFIGURATION_GATEWAY_HPP
