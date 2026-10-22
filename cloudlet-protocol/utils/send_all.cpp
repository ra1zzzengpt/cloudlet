#include "send_all.hpp"

#include <cstdint>
#include <iostream>

#include "send/send.hpp"

std::expected<void,ProtocolError> sendAll(SSL* ssl, std::span<const std::byte> frame)
{
    std::int32_t total_sent = 0;

    while (total_sent < frame.size())
    {
        if (auto sent = sendPart(ssl, std::span{frame.data() + total_sent, frame.size() - total_sent}); sent.has_value())
        {
            total_sent += sent.value();
            std::cout << "Sent " << total_sent << " bytes" << std::endl;
        } else
        {
            if (sent.error().type == WouldBlock)
            {
                continue;
            }
            return std::unexpected{sent.error()};
        }
    }
    return {};
}
