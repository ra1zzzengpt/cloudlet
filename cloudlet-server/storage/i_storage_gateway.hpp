//
// Created by arch on 11/29/26.
//

#ifndef CLOUDLET_I_STORAGE_HPP
#define CLOUDLET_I_STORAGE_HPP

#include <expected>
#include <cloudlet-server/error/server_error.hpp>
#include <cstdint>
#include <cloudlet-server/storage/domain/config.hpp>
#include <cloudlet-server/storage/domain/file.hpp>

class IStorageGateway
{
public:
    IStorageGateway() = default;

    virtual ~IStorageGateway() = default;

    virtual void set_path(std::string path) = 0;

    virtual std::expected<void, ServerError> create_account_directory(std::uint32_t account_id) = 0;

    virtual std::expected<File<std::ofstream>, ServerError> create_and_open(std::uint32_t account_id, std::string path) = 0;

    virtual std::expected<File<std::ifstream>, ServerError> open_ro(std::uint32_t account_id, std::string path) = 0;

    virtual std::expected<Config, ServerError> load_config() = 0;

    virtual std::expected<void, ServerError> save_config(Config& config) = 0;
};

#endif //CLOUDLET_I_STORAGE_HPP
