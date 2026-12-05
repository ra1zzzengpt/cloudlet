#include <exception>
#include <stdexcept>
#include <unistd.h>
#include <utility>
#include <cloudlet-server/sockets/epoll_socket.hpp>

#include <sys/epoll.h>

EpollSocket::EpollSocket()
{
    fd_ = epoll_create1(EPOLL_CLOEXEC);
    if (fd_ == -1)
    {
        throw std::runtime_error("epoll create error.");
    }
}

EpollSocket::~EpollSocket()
{
    if (fd_ != -1)
    {
        close(fd_);
    }
}

std::expected<std::int32_t, ServerError> EpollSocket::add(std::int32_t fd, std::int32_t events)
{
    epoll_event event{};
    event.data.fd = fd;
    event.events = events;
    return add(fd, event);
}

std::expected<std::int32_t, ServerError> EpollSocket::mod(std::int32_t fd, std::int32_t events)
{
    epoll_event event{};
    event.data.fd = fd;
    event.events = events;
    return mod(fd, event);
}

std::expected<std::int32_t, ServerError> EpollSocket::add(const std::int32_t fd, epoll_event event)
{
    if (auto ep_ctl = epoll_ctl(fd_, EPOLL_CTL_ADD, fd, &event); ep_ctl != -1)
    {
        return ep_ctl;
    }
    return std::unexpected{ServerError::create(ErrType::EPOLL_ADD, "epoll_ctl EPOLL_CTL_ADD failed.")};
}

std::expected<std::int32_t, ServerError> EpollSocket::rm(const std::int32_t fd)
{
    if (auto ep_ctl = epoll_ctl(fd_, EPOLL_CTL_DEL, fd, nullptr); ep_ctl != -1)
    {
        return ep_ctl;
    }
    return std::unexpected{ServerError::create(ErrType::EPOLL_REMOVE, "epoll_ctl EPOLL_CTL_DEL failed.")};
}

std::expected<std::int32_t, ServerError> EpollSocket::mod(const std::int32_t fd, epoll_event new_event)
{
    if (auto ep_ctl = epoll_ctl(fd_, EPOLL_CTL_MOD, fd, &new_event); ep_ctl != -1)
    {
        return ep_ctl;
    }
    return std::unexpected{ServerError::create(ErrType::EPOLL_MOD, "epoll_ctl EPOLL_CTL_MOD failed.")};
}

const std::array<epoll_event, 256> &EpollSocket::get_events() const
{
    return events_;
}

std::expected<std::int32_t, ServerError> EpollSocket::wait(const std::int32_t timeout)
{
    if (const auto& ep_wait = epoll_wait(fd_,events_.data(),static_cast<int>(events_.size()),timeout); ep_wait != -1)
    {
        return ep_wait;
    }
    return std::unexpected{ServerError::create(ErrType::EPOLL_WAIT, "epoll_wait failed.")};
}


EpollSocket::EpollSocket(EpollSocket &&other) noexcept
{
    fd_ = std::exchange(other.fd_,-1);
    events_ = other.events_;
}

EpollSocket &EpollSocket::operator=(EpollSocket &&other) noexcept
{
    if (this != &other)
    {
        fd_ = std::exchange(other.fd_,-1);
        events_ = other.events_;
    }
    return *this;
}
