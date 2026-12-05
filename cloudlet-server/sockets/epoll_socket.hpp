#ifndef CLOUDLET_EPOLL_SOCKET_HPP
#define CLOUDLET_EPOLL_SOCKET_HPP
#include <cstdint>
#include <sys/epoll.h>
#include <array>
#include <expected>
#include <cloudlet-server/error/server_error.hpp>

class EpollSocket
{
public:
    EpollSocket();
    ~EpollSocket();

    EpollSocket(EpollSocket&) = delete;
    EpollSocket& operator=(EpollSocket&) = delete;

    EpollSocket(EpollSocket&& other) noexcept;
    EpollSocket& operator=(EpollSocket&& other) noexcept;

    std::expected<std::int32_t, ServerError> add(std::int32_t fd, std::int32_t event);

    std::expected<std::int32_t, ServerError> rm(std::int32_t fd);

    std::expected<std::int32_t, ServerError> mod(std::int32_t fd, std::int32_t event);

    [[nodiscard]] const std::array<epoll_event,256>& get_events() const;

    std::expected<std::int32_t, ServerError> wait(std::int32_t timeout = -1);
private:
    int fd_;
    std::expected<std::int32_t, ServerError> add(std::int32_t fd, epoll_event event);
    std::expected<std::int32_t, ServerError> mod(std::int32_t fd, epoll_event new_event);

    std::array<epoll_event,256> events_{};
};

#endif //CLOUDLET_EPOLL_SOCKET_HPP
