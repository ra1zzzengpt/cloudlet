//
// Created by arch on 10/29/26.
//

#ifndef CLOUDLET_I_CONNECTION_GATEWAY_HPP
#define CLOUDLET_I_CONNECTION_GATEWAY_HPP

#include <expected>
#include <string>
#include <cloudlet-client/core/domain/error/core_error.hpp>

#include "i_local_storage_gateway.hpp"
#include "i_package_tracer.hpp"
#include "i_packages_queue_gateway.hpp"
#include "cloudlet-client/core/infrastructure/storage_controller.hpp"

class IConnectionGateway : public std::enable_shared_from_this<IConnectionGateway>
{
public:
    IConnectionGateway() = default;

    virtual ~IConnectionGateway() = default;

    virtual std::expected<void,CoreError> connect(std::string& path_to_CA_file, std::string& ip_address, std::uint16_t host) = 0;

    virtual std::expected<void,CoreError> send(IPackagesQueueGateway& requests_queue) = 0;

    virtual std::expected<void,CoreError> recv(IPackageTracer& package_tracer, StorageController& storage_gateway) = 0;
};

#endif //CLOUDLET_I_CONNECTION_GATEWAY_HPP
