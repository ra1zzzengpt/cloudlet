//
// Created by devnull on 23.10.2026.
//

#include <cloudlet-client/core/network/domain/socket.hpp>

#include <fcntl.h>
#include <unistd.h>
#include <utility>

Socket::Socket(const int fd) : fd_(fd) {}

Socket::~Socket()
{
    if (fd_ != -1)
    {
        close(fd_);
    }
}

void Socket::reset()
{
    if (fd_ != -1)
    {
        close(fd_);
    }
    fd_ = -1;
}

int Socket::get_fd() const
{
    return fd_;
}

bool Socket::is_valid() const
{
    return fd_ != -1;
}

Socket::Socket(Socket&& other) noexcept
{
    fd_ = std::exchange(other.fd_, -1);
}

Socket& Socket::operator=(Socket&& other) noexcept
{
    if (this != &other)
    {
        reset();
        fd_ = std::exchange(other.fd_, -1);
    }
    return *this;
}

void Socket::make_nonblocking()
{
    int flags = fcntl(fd_,F_GETFL);
    fcntl(fd_,F_SETFL, flags | O_NONBLOCK);
}
