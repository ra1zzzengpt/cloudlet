//
// Created by arch on 10/27/26.
//

#ifndef CLOUDLET_PACKAGE_TYPE_HPP
#define CLOUDLET_PACKAGE_TYPE_HPP

enum class PackageType : std::uint8_t
{
    NON_STATE = 0,
    PING = 1,
    PONG = 2,
    LOGIN = 3,
    REGISTER = 4,
    FILE = 5,
    FILE_INFO = 6,

    ERR = 255
};

#endif //CLOUDLET_PACKAGE_TYPE_HPP
