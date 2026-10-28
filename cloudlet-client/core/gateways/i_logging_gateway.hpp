#ifndef CLOUDLET_I_LOGGING_GATEWAY_HPP
#define CLOUDLET_I_LOGGING_GATEWAY_HPP
#include <expected>
#include <string>

#include "cloudlet-client/core/domain/error/core_error.hpp"
#include <cloudlet-protocol/package/package.hpp>

class ILoggingGateway
{
public:
    ILoggingGateway() = default;

    virtual ~ILoggingGateway() = default;

    virtual std::expected<void,CoreError> login(std::string login, std::string password, std::function<void(Package&)>& callback) = 0;

    virtual std::expected<void,CoreError> registration(std::string login, std::string password, std::function<void(Package&)>& callback) = 0;

    // todo temp
    virtual void start_handle_connection() = 0;
};

#endif //CLOUDLET_I_LOGGING_GATEWAY_HPP
