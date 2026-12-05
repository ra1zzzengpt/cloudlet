//
// Created by arch on 12/10/26.
//

#ifndef CLOUDLET_STORAGE_FILE_HPP
#define CLOUDLET_STORAGE_FILE_HPP
#include <string>

template <typename T> struct File
{
    T fstream;
    std::string path;
};

#endif //CLOUDLET_FILE_HPP
