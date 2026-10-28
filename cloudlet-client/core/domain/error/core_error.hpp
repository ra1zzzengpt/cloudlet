//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_CORE_ERROR_HPP
#define CLOUDLET_CORE_ERROR_HPP
#include "core_error_type.hpp"
#include <string>

struct CoreError
{
    CoreErrorType type;
    std::string message;
};

#endif //CLOUDLET_CORE_ERROR_HPP
