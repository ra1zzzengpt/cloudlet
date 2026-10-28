//
// Created by arch on 10/29/26.
//

#ifndef CLOUDLET_PACKAGE_TRACER_HPP
#define CLOUDLET_PACKAGE_TRACER_HPP

#include <expected>
#include <span>
#include <cloudlet-client/core/gateways/i_package_tracer.hpp>

#include "cloudlet-client/core/domain/error/core_error.hpp"
#include "cloudlet-client/core/gateways/i_requests_queue_gateway.hpp"

class PackageTracer final : public IPackageTracer
{
public:
    explicit PackageTracer(IRequestsQueueGateway& queue_gateway /* todo add hardcoded tracer-callbacks for new tcp packages */);

    PackageTracer(PackageTracer&) = delete;
    PackageTracer& operator=(PackageTracer&) = delete;

    PackageTracer(PackageTracer&& other) noexcept;
    PackageTracer& operator=(PackageTracer&& other) noexcept;

    std::expected<void, CoreError> trace(std::span<std::byte> bytes) override;
private:
    IRequestsQueueGateway& queue_gateway_;
};


#endif //CLOUDLET_PACKAGE_TRACER_HPP
