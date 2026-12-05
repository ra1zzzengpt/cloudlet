#include <openssl/ssl.h>
#include <openssl/err.h>
#include <cloudlet-protocol/recv/recv.hpp>
#include <cstdint>

std::expected<std::size_t, ProtocolError> recvPart(SSL* ssl, const std::span<std::byte> data)
{
    ssize_t read = SSL_read(ssl, data.data(), static_cast<std::int32_t>(data.size()));

    if (read < 0 && (SSL_get_error(ssl,static_cast<std::int32_t>(read)) == SSL_ERROR_WANT_WRITE || SSL_get_error(ssl,static_cast<std::int32_t>(read)) == SSL_ERROR_WANT_READ))
    {
        return std::unexpected{ProtocolError::create(ProtocolErrorType::WouldBlock, "")};
    }

    if (read < 0)
    {
        return std::unexpected{ProtocolError::create(ProtocolErrorType::ReadError, "fatal connection error")};
    }

    if (read == 0)
    {
        return std::unexpected{ProtocolError::create(ProtocolErrorType::ConnectionClosed, "")};
    }
    
    return read;
}