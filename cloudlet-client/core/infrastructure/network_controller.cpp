#include "network_controller.hpp"

#include <cstdint>
#include <iostream>
#include <thread>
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
#include <cloudlet-client/core/network/domain/connection.hpp>
#include <sys/eventfd.h>

#include "cloudlet-protocol/utils/send_frame.hpp"

namespace
{
    constexpr std::int32_t TCP_SOCKET = 0;
    constexpr std::int32_t WAIT_SOCKET = 1;
}

NetworkController::NetworkController(
    std::shared_ptr<Connection> connection,
    IRequestsQueueGateway &requests_queue_gateway,
    IPackageTracer& package_tracer) :
    connection_(connection),
    requestQueue_(requests_queue_gateway),
    packageTracer_(package_tracer),
    wake_fd_(eventfd(0,EFD_NONBLOCK | EFD_CLOEXEC))
{}

NetworkController::~NetworkController()
{
    if (worker_thread_.joinable())
    {
        worker_thread_.request_stop();
        wake_up();
        worker_thread_.join();
    }
}

NetworkController::NetworkController(NetworkController&& other) noexcept : requestQueue_(other.requestQueue_), packageTracer_(other.packageTracer_)
{
    connection_ = std::move(other.connection_);
    lastRequestID_ = other.lastRequestID_;
    pfd_ = std::move(other.pfd_);
    wake_fd_ = std::move(other.wake_fd_);
}

NetworkController& NetworkController::operator=(NetworkController &&other) noexcept
{
    if (&other != this)
    {
        connection_ = std::move(other.connection_);
        requestQueue_ = std::move(other.requestQueue_);
        lastRequestID_ = other.lastRequestID_;
        packageTracer_ = std::move(other.packageTracer_);
        pfd_ = std::move(other.pfd_);
        wake_fd_ = std::move(wake_fd_);
    }
    return *this;
}

std::expected<void, CoreError> NetworkController::login(std::string login, std::string password, std::function<void(Package&)>& callback)
{
    nlohmann::json json;
    json["login"] = login;
    json["password"] = password;
    std::string payload = json.dump();

    std::uint32_t id = requestQueue_.get_next_request_id();

    Package package = Package::create(Login, id, stringToBytes(payload));

    auto encoded = encode_package(package);

    if (!encoded.has_value())
    {
        return std::unexpected{CoreError{.type = JsonParseError, .message = encoded.error().message}};
    }

    requestQueue_.add_request_queue(id,encoded.value());
    requestQueue_.add_response_queue(id,callback);

    // if (auto recv = recvFrame(ssl_); !recv.has_value())
    // {
    //     if (auto parse = decode_package(recv.value()); !parse.has_value())
    //     {
    //
    //     }
    // }
    wake_up();

    return {};
}

std::expected<void, CoreError> NetworkController::registration(std::string login, std::string password, std::function<void(Package&)>& callback)
{
    nlohmann::json json;
    json["login"] = login;
    json["password"] = password;
    std::string payload = json.dump();
    std::uint32_t id = requestQueue_.get_next_request_id();
    Package package = Package::create(Register, id, stringToBytes(payload));

    auto encoded = encode_package(package);

    if (!encoded.has_value())
    {
        return std::unexpected{CoreError{.type = JsonParseError, .message = encoded.error().message}};
    }

    requestQueue_.add_request_queue(id,encoded.value());
    requestQueue_.add_response_queue(id,callback);

    wake_up();

    return {};
}

std::uint32_t NetworkController::takeNextID()
{
    return ++lastRequestID_;
}

// THROWS EXCEPTION IF CONNECTION WAS CLOSED
void NetworkController::start_handle_connection()
{
    pfd_ =
    {
        pollfd{.fd = connection_->get_socket().get_fd(), .events = POLLIN, .revents = 0},
        pollfd{.fd = wake_fd_, .events = POLLIN, .revents = 0}
    };
    worker_thread_ = std::jthread
    {
        [this](std::stop_token stop_token)
        {
            while (!stop_token.stop_requested())
            {
                std::int32_t count = poll(pfd_.data(),pfd_.size(),-1);
                if (count < 0)
                {
                    if (errno == EINTR)
                    {
                        continue;
                    }
                    break;
                }

                if (pfd_[TCP_SOCKET].revents & POLLIN)
                {
                    if (auto received = connection_->recv(packageTracer_); !received.has_value())
                    {
                        if (received.error().type == ConnectionClosed)
                        {
                            throw CoreError{received.error()};
                        }
                        // todo check another errors
                    }
                }

                if (pfd_[WAIT_SOCKET].revents & POLLIN)
                {
                    std::uint64_t counter;
                    if (read(wake_fd_,&counter,sizeof(counter)) == sizeof(counter))
                    {
                        std::unordered_map<std::uint32_t,std::vector<std::byte>> requests = requestQueue_.get_requests();
                        for (auto request : requests)
                        {
                            if (auto sent = connection_->send(request.second); !sent.has_value())
                            {
                                requestQueue_.remove_request_queue(request.first);
                                if (sent.error().type == ConnectionClosed)
                                {
                                    throw CoreError{sent.error()};
                                }
                                continue;
                                // todo check another errors
                            }
                            requestQueue_.remove_request_queue(request.first);
                        }
                        for (auto request : requests)
                        {
                            requestQueue_.remove_request_queue(request.first);
                        }
                    }
                }
            }
        }
    };
}

void NetworkController::wake_up()
{
    std::uint64_t value = 1;
    write(wake_fd_, &value, sizeof(value));
}
