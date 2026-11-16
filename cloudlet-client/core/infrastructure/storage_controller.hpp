#ifndef CLOUDLET_STORAGE_CONTROLLER_HPP
#define CLOUDLET_STORAGE_CONTROLLER_HPP

#include <expected>

#include "cloudlet-client/core/domain/config.hpp"
#include "cloudlet-client/core/domain/error/core_error.hpp"
#include "cloudlet-client/core/gateways/i_configuration_gateway.hpp"

class StorageController final : public IConfigurationGateway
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

    template <typename T> std::expected<T,CoreError> create_and_open(std::string path)
    {
        std::filesystem::path new_file_path = path;
        if (!std::filesystem::exists(new_file_path.parent_path()))
        {
            std::error_code ec;
            std::filesystem::create_directories(new_file_path.parent_path(),ec);
            if (ec)
            {
                return std::unexpected{CoreError{.type = CANT_CREATE_DIRECTORIES, .message = ec.message()}};
            }
        }
        T filestream{new_file_path};
        if (!filestream.is_open())
        {
            return std::unexpected{CoreError{.type = CANT_OPEN_FILE, .message = "cant open file with path: " + std::string(path)}};
        }
        return filestream;
    }

    Config& get_config() override;

    bool config_has_defaults() override;
private:
    std::string path_to_config_;
    Config config_;
};


#endif //CLOUDLET_STORAGE_CONTROLLER_HPP
