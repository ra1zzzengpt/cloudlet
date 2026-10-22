#ifndef CLOUDLET_RECVALL_HPP
#define CLOUDLET_RECVALL_HPP
#include <expected>
#include <span>
#include <openssl/types.h>

#include "error/protocol_error.hpp"

std::expected<void,ProtocolError> recvAll(SSL* ssl, std::span<std::byte> frame);

#endif //CLOUDLET_RECVALL_HPP
