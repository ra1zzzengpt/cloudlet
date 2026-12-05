//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_I_FILESYSTEM_GATEWAY_HPP
#define CLOUDLET_I_FILESYSTEM_GATEWAY_HPP
#include <expected>

#include <cloudlet-client/core/domain/file_info.hpp>
#include <cloudlet-client/core/domain/error/core_error.hpp>

class IFilesystemGateway
{
public:
    IFilesystemGateway() = default;

    virtual ~IFilesystemGateway() = default;

    virtual std::expected<File,CoreError> read_file() = 0;

    virtual std::expected<void,CoreError> write_to_file(/*todo what to post here*/) = 0;
};

#endif //CLOUDLET_I_FILESYSTEM_GATEWAY_HPP
