//
// Created by arch on 11/3/26.
//

#ifndef CLOUDLET_STORAGE_HPP
#define CLOUDLET_STORAGE_HPP
#include <cstdint>
#include <expected>
#include <expected>
#include <filesystem>
#include <fstream>

#include "../error/error.hpp"
#include <cloudlet-server/storage/domain/config.hpp>
#include "i_storage_gateway.hpp"


class Storage final : public IStorageGateway
{
public:
    Storage() = default;

    Storage(Storage&) = delete;
    Storage& operator=(Storage&) = delete;

    Storage(Storage&& other) noexcept;
    Storage& operator=(Storage&& other) noexcept;

    void set_path(std::string path) override;

    std::expected<void,Error> create_account_directory(std::uint32_t account_id) override;

    std::expected<std::ofstream, Error> create_and_open(std::uint32_t account_id, std::string path) override;

    std::expected<Config,Error> load_config() override;

    std::expected<void,Error> save_config(Config& config) override;
private:
    std::filesystem::path root_path_;
};


#endif //CLOUDLET_STORAGE_HPP
