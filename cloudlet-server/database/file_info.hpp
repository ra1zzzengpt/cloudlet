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

inline void from_json(const nlohmann::json& j, FileInfo& f)
{
    f.id = j["id"].get<std::uint32_t>();
    f.owner_id = j["owner_id"].get<std::uint32_t>();
    f.size = j["size"].get<std::uintmax_t>();
    f.path = j["path"].get<std::string>();
}

#endif //CLOUDLET_FILE_HPP
