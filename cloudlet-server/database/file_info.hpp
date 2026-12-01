//
// Created by arch on 11/30/26.
//

#ifndef CLOUDLET_FILE_HPP
#define CLOUDLET_FILE_HPP
#include <cstdint>
#include <string>

struct FileInfo
{
    std::uint32_t id;
    std::uint32_t owner_id;
    std::uintmax_t size;
    std::string path;
};

inline void to_json(nlohmann::json& j, const FileInfo& f)
{
    j = {
        {"id",f.id},
        {"owner_id",f.owner_id},
        {"size",f.size},
        {"path",f.path}
    };
}

#endif //CLOUDLET_FILE_HPP
