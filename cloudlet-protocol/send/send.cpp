#include <openssl/ssl.h>
#include <openssl/err.h>
#include <send/send.hpp>
#include <cstdint>

std::expected<std::size_t, ProtocolError> sendPart(SSL* ssl, const std::span<const std::byte> data)
{
    ssize_t sent = SSL_write(ssl, data.data(), static_cast<std::int32_t>(data.size()));

    if (sent < 0 && (SSL_get_error(ssl,static_cast<std::int32_t>(sent)) == SSL_ERROR_WANT_WRITE || SSL_get_error(ssl,static_cast<std::int32_t>(sent)) == SSL_ERROR_WANT_READ))
    {
        return std::unexpected{ProtocolError{.type = WouldBlock}};
    }

    if (sent < 0)
    {
        char* buf{};
        ERR_error_string(SSL_get_error(ssl, static_cast<std::int32_t>(sent)),buf);
        return std::unexpected{ProtocolError{.type = WriteError, .message = buf}};
    }

    if (sent == 0)
    {
        return std::unexpected{ProtocolError{.type = ConnectionClosed}};
    }

    return sent;
}
