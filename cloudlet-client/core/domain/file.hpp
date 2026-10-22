//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_FILE_HPP
#define CLOUDLET_FILE_HPP
#include <string>

struct File
{
    std::string name;

    static File defaults()
    {
        return File{};
    }
};

#endif //CLOUDLET_FILE_HPP
