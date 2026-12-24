#include <cloudlet-client/core/infrastructure/io_network_module.hpp>

#include <iostream>
#include <thread>
#include <unistd.h>
#include <netinet/in.h>
#include <openssl/ssl.h>
#include <cloudlet-protocol/utils/bytes_cast.hpp>
#include <cloudlet-client/core/network/domain/connection.hpp>
#include <sys/eventfd.h>

namespace
{
    constexpr std::int32_t TCP_SOCKET = 0;
    constexpr std::int32_t WAIT_SOCKET = 1;
}

IONetworkModule::IONetworkModule(
    std::shared_ptr<Connection> connection,
    IPackagesQueueGateway &requests_queue_gateway,
    IPackageTracer& package_tracer,
    ILocalStorageGateway& local_storage_gateway,
    std::function<void(std::string)>& error_callback) :
    connection_(connection),
    requestQueue_(requests_queue_gateway),
    packageTracer_(package_tracer),
    local_storage_gateway_(local_storage_gateway),
    wake_fd_(eventfd(0,EFD_NONBLOCK | EFD_CLOEXEC)),
    error_callback_(error_callback)
{}

IONetworkModule::~IONetworkModule()
{
    if (worker_thread_.joinable())
    {
        worker_thread_.request_stop();
        wake_up();
        worker_thread_.join();
    }
}

IONetworkModule::IONetworkModule(IONetworkModule&& other) noexcept :
requestQueue_(other.requestQueue_),
packageTracer_(other.packageTracer_),
local_storage_gateway_(other.local_storage_gateway_),
error_callback_(other.error_callback_)
{
    connection_ = std::move(other.connection_);
    pfd_ = std::move(other.pfd_);
    wake_fd_ = std::move(other.wake_fd_);
}

IONetworkModule& IONetworkModule::operator=(IONetworkModule &&other) noexcept
{
    if (&other != this)
    {
        connection_ = std::move(other.connection_);
        requestQueue_ = std::move(other.requestQueue_);
        packageTracer_ = std::move(other.packageTracer_);
        pfd_ = std::move(other.pfd_);
        wake_fd_ = std::move(wake_fd_);
        error_callback_ = std::move(other.error_callback_);
    }
    return *this;
}

// THROWS EXCEPTION IF CONNECTION WAS CLOSED
void IONetworkModule::start_handle_connection()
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
                                if (error_callback_ != nullptr)
                                {
                                    error_callback_(received.error().message);
                                    return;
                                }
                            }
                        }
                    }

                    if (pfd_[TCP_SOCKET].revents & POLLOUT)
                    {
                        if (auto sent = connection_->send(requestQueue_); !sent.has_value()
                            && (sent.error().type == CoreErrorType::CONNECTION_CLOSED || sent.error().type == CoreErrorType::SEND_ERROR))
                        {
                            if (error_callback_ != nullptr)
                            {
                                error_callback_(sent.error().message);
                                return;
                            }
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
                                if (error_callback_ != nullptr)
                                {
                                    error_callback_(sent.error().message);
                                    return;
                                }
                            }
                        }
                    }
                }
            } catch (CoreError& e)
            {
                if (error_callback_ != nullptr)
                {
                    error_callback_(e.message);
                }
            }
        }
    };
}

void IONetworkModule::wake_up()
{
    std::uint64_t value = 1;
    // can't be -1
    write(wake_fd_, &value, sizeof(value));
}
