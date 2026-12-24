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

#include "cloudlet-client/core/gateways/i_io_network_gateway.hpp"

// TODO in next update networkController use ONLY network thread
class IONetworkModule final : public IIONetworkGateway
{
public:
    IONetworkModule(std::shared_ptr<Connection> connection, IPackagesQueueGateway& requests_queue_gateway,
        IPackageTracer& package_tracer, ILocalStorageGateway& local_storage_gateway,
        std::function<void(std::string)>& error_callback);

    ~IONetworkModule() override;

    IONetworkModule(IONetworkModule&) = delete;
    IONetworkModule& operator=(IONetworkModule&) = delete;

    IONetworkModule(IONetworkModule&& other) noexcept;
    IONetworkModule& operator=(IONetworkModule&& other) noexcept;

    void start_handle_connection() override;

    void wake_up() override;

private:
    std::shared_ptr<Connection> connection_;
    // todo add global callback for any network error

    std::int32_t wake_fd_;
    std::array<pollfd,2> pfd_;
    IPackagesQueueGateway& requestQueue_;
    IPackageTracer& packageTracer_;
    ILocalStorageGateway& local_storage_gateway_;
    std::jthread worker_thread_;
    std::function<void(std::string)>& error_callback_;
};

#endif //CLOUDLET_NETWORK_CONTROLLER_HPP
