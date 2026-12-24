#ifndef CLOUDLET_SEND_HPP
#define CLOUDLET_SEND_HPP
#include <cstdint>
#include <vector>
#include <fstream>
#include <cloudlet-protocol/package/package_type.hpp>

struct Send
{
    std::uint64_t total_length;
    PackageType package_type;

    // for package type
    std::uint32_t id;

    std::uint32_t header_size;
    std::vector<std::byte> package_header;

    // for file type
    std::ifstream file_stream;
    std::uint64_t file_size;

    std::function<void(std::uintmax_t)> runtime_callback;

    bool operator==(const Send& other) const
    {
        return this->id == other.id;
    }

    static Send create_package(PackageType package_type, std::uint32_t id, std::vector<std::byte> package_header,std::function<void(std::uintmax_t)> runtime_callback = nullptr)
    {
        return Send{
            .total_length = package_header.size() + sizeof(id) + sizeof(std::uint8_t /* package type */),
            .package_type = package_type,
            .id = id,
            .header_size = static_cast<std::uint32_t>(package_header.size()),
            .package_header = package_header,
            .runtime_callback = runtime_callback
        };
    }

    static Send create_file_package(PackageType package_type, std::uint32_t id, std::vector<std::byte>& package_header,
        std::ifstream& file_stream, std::uint64_t file_size, std::function<void(std::uintmax_t)> runtime_callback)
    {
        return Send
        {
             .total_length = package_header.size() + file_size + sizeof(id) + sizeof(std::uint8_t /* package type */) + sizeof(file_size),
            .package_type = package_type,
            .id = id,
            .header_size = static_cast<std::uint32_t>(package_header.size()),
            .package_header = package_header,
            .file_stream = std::move(file_stream),
            .file_size = file_size,
            .runtime_callback = runtime_callback
        };
    }
};

#endif //CLOUDLET_SEND_HPP
