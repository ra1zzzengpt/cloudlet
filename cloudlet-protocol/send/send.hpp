#ifndef CLOUDLET_PROTOCOL_SEND_HPP
#define CLOUDLET_PROTOCOL_SEND_HPP

#include <cstdint>
#include <expected>
#include <span>
#include <openssl/types.h>
#include <cloudlet-protocol/error/protocol_error.hpp>

std::expected<std::size_t, ProtocolError> sendPart(SSL* ssl, std::span<const std::byte> data, std::uint64_t total_sent);

#endif
