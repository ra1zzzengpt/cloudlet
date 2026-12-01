//
// Created by arch on 10/27/26.
//

#ifndef CLOUDLET_USER_HPP
#define CLOUDLET_USER_HPP

#include <cstdint>
#include <string>
#include <nlohmann/json.hpp>

struct User
{
    std::uint32_t id;
    std::string login;
    std::string password;
    bool admin;
    std::uintmax_t size;
    std::uintmax_t used_size;
};

inline void to_json_without_password(nlohmann::json& j, const User& u)
{
    j = nlohmann::json
    {
        {"id",u.id},
        {"login",u.login},
        {"admin",u.admin},
        {"size",u.size},
        {"used_size",u.used_size}
    };
}

inline void to_json(nlohmann::json& j, const User& u)
{
    j = nlohmann::json
    {
        {"id",u.id},
        {"login", u.login},
        {"password",u.password},
        {"admin",u.admin},
        {"size", u.size},
        {"used_size",u.used_size},
    };
}

inline void from_json(const nlohmann::json& j, User& u)
{
    u.id = j.get<std::uint32_t>();
    u.login = j.get<std::string>();
    u.password = j.get<std::string>();
    u.admin = j.get<bool>();
    u.size = j.get<std::uintmax_t>();
    u.used_size = j.get<std::uintmax_t>();
}

#endif //CLOUDLET_USER_HPP
