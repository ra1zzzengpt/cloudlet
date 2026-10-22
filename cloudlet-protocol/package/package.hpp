#ifndef CLOUDLET_PROTOCOL_PACKAGE_HPP
#define CLOUDLET_PROTOCOL_PACKAGE_HPP
#include <cstdint>
#include <vector>

enum PackageType : std::uint8_t
{
    Ping = 1,
    Pong = 2,
    Login = 3,
    Register = 4,
};

struct Package
{
    PackageType type;
    std::uint32_t id;
    std::vector<std::byte> data;
};

#endif