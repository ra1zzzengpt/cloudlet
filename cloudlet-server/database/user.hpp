//
// Created by arch on 10/27/26.
//

#ifndef CLOUDLET_USER_HPP
#define CLOUDLET_USER_HPP

#include <cstdint>
#include <string>

struct User
{
    std::uint32_t id;
    std::string login;
    std::string password;
    bool admin;
};

#endif //CLOUDLET_USER_HPP
