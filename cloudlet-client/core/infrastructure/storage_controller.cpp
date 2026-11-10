//
// Created by devnull on 22.10.2026.
//

#include "storage_controller.hpp"

#include <fstream>

StorageController::StorageController(const std::string &path_to_config) : path_to_config_(path_to_config), config_(Config::defaults()) { }

StorageController::StorageController(StorageController &other)
{
    path_to_config_ = other.path_to_config_;
    config_ = other.config_;
}

StorageController &StorageController::operator=(StorageController &other)
{
    if (&other != this)
    {
        path_to_config_ = other.path_to_config_;
        config_ = other.config_;
    }
    return *this;
}

StorageController::StorageController(StorageController &&other) noexcept
{
    path_to_config_ = other.path_to_config_;
    config_ = std::move(other.config_);
}

StorageController &StorageController::operator=(StorageController &&other) noexcept
{
    if (&other != this)
    {
        path_to_config_ = other.path_to_config_;
        config_ = std::move(other.config_);
    }
    return *this;
}

std::expected<void, CoreError> StorageController::load_config()
{
    std::ifstream ifile(path_to_config_);
    if (!ifile.is_open())
    {
        // todo can be error
        config_ = Config::defaults();
        return {};
    }

    std::string content;
    std::string line;
    while (std::getline(ifile, line))
    {
        content.append(line);
    }

    try
    {
        config_ = nlohmann::json::parse(content);
    } catch (CoreError& e)
    {
        return std::unexpected{e};
    }

    return {};
}

std::expected<void, CoreError> StorageController::save_config(Config &config)
{
    if (!std::filesystem::exists(path_to_config_))
    {
        std::error_code ec;
        std::filesystem::create_directories(std::filesystem::path(path_to_config_).parent_path(),ec);
        if (ec)
        {
            return std::unexpected{CoreError{.type = CANT_CREATE_DIRECTORIES, .message = "can't create directories for configuration file."}};
        }
    }

    std::ofstream ofs(path_to_config_);
    if (!ofs.is_open())
    {
        return std::unexpected{CoreError{.type = CANT_OPEN_FILE, .message = "can't open config."}};
    }
    try
    {
        ofs << nlohmann::json(config).dump(4);
    } catch (CoreError& e)
    {
        return std::unexpected{e};
    }
    config_ = config;
    return {};
}

Config& StorageController::get_config()
{
    return config_;
}

bool StorageController::config_has_defaults()
{
    return config_.server_host == 0 || config_.server_ip_address.empty() || config_.path_to_CA.empty();
}
