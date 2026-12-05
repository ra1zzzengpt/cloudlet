//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_CONFIG_HPP
#define CLOUDLET_CONFIG_HPP
#include <cstdint>
#include <string>
#include <nlohmann/json.hpp>

#include <cloudlet-client/core/domain/error/core_error.hpp>


struct Config
{
    std::string server_ip_address;
    std::uint16_t server_host;
    std::string path_to_CA;

    bool remember;

    std::string login;
    std::string password; // todo future password_hash

    static Config defaults()
    {
        return Config{};
    }

    bool operator==(const Config &) const = default;
};

inline void to_json(nlohmann::json& json, const Config& config)
{
    json = nlohmann::json{
        {"server_ip_address",config.server_ip_address},
        {"server_host",config.server_host},
        {"path_to_CA",config.path_to_CA},
        {"remember",config.remember},
        {"login",config.login},
        {"password",config.password}
    };
}

inline void from_json(const nlohmann::json& json, Config& config)
{
    try
    {
        config.server_ip_address = json.at("server_ip_address");
        config.server_host = json.at("server_host");
        config.path_to_CA = json.at("path_to_CA");
        config.remember = json.at("remember");
        if (config.remember)
        {
            config.login = json.at("login");
            config.password = json.at("password");
        }
    } catch (const nlohmann::json::exception& e)
    {
        throw CoreError::create(CoreErrorType::JSON_PARSE_ERROR, e.what());
    }
}


#endif //CLOUDLET_CONFIG_HPP
