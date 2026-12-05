//
// Created by devnull on 04.12.2026.
//

#include <cloudlet-client/core/usecases/load_file.hpp>

#include <nlohmann/json.hpp>

#include <cloudlet-protocol/utils/bytes_cast.hpp>

LoadFileUC::LoadFileUC(IPackagesQueueGateway &packages_queue_gateway, ILogsGateway& logs_gateway) : packages_queue_gateway_(packages_queue_gateway), logs_gateway_(logs_gateway) { }

std::expected<void, CoreError> LoadFileUC::exec(std::string path, std::function<void(Package)> callback, const std::function<void(std::uintmax_t)>& runtime_callback)
{
    nlohmann::json json;
    json["path"] = path;
    std::string json_str = json.dump();
    std::uint32_t id = packages_queue_gateway_.get_next_request_id();
    Send package = Send::create_package(PackageType::FILE_INFO,id,stringToBytes(json_str), runtime_callback);
    packages_queue_gateway_.add_request_queue(std::move(package));
    packages_queue_gateway_.add_response_queue(id,callback);
    return {};
}
