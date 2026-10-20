#ifndef CLOUDLET_SERVER_SOCKET_HPP
#define CLOUDLET_SERVER_SOCKET_HPP

class Socket
{
public:
    explicit Socket(int fd);
    ~Socket();

    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    Socket(Socket&&) noexcept;
    Socket& operator=(Socket&&) noexcept;

    [[nodiscard]] int get_fd() const;

    [[nodiscard]] bool is_valid() const;

    void reset();

    void make_nonblocking();

private:
    int fd_{-1};
};

#endif // CLOUDLET_SERVER_SOCKET_HPP
