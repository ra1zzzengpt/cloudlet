#include <cloudlet-client/core/infrastructure/logs_controller.hpp>

#include <filesystem>

LogsController::LogsController(std::string path)
{
    std::filesystem::path fpath(path);
    log_file_stream_ = std::ofstream(fpath);

    if (!std::filesystem::exists(fpath))
    {
        std::error_code ec;
        std::filesystem::create_directories(fpath.parent_path(),ec);
        if (ec)
        {
            throw CoreError::create(CoreErrorType::CANT_CREATE_DIRECTORIES, "can't create directories for logs");
        }
    }

    if (!log_file_stream_.is_open())
    {
        throw CoreError::create(CoreErrorType::CANT_OPEN_FILE, "can't open logs file.");
    }
}

std::expected<void, CoreError> LogsController::log_info(const std::string message)
{
    if (!log_file_stream_.is_open() || log_file_stream_.fail())
    {
        return std::unexpected{CoreError::create(CoreErrorType::FILE_STREAM_FAILED, "failed to continue logs stream.")};
    }

    log_file_stream_ << "[INFO]: " << message << '\n';
    return {};
}

std::expected<void, CoreError> LogsController::log_warn(const std::string message)
{
    if (!log_file_stream_.is_open() || log_file_stream_.fail())
    {
        return std::unexpected{CoreError::create(CoreErrorType::FILE_STREAM_FAILED, "failed to continue logs stream.")};
    }

    log_file_stream_ << "[WARNING]: " << message << '\n';
    return {};
}

std::expected<void, CoreError> LogsController::log_err(const std::string message)
{
    if (!log_file_stream_.is_open() || log_file_stream_.fail())
    {
        return std::unexpected{CoreError::create(CoreErrorType::FILE_STREAM_FAILED, "failed to continue logs stream.")};
    }

    log_file_stream_ << "[ERROR]: " << message << '\n';
    return {};
}