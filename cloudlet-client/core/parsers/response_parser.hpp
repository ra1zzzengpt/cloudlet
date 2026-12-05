//
// Created by arch on 12/15/26.
//

#ifndef CLOUDLET_RESONSE_PARSER_HPP
#define CLOUDLET_RESONSE_PARSER_HPP
#include <expected>
#include <vector>

#include <cloudlet-client/core/domain/file_info.hpp>
#include <cloudlet-client/core/domain/error/core_error.hpp>

struct UserResponse
{
    std::uint32_t id;
    std::string login;
    bool admin;
    std::uintmax_t capacity;
    std::uintmax_t used_size;
    std::vector<FileInfo> file_infos;
};

struct ErrorResponse
{
    std::string message;
};

struct FileResponse
{
    std::string path;
};

class ResponseParser
{
public:
    ResponseParser() = delete;

    static std::expected<UserResponse,CoreError> parse_register(std::span<const std::byte> data_bytes);

    static std::expected<UserResponse,CoreError> parse_login(std::span<const std::byte> data_bytes);

    static std::expected<FileResponse,CoreError> parse_file(std::span<const std::byte> data_bytes);

    static std::expected<FileInfo,CoreError> parse_file_info(std::span<const std::byte> data_bytes);

    static std::expected<ErrorResponse,CoreError> parse_error(std::span<const std::byte> data_bytes);
private:
    static std::expected<UserResponse,CoreError> parse_user_response(std::span<const std::byte> data_bytes);
};


#endif //CLOUDLET_RESONSE_PARSER_HPP
