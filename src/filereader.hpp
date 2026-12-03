// filereader.Hpp
#pragma once
#include <string>
#include <string_view>
#include <vector>
#include <filesystem>

struct Track {
    std::string_view title;
    std::string_view artist;
    std::string_view duration;
    std::string_view path;
};

class FileReader {
public:
    std::vector<Track> tracks;

    static void scan_directory(const std::filesystem::path& music_dir, const std::string& tsv_path);
    bool load_tsv(const std::string& tsv_path);

private:
    std::string raw_buffer_;
};
