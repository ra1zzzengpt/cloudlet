#ifndef CLOUDLET_RECV_FRAME_HPP
#define CLOUDLET_RECV_FRAME_HPP
#include <expected>
#include <span>
#include <vector>
#include <openssl/types.h>

#include "cloudlet-protocol/error/protocol_error.hpp"

std::expected<std::vector<std::byte>,ProtocolError> recvFrame(SSL* ssl);

#endif //CLOUDLET_RECV_FRAME_HPP
