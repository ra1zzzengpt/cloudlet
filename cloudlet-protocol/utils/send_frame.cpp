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
    std::uint32_t length = static_cast<std::uint32_t>(frame.size());
    std::cout << length << std::endl;
    if (auto sent = sendAll(ssl,asBytes(length)); !sent.has_value())
    {
        return std::unexpected{sent.error()};
    }
    std::cout << length  << " length sent" << std::endl;
    if (auto sent = sendAll(ssl,frame); !sent.has_value())
    {
        return std::unexpected{sent.error()};
    }

    return {};
}
