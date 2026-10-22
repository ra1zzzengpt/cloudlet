#ifndef CLOUDLET_LOGS_CONTROLLER_HPP
#define CLOUDLET_LOGS_CONTROLLER_HPP
#include <string>

#include "cloudlet-client/core/gateways/i_logs_gateway.hpp"
#include <fstream>

class LogsController final : public ILogsGateway
{
public:
    explicit LogsController(std::string path);

    ~LogsController() override = default;

    std::expected<void,CoreError> log_info(std::string message) override;

    std::expected<void, CoreError> log_err(std::string message) override;

    std::expected<void, CoreError> log_warn(std::string message) override;
private:
    std::ofstream log_file_stream_;
};

#endif // CLOUDLET_LOGS_CONTROLLER_HPP
