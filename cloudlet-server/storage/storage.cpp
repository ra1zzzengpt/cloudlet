//
// Created by arch on 11/3/26.
//

#include <cloudlet-server/storage/storage.hpp>

Storage::Storage(std::string config_path) : config_path_(config_path) { }

Storage::Storage(Storage &&other) noexcept
{
    root_path_ = std::move(other.root_path_);
}

Storage &Storage::operator=(Storage &&other) noexcept
{
    if (&other != this)
    {
        root_path_ = other.root_path_;
    }
    return *this;
}

std::expected<void, ServerError> Storage::create_account_directory(std::uint32_t account_id)
{
    std::filesystem::path account_dir_path = root_path_ / std::to_string(account_id);
    if (!std::filesystem::exists(account_dir_path))
    {
        std::error_code ec;
        std::filesystem::create_directories(account_dir_path,ec);
        if (ec)
        {
            throw ServerError::create(ErrType::CANT_CREATE_DIRECTORIES, ec.message());
        }
    }
    return {};
}

std::expected<Config, ServerError> Storage::load_config()
{
    std::string result;
    std::string line;
    std::ifstream ifs{config_path_};
    if (!ifs.is_open())
    {
        return std::unexpected{ServerError::create(ErrType::FILE_NOT_FOUND, "can't load config")};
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
        return std::unexpected{ServerError::create(ErrType::PARSE_ERROR, e.what())};
    }
}

std::expected<void, ServerError> Storage::save_config(Config &config)
{
    std::ofstream ofs{config_path_};
    if (!ofs.is_open())
    {
        return std::unexpected{ServerError::create(ErrType::CANT_OPEN_FILE, "can't save config")};
    }
    ofs << nlohmann::json(config).dump(4);
    return {};
}

void Storage::set_path(std::string path)
{
    root_path_ = path;
}

std::expected<File<std::ofstream>, ServerError> Storage::create_and_open(std::uint32_t account_id, std::string path)
{
    return open_file<std::ofstream>(account_id, path);
}


std::expected<File<std::ifstream>, ServerError> Storage::open_ro(std::uint32_t account_id, std::string path)
{
    return open_file<std::ifstream>(account_id,path);
}
