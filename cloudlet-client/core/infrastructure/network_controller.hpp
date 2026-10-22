#ifndef CLOUDLET_NETWORK_CONTROLLER_HPP
#define CLOUDLET_NETWORK_CONTROLLER_HPP
#include <cstdint>
#include <expected>
#include <functional>
#include <string>
#include <unordered_map>
#include <openssl/types.h>
#include <cloudlet-client/core/network/domain/socket.hpp>

#include "cloudlet-client/core/domain/error/core_error.hpp"
#include "cloudlet-client/core/gateways/i_logging_gateway.hpp"
#include "cloudlet-client/core/gateways/i_server_gateway.hpp"
#include "cloudlet-protocol/package/package.hpp"

class NetworkController final : public IServerGateway, public ILoggingGateway
{
public:
    NetworkController() = default;

    ~NetworkController();

    std::expected<void, CoreError> connect(std::string path_to_CA_file, std::string ip_address, std::uint16_t host) override;

    std::expected<void, CoreError> disconnect() override;

    std::expected<void, CoreError> login(std::string login, std::string password) override;

    std::expected<void, CoreError> registration(std::string login, std::string password) override;

    // todo here will be more network operations

private:
    SSL_CTX* ctx_{nullptr};
    SSL* ssl_{nullptr}; // not actual before connection
    Socket socket_{-1}; // too not actual before

    std::uint32_t takeNextID();
    std::int32_t lastRequestID_{0};
    // todo std::unordered_map<std::uint32_t,std::function<void(Package& package)>> queue_{};
};

#endif //CLOUDLET_NETWORK_CONTROLLER_HPP
