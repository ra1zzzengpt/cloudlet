#include <utility>
#include <boost/asio/detail/descriptor_ops.hpp>
#include <cloudlet-server/sockets/socket.hpp>
#include <sys/fcntl.h>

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
    int flags = fcntl(fd_, F_GETFL);
    fcntl(fd_,F_SETFL, flags | O_NONBLOCK);
}
