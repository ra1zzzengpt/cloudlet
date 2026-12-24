#ifndef CLOUDLET_AUTH_MODULE_HPP
#define CLOUDLET_AUTH_MODULE_HPP
#include "cloudlet-client/core/gateways/i_auth_gateway.hpp"
#include <functional>

#include "cloudlet-client/core/gateways/i_packages_queue_gateway.hpp"

class AuthModule : public IAuthGateway
{
public:
    explicit AuthModule(IPackagesQueueGateway& packages_queue_gateway);

    ~AuthModule() override = default;

    std::expected<void, CoreError> login(std::string login, std::string password, std::function<void(Package)>& callback) override;

    std::expected<void, CoreError> registration(std::string login, std::string password, std::function<void(Package)>& callback) override;

private:
    IPackagesQueueGateway& packages_queue_gateway_;
};

#endif //CLOUDLET_AUTH_MODULE_HPP
