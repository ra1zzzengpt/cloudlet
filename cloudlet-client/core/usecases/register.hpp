#ifndef CLOUDLET_REGISTER_HPP
#define CLOUDLET_REGISTER_HPP
#include <functional>

#include <cloudlet-client/core/gateways/i_configuration_gateway.hpp>
#include <cloudlet-client/core/gateways/i_auth_gateway.hpp>
#include <cloudlet-client/core/gateways/i_logs_gateway.hpp>

class RegisterUC
{
public:
    RegisterUC(IAuthGateway& logging_gateway, IConfigurationGateway& configuration_gateway, ILogsGateway& logs_gateway);

    std::expected<void,CoreError> exec(std::string login, std::string password, bool remember, std::function<void(Package)>& callback);
private:
    IAuthGateway& logging_gateway_;
    IConfigurationGateway& configuration_gateway_;
    ILogsGateway& logs_gateway_;
};

#endif //CLOUDLET_REGISTER_HPP
