#ifndef CLOUDLET_BYTES_CAST_HPP
#define CLOUDLET_BYTES_CAST_HPP
#include <span>
#include <expected>
#include <vector>
#include <cstring>

#include "cloudlet-protocol/error/protocol_error.hpp"

template <typename T>
std::span<const std::byte> asBytes(const T& value)
{
    return std::as_bytes(std::span{&value, 1});
}

template <typename T> std::span<std::byte> asWritableBytes(T& value)
{
    return std::as_writable_bytes(std::span{&value, 1});
}

template <typename T> std::expected<T,ProtocolError> fromBytes(const std::span<std::byte> bytes) noexcept
{
    if (sizeof(T) != bytes.size())
    {
        return std::unexpected{ProtocolError{.type = ProtocolErrorType::BytesCastError, .message = "bytes of casting does not match."}};
    }

    T value;

    std::memcpy(&value,bytes.data(),sizeof(T));

    return value;
}

std::vector<std::byte> stringToBytes(std::string& str);

std::string bytesToString(std::span<std::byte> bytes);

#endif //CLOUDLET_BYTES_CAST_HPP
