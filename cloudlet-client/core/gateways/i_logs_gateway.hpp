//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_I_LOGS_GATEWAY_HPP
#define CLOUDLET_I_LOGS_GATEWAY_HPP
#include <expected>

#include "cloudlet-client/core/domain/error/core_error.hpp"


// ------------------------- GATEWAY FOR LOGS ---------------------------------
// have 3 functions for put logs in logfile
// child object of whis gateway must have private field with path to logfile
//
// log_info/warn/err
class ILogsGateway
{
public:
    ILogsGateway() = default;

    virtual ~ILogsGateway() = default;

    virtual std::expected<void,CoreError> log_info(std::string message) = 0;

    virtual std::expected<void,CoreError> log_warn(std::string message) = 0;

    virtual std::expected<void,CoreError> log_err(std::string message) = 0;
};

#endif //CLOUDLET_I_LOGS_GATEWAY_HPP
