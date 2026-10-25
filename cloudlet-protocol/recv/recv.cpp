#include <openssl/ssl.h>
#include <openssl/err.h>
#include <recv/recv.hpp>
#include <cstdint>

std::expected<std::size_t, ProtocolError> recvPart(SSL* ssl, const std::span<std::byte> data)
{
    ssize_t sent = SSL_read(ssl, data.data(), static_cast<std::int32_t>(data.size()));

    if (sent < 0 && (SSL_get_error(ssl,static_cast<std::int32_t>(sent)) == SSL_ERROR_WANT_WRITE || SSL_get_error(ssl,static_cast<std::int32_t>(sent)) == SSL_ERROR_WANT_READ))
    {
        return std::unexpected{ProtocolError{.type = WouldBlock}};
    }

    if (sent < 0)
    {
        return std::unexpected{ProtocolError{.type = ReadError, .message = "fatal connection error"}};
    }

    if (sent == 0)
    {
        return std::unexpected{ProtocolError{.type = ConnectionClosed}};
    }
    
    return sent;
}