//
// Created by arch on 11/3/26.
//

#include "storage.hpp"

Storage::Storage(std::string path)
{
    root_path_ = path;
    if (!std::filesystem::exists(root_path_))
    {
        std::error_code ec;
        std::filesystem::create_directories(root_path_,ec);
        if (ec)
        {
            throw Error{.type = CANT_CREATE_DIRECTORIES, .message = ec.message()};
        }
    }
}

std::expected<void, Error> Storage::create_account_directory(std::uint32_t account_id)
{
    std::filesystem::path account_dir_path = root_path_ / std::to_string(account_id);
    if (!std::filesystem::exists(account_dir_path))
    {
        std::error_code ec;
        std::filesystem::create_directories(account_dir_path,ec);
        if (ec)
        {
            throw Error{.type = CANT_CREATE_DIRECTORIES, .message = ec.message()};
        }
    }
    return {};
}
