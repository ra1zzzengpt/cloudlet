//
// Created by arch on 10/27/26.
//

#ifndef CLOUDLET_USER_HPP
#define CLOUDLET_USER_HPP

#include <cstdint>
#include <string>
#include <nlohmann/json.hpp>

#include <cloudlet-server/database/file_info.hpp>

struct User
{
    std::uint32_t id;
    std::string login;
    std::string password_string;
    std::vector<std::uint8_t> salt;
    std::vector<std::uint8_t> password_hash;
    bool admin;
    std::uintmax_t capacity;
    std::uintmax_t used_size;
    std::vector<FileInfo> file_infos;
};

inline void to_json_without_password(nlohmann::json& j, const User& u)
{
    j = nlohmann::json
    {
        {"id",u.id},
        {"login",u.login},
        {"admin",u.admin},
        {"capacity",u.capacity},
        {"used_size",u.used_size},
        {"file_infos",u.file_infos}
    };
}

inline void to_json(nlohmann::json& j, const User& u)
{
    j = nlohmann::json
    {
        {"id",u.id},
        {"login", u.login},
        {"salt", u.salt},
        {"password",u.password_hash},
        {"admin",u.admin},
        {"capacity", u.capacity},
        {"used_size",u.used_size},
        {"file_infos",u.file_infos}
    };
}

inline void from_json(const nlohmann::json& j, User& u)
{
    u.id = j.get<std::uint32_t>();
    u.login = j.get<std::string>();
    u.password_string = j.get<std::string>();
    u.admin = j.get<bool>();
    u.capacity = j.get<std::uintmax_t>();
    u.used_size = j.get<std::uintmax_t>();
    u.file_infos = j.get<std::vector<FileInfo>>();
}

#endif //CLOUDLET_USER_HPP
