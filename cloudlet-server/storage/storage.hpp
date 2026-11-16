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


class Storage final
{
public:
    Storage() = default;

    void set_path(std::string path);

    std::expected<void,Error> create_account_directory(std::uint32_t account_id);

    template <typename T> std::expected<T, Error> create_and_open(std::uint32_t account_id, std::string path)
    {
        std::filesystem::path new_file_path = root_path_ / std::to_string(account_id) / path;
        if (!std::filesystem::exists(new_file_path.parent_path()))
        {
            std::error_code ec;
            std::filesystem::create_directories(new_file_path.parent_path(),ec);
            if (ec)
            {
                throw Error{.type = CANT_CREATE_DIRECTORIES, .message = ec.message()};
            }
        }
        T filestream{new_file_path};
        if (!filestream.is_open())
        {
            return std::unexpected{Error{.type = CANT_OPEN_FILE, .message = "cant open file with path: " + std::string(root_path_.c_str())}};
        }
        return filestream;
    }

    std::expected<Config,Error> load_config();

    std::expected<void,Error> save_config(Config& config);
private:
    std::filesystem::path root_path_;
};


#endif //CLOUDLET_STORAGE_HPP
