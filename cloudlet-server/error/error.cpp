#include <error/error.hpp>

std::string Error::to_string() const
{
    return ErrType_to_string(type) + ": " + message;
}
