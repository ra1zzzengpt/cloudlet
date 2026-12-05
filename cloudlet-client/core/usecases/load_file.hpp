#ifndef CLOUDLET_LOAD_FILE_HPP
#define CLOUDLET_LOAD_FILE_HPP
#include <expected>

#include <cloudlet-client/core/domain/error/core_error.hpp>
#include <cloudlet-client/core/gateways/i_packages_queue_gateway.hpp>

#include <cloudlet-client/core/gateways/i_logs_gateway.hpp>

class LoadFileUC
{
public:
    LoadFileUC(IPackagesQueueGateway& packages_queue_gateway, ILogsGateway& logs_gateway);

    std::expected<void,CoreError> exec(std::string path, std::function<void(Package)> callback, const std::function<void(std::uintmax_t)>& runtime_callback);
private:
    IPackagesQueueGateway& packages_queue_gateway_;
    ILogsGateway& logs_gateway_;
};

#endif //CLOUDLET_LOAD_FILE_HPP
