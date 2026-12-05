#ifndef CLOUDLET_STORAGE_CONTROLLER_HPP
#define CLOUDLET_STORAGE_CONTROLLER_HPP

#include <expected>
#include <iostream>

#include <cloudlet-client/core/domain/config.hpp>
#include <cloudlet-client/core/domain/error/core_error.hpp>
#include <cloudlet-client/core/gateways/i_configuration_gateway.hpp>
#include <cloudlet-client/core/gateways/i_local_storage_gateway.hpp>

class StorageController final : public IConfigurationGateway, public ILocalStorageGateway
{
public:
    explicit StorageController(const std::string &path_to_config);

    ~StorageController() override = default;

    StorageController(StorageController& other);
    StorageController& operator=(StorageController& other);

    StorageController(StorageController&& other) noexcept;
    StorageController& operator=(StorageController&& other) noexcept;

    std::expected<void,CoreError> load_config() override;

    std::expected<void,CoreError> save_config(Config& config) override;

    std::expected<std::ifstream,CoreError> open_ro(std::string path) override;

    std::expected<std::ofstream,CoreError> open_rw(std::string path) override;

    Config& get_config() override;

    bool config_has_defaults() override;
private:

    template <typename T> std::expected<T,CoreError> open_file(std::string path)
    {
        std::filesystem::path new_file_path = std::filesystem::current_path() / path;
        if (!std::filesystem::exists(new_file_path.parent_path()))
        {
            std::error_code ec;
            std::filesystem::create_directories(new_file_path.parent_path(),ec);
            if (ec)
            {
                return std::unexpected{CoreError::create(CoreErrorType::CANT_CREATE_DIRECTORIES, ec.message())};
            }
        }
        T filestream{new_file_path};
        if (!filestream.is_open())
        {
            return std::unexpected{CoreError::create(CoreErrorType::CANT_OPEN_FILE, "cant open file with path: " + std::string(path))};
        }
        return filestream;
    }

    std::string path_to_config_;
    Config config_;
};


#endif //CLOUDLET_STORAGE_CONTROLLER_HPP
