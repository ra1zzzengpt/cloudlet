//
// Created by arch on 12/15/26.
//

#include <cloudlet-client/core/parsers/response_parser.hpp>

#include <cloudlet-protocol/utils/bytes_cast.hpp>

namespace
{
    std::expected<nlohmann::json,CoreError> bytes_to_json(std::span<const std::byte> data_bytes)
    {
        std::string raw_json = bytesToString(data_bytes);
        try
        {
            return nlohmann::json::parse(raw_json);
        } catch (nlohmann::json::exception& e)
        {
            return std::unexpected{CoreError::create(CoreErrorType::JSON_PARSE_ERROR, e.what())};
        }
    }
}

std::expected<ErrorResponse, CoreError> ResponseParser::parse_error(std::span<const std::byte> data_bytes)
{
    if (auto json = bytes_to_json(data_bytes); !json.has_value())
    {
        return std::unexpected{json.error()};
    } else
    {
        try
        {
            ErrorResponse error_response;
            error_response.message = json.value()["message"].get<std::string>();
            return error_response;
        } catch (nlohmann::json::exception& e)
        {
            return std::unexpected{CoreError::create(CoreErrorType::JSON_PARSE_ERROR, e.what())};
        }
    }
}

std::expected<FileResponse, CoreError> ResponseParser::parse_file(std::span<const std::byte> data_bytes)
{
    if (auto json = bytes_to_json(data_bytes); !json.has_value())
    {
        return std::unexpected{json.error()};
    } else
    {
        try
        {
            FileResponse file_response;
            file_response.path = json.value()["path"].get<std::string>();
            return file_response;
        } catch (nlohmann::json::exception& e)
        {
            return std::unexpected{CoreError::create(CoreErrorType::JSON_PARSE_ERROR, e.what())};
        }
    }
}

std::expected<FileInfo, CoreError> ResponseParser::parse_file_info(std::span<const std::byte> data_bytes)
{
    if (auto json = bytes_to_json(data_bytes); !json.has_value())
    {
        return std::unexpected{json.error()};
    } else
    {
        try
        {
            return json.value();
        } catch (nlohmann::json::exception& e)
        {
            return std::unexpected{CoreError::create(CoreErrorType::JSON_PARSE_ERROR, e.what())};
        }
    }
}

std::expected<UserResponse, CoreError> ResponseParser::parse_login(std::span<const std::byte> data_bytes)
{
    return parse_user_response(data_bytes);
}

std::expected<UserResponse, CoreError> ResponseParser::parse_register(std::span<const std::byte> data_bytes)
{
    return parse_user_response(data_bytes);
}

std::expected<UserResponse, CoreError> ResponseParser::parse_user_response(std::span<const std::byte> data_bytes)
{
    if (auto json = bytes_to_json(data_bytes); !json.has_value())
    {
        return std::unexpected{json.error()};
    } else
    {
        try
        {
            UserResponse user_response;
            user_response.id = json.value()["id"].get<std::uint32_t>();
            user_response.login = json.value()["login"].get<std::string>();
            user_response.admin = json.value()["admin"].get<bool>();
            user_response.capacity = json.value()["capacity"].get<std::uintmax_t>();
            user_response.used_size = json.value()["used_size"].get<std::uintmax_t>();
            user_response.file_infos = json.value()["file_infos"].get<std::vector<FileInfo>>();
            return user_response;
        } catch (nlohmann::json::exception& e)
        {
            return std::unexpected{CoreError::create(CoreErrorType::JSON_PARSE_ERROR, e.what())};
        }
    }
}
