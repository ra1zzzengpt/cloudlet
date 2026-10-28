#ifndef CLOUDLET_REGISTER_HPP
#define CLOUDLET_REGISTER_HPP
#include <functional>

#include "cloudlet-client/core/gateways/i_logging_gateway.hpp"
#include "cloudlet-client/core/gateways/i_logs_gateway.hpp"

class RegisterUC
{
public:
    RegisterUC(ILoggingGateway& logging_gateway /* todo add LogsGateway */);

    std::expected<void,CoreError> exec(std::string login, std::string password, std::function<void(Package&)>& callback);
private:
    ILoggingGateway& logging_gateway_;
};

#endif //CLOUDLET_REGISTER_HPP
