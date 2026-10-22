#include "protocol_parser.hpp"
#include <utils/bytes_cast.hpp>
std::expected<std::vector<std::byte>,ProtocolError> encode_package(const Package& package)
{
    std::vector<std::byte> bytes{};

    std::span<const std::byte> type_bytes = asBytes(static_cast<std::uint8_t>(package.type));
    std::span<const std::byte> id_bytes = asBytes(package.id);

    bytes.insert(bytes.end(), type_bytes.begin(), type_bytes.end());
    bytes.insert(bytes.end(), id_bytes.begin(), id_bytes.end());
    bytes.insert(bytes.end(), package.data.begin(), package.data.end());
    return bytes;
}

std::expected<Package,ProtocolError> decode_package(const std::span<std::byte>& bytes)
{
    if (bytes.empty())
    {
        return std::unexpected{ProtocolError{.type = ParsePackageError, .message = "parsing bytes are empty."}};
    }

    Package package;

    package.type = static_cast<PackageType>(bytes.front());

    if (auto raw_id = fromBytes<std::uint32_t>(std::span{bytes.begin() + 1, sizeof(std::uint32_t)}); !raw_id.has_value())
    {
        return std::unexpected{raw_id.error()};
    } else
    {
        package.id = raw_id.value();
    }

    if (bytes.size() > sizeof(std::uint32_t) + sizeof(std::uint8_t))
    {
        package.data.insert(package.data.end(), bytes.begin() + sizeof(std::uint32_t) + sizeof(std::uint8_t), bytes.end());
    }

    return package;
}