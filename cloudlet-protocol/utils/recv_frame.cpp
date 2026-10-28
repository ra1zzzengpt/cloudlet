#include "recv_frame.hpp"

#include <cstdint>
#include <boost/asio/detail/socket_ops.hpp>

#include "recv_all.hpp"

std::expected<std::vector<std::byte>,ProtocolError> recvFrame(SSL* ssl)
{
    std::uint64_t length{};
    if (auto recv = recvAll(ssl, std::as_writable_bytes(std::span{&length,1})); !recv.has_value())
    {
        return std::unexpected{recv.error()};
    }

    if (length > 20000)
    {
        return std::unexpected{ProtocolError{.type = ProtocolErrorType::InvalidError, .message = "more when max message size."}};
    }

    std::vector<std::byte> payload(length);
    if (auto recv = recvAll(ssl,payload); !recv.has_value())
    {
        return std::unexpected{recv.error()};
    }
    return payload;
}
