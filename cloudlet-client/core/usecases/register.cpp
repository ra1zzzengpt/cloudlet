#include <cloudlet-client/core/usecases/register.hpp>

RegisterUC::RegisterUC(IAuthGateway &logging_gateway, IConfigurationGateway& configuration_gateway,
    ILogsGateway& logs_gateway) :
logging_gateway_(logging_gateway),
configuration_gateway_(configuration_gateway),
logs_gateway_(logs_gateway)
{ }

std::expected<void, CoreError> RegisterUC::exec(std::string login, std::string password, bool remember, std::function<void(Package)> &callback)
{
    if (auto reg = logging_gateway_.registration(login, password,callback); !reg.has_value())
    {
        return std::unexpected{reg.error()};
    }
    if (remember)
    {
        Config config = configuration_gateway_.get_config();
        config.login = login;
        config.password = password;
        config.remember = remember;
        if (auto saved = configuration_gateway_.save_config(config); !saved.has_value())
        {
            return std::unexpected{saved.error()};
        }
    }

    return {};
}
