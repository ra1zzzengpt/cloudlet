#include <cloudlet-client/core/network/domain/downloading_file_info.hpp>

DownloadingFileInfo::DownloadingFileInfo() = default;

DownloadingFileInfo::DownloadingFileInfo(std::string path)
    : path_(std::move(path)), successful_(false) { }

DownloadingFileInfo::DownloadingFileInfo(const DownloadingFileInfo& other)
    : path_(other.path_), successful_(other.successful_) { }

DownloadingFileInfo::DownloadingFileInfo(DownloadingFileInfo&& other) noexcept
    : path_(std::move(other.path_)),
      ofs_(std::move(other.ofs_)),
      successful_(std::exchange(other.successful_, true))
{
    other.path_.clear();
}

DownloadingFileInfo& DownloadingFileInfo::operator=(const DownloadingFileInfo& other)
{
    if (this != &other)
    {
        if (ofs_.is_open())
        {
            ofs_.close();
        }
        path_ = other.path_;
        successful_ = other.successful_;
    }
    return *this;
}

DownloadingFileInfo& DownloadingFileInfo::operator=(DownloadingFileInfo&& other) noexcept
{
    if (this != &other)
    {
        if (ofs_.is_open())
        {
            ofs_.close();
        }
        path_ = std::move(other.path_);
        ofs_ = std::move(other.ofs_);
        successful_ = std::exchange(other.successful_, true);
        other.path_.clear();
    }
    return *this;
}

DownloadingFileInfo::~DownloadingFileInfo()
{
    if (!successful_ && !path_.empty())
    {
        std::filesystem::remove(path_);
    }
}

void DownloadingFileInfo::set_path(std::string path)
{
    path_ = std::move(path);
}

void DownloadingFileInfo::set_ofstream(std::ofstream&& stream)
{
    ofs_ = std::move(stream);
}

void DownloadingFileInfo::set_successful(bool successful)
{
    successful_ = successful;
}

std::ofstream& DownloadingFileInfo::get_ofstream()
{
    return ofs_;
}

std::string DownloadingFileInfo::get_path()
{
    return path_;
}
