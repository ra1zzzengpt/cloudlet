#include <cloudlet-client/core/infrastructure/network_controller.hpp>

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

#include <cloudlet-protocol/utils/bytes_cast.hpp>
#include <cloudlet-client/core/network/domain/connection.hpp>
#include <sys/eventfd.h>

namespace
{
    constexpr std::int32_t TCP_SOCKET = 0;
    constexpr std::int32_t WAIT_SOCKET = 1;
}

NetworkController::NetworkController(
    std::shared_ptr<Connection> connection,
    IPackagesQueueGateway &requests_queue_gateway,
    IPackageTracer& package_tracer,
    ILocalStorageGateway& local_storage_gateway) :
    connection_(connection),
    requestQueue_(requests_queue_gateway),
    packageTracer_(package_tracer),
    local_storage_gateway_(local_storage_gateway),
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

NetworkController::NetworkController(NetworkController&& other) noexcept : requestQueue_(other.requestQueue_), packageTracer_(other.packageTracer_), local_storage_gateway_(other.local_storage_gateway_)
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

std::expected<void, CoreError> NetworkController::login(std::string login, std::string password, std::function<void(Package)>& callback)
{
    nlohmann::json json;
    json["login"] = login;
    json["password"] = password;
    std::string payload = json.dump();

    std::uint32_t id = requestQueue_.get_next_request_id();

    Send send = Send::create_package(PackageType::LOGIN,id,stringToBytes(payload));

    requestQueue_.add_response_queue(id,callback);
    requestQueue_.add_request_queue(std::move(send));

    // if (auto recv = recvFrame(ssl_); !recv.has_value())
    // {
    //     if (auto parse = decode_package(recv.value()); !parse.has_value())
    //     {
    //
    //     }
    // }

    return {};
}

std::expected<void, CoreError> NetworkController::registration(std::string login, std::string password, std::function<void(Package)>& callback)
{
    nlohmann::json json;
    json["login"] = login;
    json["password"] = password;
    std::string payload = json.dump();
    std::uint32_t id = requestQueue_.get_next_request_id();
    Send send = Send::create_package(PackageType::REGISTER,id,stringToBytes(payload));

    requestQueue_.add_response_queue(id,callback);
    requestQueue_.add_request_queue(std::move(send));

    return {};
}

std::uint32_t NetworkController::takeNextID()
{
    return ++lastRequestID_;
}

// THROWS EXCEPTION IF CONNECTION WAS CLOSED
void NetworkController::start_handle_connection()
{
    worker_thread_ = std::jthread
    {
        // todo NEW CONNECTION MUST STOP WHIT THREAD AND START IT AGAIN
        [this](std::stop_token stop_token)
        {
            try
            {
                while (!stop_token.stop_requested())
                {
                    pfd_ =
                    {
                        pollfd{.fd = connection_->get_socket().get_fd(), .events = POLLIN, .revents = 0},
                        pollfd{.fd = wake_fd_, .events = POLLIN, .revents = 0}
                    };
                    if (requestQueue_.get_requests().empty())
                    {
                        pfd_[TCP_SOCKET].events &= static_cast<short>(~POLLOUT);
                    } else
                    {
                        pfd_[TCP_SOCKET].events |= POLLOUT;
                    }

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
                        if (auto received = connection_->recv(packageTracer_,local_storage_gateway_); !received.has_value())
                        {
                            if (received.error().type == CoreErrorType::CONNECTION_CLOSED)
                            {
                                throw CoreError::create(received.error().type, received.error().message);
                            }
                        }
                    }

                    if (pfd_[TCP_SOCKET].revents & POLLOUT)
                    {
                        if (auto sent = connection_->send(requestQueue_); !sent.has_value()
                            && (sent.error().type == CoreErrorType::CONNECTION_CLOSED || sent.error().type == CoreErrorType::SEND_ERROR))
                        {
                            throw CoreError::create(sent.error().type, sent.error().message);
                        }
                    }

                    if (pfd_[WAIT_SOCKET].revents & POLLIN)
                    {
                        std::uint64_t counter;
                        if (read(wake_fd_,&counter,sizeof(counter)) == sizeof(counter))
                        {
                            if (auto sent = connection_->send(requestQueue_); !sent.has_value()
                                && (sent.error().type == CoreErrorType::CONNECTION_CLOSED || sent.error().type == CoreErrorType::RECV_ERROR))
                            {
                                throw CoreError::create(sent.error().type, sent.error().message);
                            }
                        }
                    }
                }
            } catch (CoreError& e)
            {
                std::cerr << e.message << std::endl;
            }
        }
    };
}

void NetworkController::wake_up()
{
    std::uint64_t value = 1;
    // can't be -1
    write(wake_fd_, &value, sizeof(value));
}
