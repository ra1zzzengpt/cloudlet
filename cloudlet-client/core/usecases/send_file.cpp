#include "send_file.hpp"
#include <nlohmann/json.hpp>

#include "cloudlet-protocol/utils/bytes_cast.hpp"

SendFileUC::SendFileUC(IPackagesQueueGateway &packages_queue_gateway) : packages_queue_gateway_(packages_queue_gateway){ }

std::expected<void, CoreError> SendFileUC::exec(std::string filepath, std::uintmax_t global_size, std::uintmax_t used_size, std::function<void(Package&)> callback, std::function<void(std::uintmax_t,std::uintmax_t)> loading_callback)
{
    if (!std::filesystem::exists(filepath))
    {
        return std::unexpected{CoreError{.type = FILE_NOT_EXISTS, .message = "file with path: " + filepath + " is not exists."}};
    }
    nlohmann::json json = nlohmann::json{};
    // todo later must take directories also
    json["path"] = std::filesystem::path(filepath).filename();
    std::ifstream ifs{filepath};
    if (!ifs.is_open())
    {
        return std::unexpected{CoreError{.type = FILE_STREAM_FAILED, .message = "file stream failed."}};
    }
    if (global_size - used_size < std::filesystem::file_size(filepath))
    {
        return std::unexpected{CoreError{.type = FILE_TOO_LARGE, .message = "can't load file in cloud (file too large)"}};
    }
    std::uint32_t id = packages_queue_gateway_.get_next_request_id();
    std::string string_json = json.dump();
    std::vector<std::byte> bytes = stringToBytes(string_json);
    Send send = Send::create_file_package(PackageType::File,id,bytes,ifs,file_size(std::filesystem::path(filepath)),loading_callback);
    packages_queue_gateway_.add_request_queue(std::move(send));
    packages_queue_gateway_.add_response_queue(id,callback);
    return {};
}
