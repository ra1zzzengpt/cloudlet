#include "login.hpp"

LoginUC::LoginUC(ILoggingGateway& logging_gateway) : logging_gateway_(logging_gateway) {}

std::expected<void, CoreError> LoginUC::exec(std::string login, std::string password)
{
    if (auto logged = logging_gateway_.login(login,password); !logged.has_value())
    {
        return std::unexpected{logged.error()};
    }

    return {};
}
