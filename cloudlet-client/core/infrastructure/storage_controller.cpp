//
// Created by devnull on 22.10.2026.
//

#include "storage_controller.hpp"

#include <fstream>

StorageController::StorageController(const std::string &path_to_config) : path_to_config_(path_to_config), config_(Config::defaults()) { }

std::expected<void, CoreError> StorageController::load_config()
{
    std::ifstream ifile(path_to_config_);
    if (!ifile.is_open())
    {
        // can be error
        config_ = Config::defaults();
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
    std::ofstream ofs(path_to_config_);
    if (!ofs.is_open())
    {
        return std::unexpected{CoreError{.type = CantOpenFile, .message = "can't open config."}};
    }
    try
    {
        ofs << nlohmann::json(config).dump();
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
