#ifndef CLOUDLET_SEND_FRAME_HPP
#define CLOUDLET_SEND_FRAME_HPP
#include <expected>
#include <span>
#include <openssl/types.h>

#include "cloudlet-protocol/error/protocol_error.hpp"

std::expected<void,ProtocolError> sendFrame(SSL* ssl, std::span<std::byte> frame);

#endif //CLOUDLET_SEND_FRAME_HPP
