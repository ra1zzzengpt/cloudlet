//
// Created by devnull on 25.12.2026.
//

#include "auth_module.hpp"
#include <nlohmann/json.hpp>
#include <cloudlet-client/core/network/domain/send.hpp>

#include "cloudlet-protocol/utils/bytes_cast.hpp"

AuthModule::AuthModule(IPackagesQueueGateway &packages_queue_gateway) : packages_queue_gateway_(packages_queue_gateway) { }

std::expected<void, CoreError> AuthModule::login(std::string login, std::string password, std::function<void(Package)>& callback)
{
    nlohmann::json json;
    json["login"] = login;
    json["password"] = password;
    std::string payload = json.dump();

    std::uint32_t id = packages_queue_gateway_.get_next_request_id();

    Send send = Send::create_package(PackageType::LOGIN,id,stringToBytes(payload));

    packages_queue_gateway_.add_response_queue(id,callback);
    packages_queue_gateway_.add_request_queue(std::move(send));

    return {};
}

std::expected<void, CoreError> AuthModule::registration(std::string login, std::string password, std::function<void(Package)>& callback)
{
    nlohmann::json json;
    json["login"] = login;
    json["password"] = password;
    std::string payload = json.dump();
    std::uint32_t id = packages_queue_gateway_.get_next_request_id();
    Send send = Send::create_package(PackageType::REGISTER,id,stringToBytes(payload));

    packages_queue_gateway_.add_response_queue(id,callback);
    packages_queue_gateway_.add_request_queue(std::move(send));

    return {};
}