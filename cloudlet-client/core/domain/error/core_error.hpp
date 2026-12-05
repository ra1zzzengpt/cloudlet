//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_CORE_ERROR_HPP
#define CLOUDLET_CORE_ERROR_HPP
#include <cloudlet-client/core/domain/error/core_error_type.hpp>
#include <string>

struct CoreError
{
    CoreErrorType type;
    std::string message;

    static CoreError create(CoreErrorType type, std::string message)
    {
        return CoreError{type, std::move(message)};
    }
};

#endif //CLOUDLET_CORE_ERROR_HPP
