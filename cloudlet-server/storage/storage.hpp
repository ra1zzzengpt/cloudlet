//
// Created by arch on 11/3/26.
//

#ifndef CLOUDLET_STORAGE_HPP
#define CLOUDLET_STORAGE_HPP
#include <cstdint>
#include <expected>
#include <filesystem>
#include <fstream>

#include <cloudlet-server/error/server_error.hpp>
#include <cloudlet-server/storage/domain/config.hpp>
#include <cloudlet-server/storage/i_storage_gateway.hpp>
#include <cloudlet-server/storage/domain/file.hpp>


class Storage final : public IStorageGateway
{
public:
    explicit Storage(std::string config_path);

    Storage(Storage&) = delete;
    Storage& operator=(Storage&) = delete;

    Storage(Storage&& other) noexcept;
    Storage& operator=(Storage&& other) noexcept;

    void set_path(std::string path) override;

    std::expected<void, ServerError> create_account_directory(std::uint32_t account_id) override;

    std::expected<File<std::ofstream>, ServerError> create_and_open(std::uint32_t account_id, std::string path) override;

    std::expected<File<std::ifstream>, ServerError> open_ro(std::uint32_t account_id, std::string path) override;

    std::expected<Config, ServerError> load_config() override;

    std::expected<void, ServerError> save_config(Config& config) override;
private:
    std::filesystem::path config_path_;

    std::filesystem::path root_path_;

    template <typename T> std::expected<File<T>, ServerError> open_file(std::uint32_t account_id, std::string path)
    {
        std::filesystem::path new_file_path = root_path_ / std::to_string(account_id) / path;
        if (!std::filesystem::exists(new_file_path.parent_path()))
        {
            std::error_code ec;
            std::filesystem::create_directories(new_file_path.parent_path(),ec);
            if (ec)
            {
                throw ServerError::create(ErrType::CANT_CREATE_DIRECTORIES, ec.message());
            }
        }
        File<T> file;
        file.fstream = T{new_file_path};
        file.path = new_file_path;
        if (!file.fstream.is_open())
        {
            return std::unexpected{ServerError::create(ErrType::CANT_OPEN_FILE, "cant open file with path: " + std::string(root_path_.c_str()))};
        }
        return file;
    }
};


#endif //CLOUDLET_STORAGE_HPP
