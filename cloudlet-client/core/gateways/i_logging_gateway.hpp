#ifndef CLOUDLET_I_LOGGING_GATEWAY_HPP
#define CLOUDLET_I_LOGGING_GATEWAY_HPP
#include <expected>
#include <string>

#include "cloudlet-client/core/domain/error/core_error.hpp"

class ILoggingGateway
{
public:
    ILoggingGateway() = default;

    virtual ~ILoggingGateway() = default;

    virtual std::expected<void,CoreError> login(std::string login, std::string password) = 0;

    virtual std::expected<void,CoreError> registration(std::string login, std::string password) = 0;
};

#endif //CLOUDLET_I_LOGGING_GATEWAY_HPP
