#include <cloudlet-client/core/usecases/login.hpp>

LoginUC::LoginUC(IAuthGateway& logging_gateway, IConfigurationGateway& configuration_gateway,
    ILogsGateway& logs_gateway) :
logging_gateway_(logging_gateway),
configuration_gateway_(configuration_gateway),
logs_gateway_(logs_gateway)
{}

std::expected<void, CoreError> LoginUC::exec(std::string login, std::string password, bool remember, std::function<void(Package)>& callback)
{
    if (auto logged = logging_gateway_.login(login,password,callback); !logged.has_value())
    {
        return std::unexpected{logged.error()};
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
