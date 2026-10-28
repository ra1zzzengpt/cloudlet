#include "register.hpp"

RegisterUC::RegisterUC(ILoggingGateway &logging_gateway) : logging_gateway_(logging_gateway) { }

std::expected<void, CoreError> RegisterUC::exec(std::string login, std::string password, std::function<void(Package &)> &callback)
{
    if (auto reg = logging_gateway_.registration(login, password,callback); !reg.has_value())
    {
        return std::unexpected{reg.error()};
    }

    return {};
}
