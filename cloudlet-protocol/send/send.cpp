#include <openssl/ssl.h>
#include <openssl/err.h>
#include <cloudlet-protocol/send/send.hpp>
#include <cstdint>

std::expected<std::size_t, ProtocolError> sendPart(SSL* ssl, const std::span<const std::byte> data, std::uint64_t total_sent)
{
    ssize_t sent = SSL_write(ssl, data.data() + total_sent, static_cast<std::int32_t>(data.size()) - total_sent);

    if (sent < 0 && (SSL_get_error(ssl,static_cast<std::int32_t>(sent)) == SSL_ERROR_WANT_WRITE || SSL_get_error(ssl,static_cast<std::int32_t>(sent)) == SSL_ERROR_WANT_READ))
    {
        return std::unexpected{ProtocolError::create(ProtocolErrorType::WouldBlock, "")};
    }

    if (sent < 0)
    {
        return std::unexpected{ProtocolError::create(ProtocolErrorType::WriteError, "send error")};
    }

    if (sent == 0)
    {
        return std::unexpected{ProtocolError::create(ProtocolErrorType::ConnectionClosed, "")};
    }

    return sent;
}
