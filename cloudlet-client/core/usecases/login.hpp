#ifndef CLOUDLET_LOGIN_HPP
#define CLOUDLET_LOGIN_HPP
#include "cloudlet-client/core/gateways/i_logging_gateway.hpp"

class LoginUC
{
public:
    LoginUC(ILoggingGateway& logging_gateway);

    std::expected<void,CoreError> exec(std::string login, std::string password);
private:
    ILoggingGateway& logging_gateway_;
};

#endif //CLOUDLET_LOGIN_HPP
