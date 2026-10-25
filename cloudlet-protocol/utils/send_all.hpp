#ifndef CLOUDLET_SENDALL_HPP
#define CLOUDLET_SENDALL_HPP
#include <expected>
#include <span>
#include <openssl/types.h>

#include "cloudlet-protocol/error/protocol_error.hpp"

std::expected<void,ProtocolError> sendAll(SSL* ssl, std::span<const std::byte> frame);

#endif //CLOUDLET_SENDALL_HPP
