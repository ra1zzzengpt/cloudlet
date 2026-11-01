//
// Created by arch on 10/27/26.
//

#ifndef CLOUDLET_PACKAGE_TYPE_HPP
#define CLOUDLET_PACKAGE_TYPE_HPP

enum PackageType : std::uint8_t
{
    NonState = 0,
    Ping = 1,
    Pong = 2,
    Login = 3,
    Register = 4,
    File = 5,

    Err = 255
};

#endif //CLOUDLET_PACKAGE_TYPE_HPP
