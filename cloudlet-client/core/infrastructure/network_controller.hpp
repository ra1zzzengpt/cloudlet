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

#include <cloudlet-client/core/domain/error/core_error.hpp>
#include <cloudlet-client/core/gateways/i_auth_gateway.hpp>
#include <cloudlet-client/core/gateways/i_package_tracer.hpp>
#include <cloudlet-client/core/gateways/i_packages_queue_gateway.hpp>
#include <cloudlet-protocol/package/package.hpp>
#include <cloudlet-client/core/network/domain/connection.hpp>

// TODO in next update networkController use ONLY network thread
class NetworkController final : public IAuthGateway
{
public:
    NetworkController(std::shared_ptr<Connection> connection, IPackagesQueueGateway& requests_queue_gateway, IPackageTracer& package_tracer, ILocalStorageGateway& local_storage_gateway);

    ~NetworkController();

    NetworkController(NetworkController&) = delete;
    NetworkController& operator=(NetworkController&) = delete;

    NetworkController(NetworkController&& other) noexcept;
    NetworkController& operator=(NetworkController&& other) noexcept;

    std::expected<void, CoreError> login(std::string login, std::string password, std::function<void(Package)>& callback) override;

    std::expected<void, CoreError> registration(std::string login, std::string password, std::function<void(Package)>& callback) override;

    void start_handle_connection();

    void wake_up();

private:
    std::shared_ptr<Connection> connection_;
    // todo add global callback for any network error

    std::int32_t wake_fd_;
    std::array<pollfd,2> pfd_;
    std::uint32_t takeNextID();
    std::int32_t lastRequestID_{0};
    IPackagesQueueGateway& requestQueue_;
    IPackageTracer& packageTracer_;
    ILocalStorageGateway& local_storage_gateway_;
    std::jthread worker_thread_;
};

#endif //CLOUDLET_NETWORK_CONTROLLER_HPP
