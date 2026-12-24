//
// Created by arch on 11/27/26.
//

#ifndef CLOUDLET_I_DATABASE_GATEWAY_HPP
#define CLOUDLET_I_DATABASE_GATEWAY_HPP

#include <expected>
#include <optional>
#include <cloudlet-server/error/server_error.hpp>
#include <cloudlet-server/database/user.hpp>

#include <cloudlet-server/database/file_info.hpp>

class IDatabaseGateway
{
public:
    IDatabaseGateway() = default;

    virtual ~IDatabaseGateway() = default;

    virtual std::expected<User, ServerError> addUser(std::string login, std::vector<std::uint8_t> salt, std::vector<std::uint8_t> password_hash) = 0;

    virtual std::expected<std::optional<User>, ServerError> getByLogin(std::string login) = 0;

    virtual std::expected<FileInfo, ServerError> addFile(std::uint32_t user_id, std::uintmax_t size, std::string path) = 0;

    virtual std::expected<std::optional<User>, ServerError> getById(std::uint32_t) = 0;

    virtual std::expected<bool, ServerError> hasUserPermissionsToFile(std::uint32_t user_id, std::string path) = 0;
};

#endif //CLOUDLET_I_DATABASE_GATEWAY_HPP
