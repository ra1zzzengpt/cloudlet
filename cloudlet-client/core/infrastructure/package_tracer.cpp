#include "package_tracer.hpp"

#include <iostream>

#include "cloudlet-client/core/domain/error/core_error.hpp"
#include "cloudlet-protocol/parsers/protocol_parser.hpp"

PackageTracer::PackageTracer(IRequestsQueueGateway &queue_gateway) : queue_gateway_(queue_gateway) { }

PackageTracer::PackageTracer(PackageTracer &&other) noexcept : queue_gateway_(other.queue_gateway_) { }

PackageTracer &PackageTracer::operator=(PackageTracer &&other) noexcept
{
    if (&other != this)
    {
        queue_gateway_ = other.queue_gateway_;
    }
    return *this;
}

std::expected<void, CoreError> PackageTracer::trace(std::span<std::byte> data)
{
    auto package = decode_package(data);
    if (!package.has_value())
    {
        std::cout << package.error().message << std::endl;
        return std::unexpected{CoreError{.type = ParsePackageError, .message = "cant parse package."}};
    }

    if (auto request = queue_gateway_.get_response_callback(package.value().id); request.has_value())
    {
        (request.value())(package.value());
        queue_gateway_.remove_response_queue(package.value().id);
    }
    return {};
    // todo check another package type
}
