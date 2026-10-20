#ifndef CLOUDLET_SERVER_ERROR_HPP
#define CLOUDLET_SERVER_ERROR_HPP

#include <string>

#include <error/type.hpp>

struct Error
{
    ErrType type;
    std::string message;

    [[nodiscard]] std::string to_string() const;
};

#endif
