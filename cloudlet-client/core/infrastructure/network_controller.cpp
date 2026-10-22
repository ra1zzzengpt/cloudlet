//
// Created by devnull on 22.10.2026.
//

#include "network_controller.hpp"

#include <cstdint>
#include <iostream>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <nlohmann/json_fwd.hpp>
#include <openssl/ssl.h>
#include <sys/socket.h>
#include <nlohmann/json.hpp>

#include "cloudlet-protocol/parsers/protocol_parser.hpp"
#include "cloudlet-protocol/utils/bytes_cast.hpp"
#include "cloudlet-protocol/utils/recv_frame.hpp"
#include "cloudlet-protocol/utils/send_frame.hpp"

NetworkController::~NetworkController()
{
    SSL_shutdown(ssl_);
    SSL_free(ssl_);
    SSL_CTX_free(ctx_);
}

std::expected<void, CoreError> NetworkController::connect(const std::string path_to_CA_file, const std::string ip_address, const std::uint16_t host)
{
    Socket socket{::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)};

    if (!socket.is_valid())
    {
        return std::unexpected{CoreError{.type = SocketFailed, .message = "can't create client socket."}};
    }

    sockaddr_in server_address;
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(host);

    if (inet_pton(AF_INET, ip_address.c_str(), &server_address.sin_addr) <= 0)
    {
        return std::unexpected{CoreError{.type = PtonError, .message = "invalid ip address."}};
    }

    if (::connect(socket.get_fd(), reinterpret_cast<sockaddr*>(&server_address), sizeof(server_address)) == -1)
    {
        return std::unexpected{CoreError{.type = TCPConnectionFailed, .message = "can't connect to server by tcp."}};
    }

    SSL_CTX* ctx = SSL_CTX_new(TLS_client_method());

    if (ctx == nullptr)
    {
        return std::unexpected{CoreError{.type = SSLCtxCreateFailed, .message = "can't create SSL context."}};
    }

    SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);

    if (SSL_CTX_load_verify_locations(ctx, path_to_CA_file.c_str(), nullptr) <= 0)
    {
        SSL_CTX_free(ctx);
        return std::unexpected{CoreError{.type = LoadCAFileFailed, .message = "can't load CA file."}};
    }

    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, nullptr);

    SSL* ssl = SSL_new(ctx);

    SSL_set_fd(ssl, socket.get_fd());

    SSL_set1_host(ssl, ip_address.c_str());

    if (SSL_connect(ssl) == -1)
    {
        SSL_free(ssl);
        SSL_CTX_free(ctx);
        return std::unexpected{CoreError{.type = SSLHandshakeFailed, .message = "can't connect to server by tls."}};
    }

    ctx_ = std::move(ctx);
    socket_ = std::move(socket);
    ssl_ = std::move(ssl);

    return {};
}

std::expected<void, CoreError> NetworkController::disconnect()
{
    SSL_shutdown(ssl_);
    SSL_free(ssl_);
    ssl_ = nullptr;
    socket_.reset();
    return {};
}

std::expected<void, CoreError> NetworkController::login(std::string login, std::string password)
{
    std::cout << "creating package" << std::endl;
    Package package;
    package.type = Login;
    package.id = takeNextID();

    nlohmann::json json;
    json["login"] = login;
    json["password"] = password;
    std::string payload = json.dump();

    package.data = stringToBytes(payload);

    auto res = encode_package(package);

    if (!res.has_value())
    {
        return std::unexpected{CoreError{.type = JsonParseError, .message = res.error().message}};
    }

    std::cout << "encoded package" << std::endl;

    if (auto sent = sendFrame(ssl_,res.value()); !sent.has_value())
    {
        return std::unexpected{CoreError{.type = SentError, .message = "can't send package."}};
    }

    std::cout << "frame sent" << std::endl;

    // if (auto recv = recvFrame(ssl_); !recv.has_value())
    // {
    //     if (auto parse = decode_package(recv.value()); !parse.has_value())
    //     {
    //
    //     }
    // }

    return {};
}

std::expected<void, CoreError> NetworkController::registration(std::string login, std::string password)
{

}

std::uint32_t NetworkController::takeNextID()
{
    return ++lastRequestID_;
}
