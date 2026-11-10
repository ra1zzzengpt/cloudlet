#include "logs_controller.hpp"

LogsController::LogsController(std::string path)
{
    log_file_stream_ = std::ofstream(path);

    if (!log_file_stream_.is_open())
    {
        throw CoreError{.type = CANT_OPEN_FILE, .message = "can't open logs file."};
    }
}

std::expected<void, CoreError> LogsController::log_info(const std::string message)
{
    if (!log_file_stream_.is_open() || log_file_stream_.fail())
    {
        return std::unexpected{CoreError{.type = FILE_STREAM_FAILED, .message = "failed to continue logs stream."}};
    }

    log_file_stream_ << "[INFO]: " << message << '\n';
    return {};
}

std::expected<void, CoreError> LogsController::log_warn(const std::string message)
{
    if (!log_file_stream_.is_open() || log_file_stream_.fail())
    {
        return std::unexpected{CoreError{.type = FILE_STREAM_FAILED, .message = "failed to continue logs stream."}};
    }

    log_file_stream_ << "[WARNING]: " << message << '\n';
    return {};
}

std::expected<void, CoreError> LogsController::log_err(const std::string message)
{
    if (!log_file_stream_.is_open() || log_file_stream_.fail())
    {
        return std::unexpected{CoreError{.type = FILE_STREAM_FAILED, .message = "failed to continue logs stream."}};
    }

    log_file_stream_ << "[ERROR]: " << message << '\n';
    return {};
}