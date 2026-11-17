//
// Created by arch on 11/3/26.
//

#include "storage.hpp"
#define CONFIG_PATH "config.json"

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

std::expected<Config, Error> Storage::load_config()
{
    std::string result;
    std::string line;
    std::ifstream ifs{CONFIG_PATH};
    if (!ifs.is_open())
    {
        return std::unexpected{Error{.type = FILE_NOT_FOUND, .message = "can't load config"}};
    }
    while (std::getline(ifs,line))
    {
        if (line.starts_with('#')) continue;
        result += line;
    }

    try
    {
        nlohmann::json json = nlohmann::json::parse(result);
        Config config = json;
        return json;
    } catch (nlohmann::json::exception& e)
    {
        return std::unexpected{Error{.type = PARSE_ERROR, .message = e.what()}};
    }
}

std::expected<void, Error> Storage::save_config(Config &config)
{
    std::ofstream ofs{CONFIG_PATH};
    if (!ofs.is_open())
    {
        return std::unexpected{Error{.type = CANT_OPEN_FILE, .message = "can't save config"}};
    }
    ofs << nlohmann::json(config).dump(4);
    return {};
}

void Storage::set_path(std::string path)
{
    root_path_ = path;
}
