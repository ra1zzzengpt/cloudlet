#include <cloudlet-protocol/utils/bytes_cast.hpp>

#include <cstring>

#include <cloudlet-protocol/package/package.hpp>

std::vector<std::byte> stringToBytes(std::string& str)
{
    auto res = std::as_writable_bytes(std::span{str.data(),str.size()});
    return {res.begin(),res.end()};
}

std::string bytesToString(std::span<const std::byte> bytes)
{
    return std::string{reinterpret_cast<const char*>(bytes.data()),bytes.size()};
}