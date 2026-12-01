//
// Created by arch on 11/27/26.
//

#ifndef CLOUDLET_I_DATABASE_GATEWAY_HPP
#define CLOUDLET_I_DATABASE_GATEWAY_HPP

#include <expected>
#include <optional>
#include <cloudlet-server/error/error.hpp>
#include <cloudlet-server/database/user.hpp>

#include "file_info.hpp"

class IDatabaseGateway
{
public:
    IDatabaseGateway() = default;

    virtual ~IDatabaseGateway() = default;

    virtual std::expected<User,Error> addUser(std::string login, std::string password) = 0;

    virtual std::expected<std::optional<User>,Error> getByLogin(std::string login) = 0;

    virtual std::expected<FileInfo,Error> addFile(std::uint32_t user_id, std::uintmax_t size, std::string path) = 0;

    virtual std::expected<std::optional<User>,Error> getById(std::uint32_t) = 0;
};

#endif //CLOUDLET_I_DATABASE_GATEWAY_HPP
