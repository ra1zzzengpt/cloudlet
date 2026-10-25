//
// Created by devnull on 23.10.2026.
//

#include "send_frame.hpp"

#include <cstdint>
#include <iostream>

#include "bytes_cast.hpp"
#include "send_all.hpp"

std::expected<void,ProtocolError> sendFrame(SSL* ssl, std::span<std::byte> frame)
{
    std::uint64_t length = static_cast<std::uint64_t>(frame.size());
    if (auto sent = sendAll(ssl,asBytes(length)); !sent.has_value())
    {
        return std::unexpected{sent.error()};
    }
    if (auto sent = sendAll(ssl,frame); !sent.has_value())
    {
        return std::unexpected{sent.error()};
    }

    return {};
}
