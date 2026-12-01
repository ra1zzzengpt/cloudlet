//
// Created by arch on 11/29/26.
//

#ifndef CLOUDLET_I_STORAGE_HPP
#define CLOUDLET_I_STORAGE_HPP

#include <expected>
#include <cloudlet-server/error/error.hpp>
#include <cstdint>
#include <cloudlet-server/storage/domain/config.hpp>

class IStorageGateway
{
public:
    IStorageGateway() = default;

    virtual ~IStorageGateway() = default;

    virtual void set_path(std::string path) = 0;

    virtual std::expected<void,Error> create_account_directory(std::uint32_t account_id) = 0;

    virtual std::expected<std::ofstream, Error> create_and_open(std::uint32_t account_id, std::string path) = 0;

    virtual std::expected<Config,Error> load_config() = 0;

    virtual std::expected<void,Error> save_config(Config& config) = 0;
};

#endif //CLOUDLET_I_STORAGE_HPP
