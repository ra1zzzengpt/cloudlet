#ifndef CLOUDLET_PROTOCOL_RECV_HPP
#define CLOUDLET_PROTOCOL_RECV_HPP

#include <expected>
#include <span>
#include <openssl/types.h>
#include <cloudlet-protocol/error/protocol_error.hpp>

std::expected<std::size_t, ProtocolError> recvPart(SSL* ssl, std::span<std::byte> data);

#endif
