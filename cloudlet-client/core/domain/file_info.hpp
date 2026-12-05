//
// Created by arch on 10/22/26.
//

#ifndef CLOUDLET_FILE_INFO_HPP
#define CLOUDLET_FILE_INFO_HPP
#include <string>
#include <cstdint>
#include <nlohmann/json.hpp>

struct FileInfo
{
    std::uint32_t id;
    std::uintmax_t size;
    std::string path;

    static FileInfo defaults()
    {
        return FileInfo{};
    }

    bool operator==(const FileInfo &) const = default;
};

inline void to_json(nlohmann::json& j, const FileInfo& f)
{
    j = {
        {"id",f.id},
        {"size",f.size},
        {"path",f.path}
    };
}

inline void from_json(const nlohmann::json& j, FileInfo& f)
{
    f.id = j["id"].get<std::uint32_t>();
    f.size = j["size"].get<std::uintmax_t>();
    f.path = j["path"].get<std::string>();
}


#endif //CLOUDLET_FILE_INFO_HPP
