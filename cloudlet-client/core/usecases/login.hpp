#ifndef CLOUDLET_LOGIN_HPP
#define CLOUDLET_LOGIN_HPP
#include <functional>

#include "cloudlet-client/core/gateways/i_logging_gateway.hpp"

class LoginUC
{
public:
    LoginUC(ILoggingGateway& logging_gateway /* todo add LogsGateway */);

    std::expected<void,CoreError> exec(std::string login, std::string password, std::function<void(Package&)>& callback);
private:
    ILoggingGateway& logging_gateway_;
};

#endif //CLOUDLET_LOGIN_HPP
