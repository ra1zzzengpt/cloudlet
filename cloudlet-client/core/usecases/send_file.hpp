//
// Created by arch on 11/27/26.
//

#ifndef CLOUDLET_SEND_FILE_GATEWAY_HPP
#define CLOUDLET_SEND_FILE_GATEWAY_HPP
#include <expected>

#include "cloudlet-client/core/domain/error/core_error.hpp"
#include "cloudlet-client/core/gateways/i_packages_queue_gateway.hpp"


class SendFileUC
{
public:
    explicit SendFileUC(IPackagesQueueGateway& packages_queue_gateway);

    std::expected<void,CoreError> exec(std::string filepath, std::uintmax_t global_size, std::uintmax_t used_size, std::function<void(Package&)> callback, std::function<void(std::uintmax_t,std::uintmax_t)> loading_callback);

private:
    IPackagesQueueGateway& packages_queue_gateway_;
};


#endif //CLOUDLET_SEND_FILE_GATEWAY_HPP
