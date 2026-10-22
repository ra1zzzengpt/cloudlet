#ifndef CLOUDLET_STORAGE_CONTROLLER_HPP
#define CLOUDLET_STORAGE_CONTROLLER_HPP

#include <expected>

#include "cloudlet-client/core/domain/config.hpp"
#include "cloudlet-client/core/domain/error/core_error.hpp"
#include "cloudlet-client/core/gateways/i_configuration_gateway.hpp"

class StorageController final : public IConfigurationGateway
{
public:
    StorageController(const std::string &path_to_config);

    std::expected<void,CoreError> load_config() override;

    std::expected<void,CoreError> save_config(Config& config) override;

    Config& get_config() override;

    bool config_has_defaults() override;
private:
    std::string path_to_config_;
    Config config_;
};


#endif //CLOUDLET_STORAGE_CONTROLLER_HPP
