#ifndef CLOUDLET_SERVER_ERROR_HPP
#define CLOUDLET_SERVER_ERROR_HPP

#include <string>

#include <cloudlet-server/error/type.hpp>

struct ServerError
{
    ErrType type;
    std::string message;

    [[nodiscard]] std::string to_string() const
    {
        return ErrType_to_string(type) + ": " + message;
    }

    static ServerError create(ErrType type, std::string message)
    {
        return ServerError{type, std::move(message)};
    }
};

#endif
