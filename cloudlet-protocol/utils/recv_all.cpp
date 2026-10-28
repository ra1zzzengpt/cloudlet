#include "recv_all.hpp"

#include <cstdint>

#include "recv/recv.hpp"

std::expected<void,ProtocolError> recvAll(SSL* ssl, std::span<std::byte> frame)
{
    std::int32_t total_received = 0;
    while (total_received < frame.size())
    {
        if (auto received = recvPart(ssl, std::span{frame.data() + total_received, frame.size() - total_received}); received.has_value())
        {
            total_received += received.value();
        } else
        {
            if (received.error().type == ProtocolErrorType::WouldBlock)
            {
                continue;
            }
            return std::unexpected{received.error()};
        }
    }
    return {};
}
