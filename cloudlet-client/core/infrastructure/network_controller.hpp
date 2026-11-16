#ifndef CLOUDLET_NETWORK_CONTROLLER_HPP
#define CLOUDLET_NETWORK_CONTROLLER_HPP
#include <cstdint>
#include <expected>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <unordered_map>
#include <openssl/types.h>
#include <cloudlet-client/core/network/domain/socket.hpp>
#include <sys/poll.h>

#include "cloudlet-client/core/domain/error/core_error.hpp"
#include "cloudlet-client/core/gateways/i_logging_gateway.hpp"
#include "cloudlet-client/core/gateways/i_package_tracer.hpp"
#include "cloudlet-client/core/gateways/i_packages_queue_gateway.hpp"
#include "cloudlet-protocol/package/package.hpp"
#include "cloudlet-client/core/network/domain/connection.hpp"

class NetworkController final : public ILoggingGateway
{
public:
    NetworkController(std::shared_ptr<Connection> connection, IPackagesQueueGateway& requests_queue_gateway, IPackageTracer& package_tracer, StorageController storage_controller);

    ~NetworkController();

    NetworkController(NetworkController&) = delete;
    NetworkController& operator=(NetworkController&) = delete;

    NetworkController(NetworkController&& other) noexcept;
    NetworkController& operator=(NetworkController&& other) noexcept;

    std::expected<void, CoreError> login(std::string login, std::string password, std::function<void(Package&)>& callback) override;

    std::expected<void, CoreError> registration(std::string login, std::string password, std::function<void(Package&)>& callback) override;

    // todo here will be more network operations

    void start_handle_connection() override;

    void wake_up();

private:
    std::shared_ptr<Connection> connection_;

    std::int32_t wake_fd_;
    std::array<pollfd,2> pfd_;
    std::uint32_t takeNextID();
    std::int32_t lastRequestID_{0};
    IPackagesQueueGateway& requestQueue_;
    IPackageTracer& packageTracer_;
    StorageController& storageController_;
    std::jthread worker_thread_;
    // todo std::unordered_map<std::uint32_t,std::function<void(Package& package)>> queue_{};
};

#endif //CLOUDLET_NETWORK_CONTROLLER_HPP
