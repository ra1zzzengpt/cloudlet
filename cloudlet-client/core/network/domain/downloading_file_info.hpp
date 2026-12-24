#ifndef CLOUDLET_DOWNLOADING_FILE_INFO_HPP
#define CLOUDLET_DOWNLOADING_FILE_INFO_HPP

#include <filesystem>
#include <fstream>
#include <string>
#include <utility>

class DownloadingFileInfo final : public std::enable_shared_from_this<DownloadingFileInfo>
{
public:
    DownloadingFileInfo();
    explicit DownloadingFileInfo(std::string path);

    DownloadingFileInfo(const DownloadingFileInfo& other);
    DownloadingFileInfo(DownloadingFileInfo&& other) noexcept;

    DownloadingFileInfo& operator=(const DownloadingFileInfo& other);
    DownloadingFileInfo& operator=(DownloadingFileInfo&& other) noexcept;

    ~DownloadingFileInfo();

    void set_path(std::string path);

    void set_ofstream(std::ofstream&& stream);

    void set_successful(bool successful);

    std::ofstream& get_ofstream();

    std::string get_path();

private:
    std::string path_;
    std::ofstream ofs_;
    bool successful_ = false;
};

#endif //CLOUDLET_DOWNLOADING_FILE_INFO_HPP
