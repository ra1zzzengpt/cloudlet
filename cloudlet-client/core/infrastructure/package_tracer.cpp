#include "package_tracer.hpp"

#include <iostream>

#include "cloudlet-client/core/domain/error/core_error.hpp"
#include "cloudlet-protocol/parsers/protocol_parser.hpp"

PackageTracer::PackageTracer(IPackagesQueueGateway &queue_gateway) : queue_gateway_(queue_gateway) { }

PackageTracer::PackageTracer(PackageTracer &&other) noexcept : queue_gateway_(other.queue_gateway_) { }

PackageTracer &PackageTracer::operator=(PackageTracer &&other) noexcept
{
    if (&other != this)
    {
        queue_gateway_ = other.queue_gateway_;
    }
    return *this;
}

std::expected<void, CoreError> PackageTracer::trace(Package& package)
{
    if (auto request = queue_gateway_.get_response_callback(package.id); request.has_value())
    {
        (request.value())(package);
        queue_gateway_.remove_response_queue(package.id);
    }
    return {};
    // todo check another package type
}
