#ifndef CLOUDLET_PROTOCOL_ERROR_HPP
#define CLOUDLET_PROTOCOL_ERROR_HPP

#include <string>

enum class ProtocolErrorType
{
    BrokenPipe,
    WouldBlock,
    ConnectionClosed,
    WriteError,
    ReadError,
    ParsePackageError,

    BytesCastError,
    InvalidError,
};

inline std::string ProtocolErrorTypeToString(const ProtocolErrorType type)
{
    switch (type)
    {
        case ProtocolErrorType::BrokenPipe: return "BrokenPipe";
        default: return "Unknown";
    }
}

struct ProtocolError
{
    ProtocolErrorType type;
    std::string message;

    [[nodiscard]] std::string to_string() const
    {
        return ProtocolErrorTypeToString(type) + ": " + message;
    }

    static ProtocolError create(ProtocolErrorType type, std::string message)
    {
        return ProtocolError{type, std::move(message)};
    }
};

#endif //CLOUDLET_PROTOCOL_ERROR_HPP
