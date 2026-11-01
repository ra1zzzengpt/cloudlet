#ifndef CLOUDLET_PROTOCOL_PACKAGE_HPP
#define CLOUDLET_PROTOCOL_PACKAGE_HPP
#include <cstdint>
#include <string>
#include <vector>
#include <cloudlet-protocol/package/package_type.hpp>

constexpr std::uint64_t MINIMUM_PAYLOAD_SIZE = sizeof(std::uint8_t) + sizeof(std::uint32_t);
// 40 Gb
constexpr std::uint64_t MAXIMUM_PAYLOAD_SIZE = 42'949'672'960;

constexpr std::uint64_t MAXIMUM_UNAUTH_PAYLOAD_SIZE = 2'097'152;

constexpr std::uint64_t MAXIMUM_HEADER_SIZE = 2'097'152;

struct Package
{
    PackageType type;
    std::uint32_t id;
    std::vector<std::byte> data;

    static Package create(PackageType type, std::uint32_t id, std::vector<std::byte> data)
    {
        return Package{type,id,data};
    }
    static Package create(PackageType type, std::uint32_t id)
    {
        return Package{type,id};
    }
};

#endif