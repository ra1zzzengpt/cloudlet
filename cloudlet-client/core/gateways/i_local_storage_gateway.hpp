//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_I_LOCAL_STORAGE_GATEWAY_HPP
#define CLOUDLET_I_LOCAL_STORAGE_GATEWAY_HPP
#include <expected>

class ILocalStorageGateway
{
public:
    ILocalStorageGateway() = default;

    virtual ~ILocalStorageGateway() = default;

    virtual std::expected<std::ifstream,CoreError> open_ro(std::string path) = 0;

    virtual std::expected<std::ofstream,CoreError> open_rw(std::string path) = 0;
};

#endif //CLOUDLET_I_LOCAL_STORAGE_GATEWAY_HPP
