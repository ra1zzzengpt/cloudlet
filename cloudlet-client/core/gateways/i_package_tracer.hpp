//
// Created by arch on 10/29/26.
//

#ifndef CLOUDLET_I_PACKAGE_TRACER_HPP
#define CLOUDLET_I_PACKAGE_TRACER_HPP
#include <cloudlet-protocol/package/package.hpp>
#include <expected>
#include <cloudlet-client/core/domain/error/core_error.hpp>
#include <span>

class IPackageTracer
{
public:
    IPackageTracer() = default;

    virtual ~IPackageTracer() = default;

    virtual std::expected<void, CoreError> trace(std::span<std::byte> bytes) = 0;
};

#endif //CLOUDLET_I_PACKAGE_TRACER_HPP
