// filereader.cpp
#include "filereader.hpp"
#include "utils.hpp"
#include <fstream>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <array>

namespace fs = std::filesystem;

static std::pair<std::string, std::string> parse_filename(const std::string& stem) {
    size_t sep = stem.find(" - ");
    if (sep != std::string::npos) {
        return {stem.substr(0, sep), stem.substr(sep + 3)};
    }
    return {"Bilinmeyen Sanatçı", stem};
}

static std::string shell_escape(const std::string& s) {
    std::string out = "'";
    for (char c : s) {
        if (c == '\'') out += "'\\''";
        else out += c;
    }
    out += "'";
    return out;
}

static std::string sanitize_tsv(std::string s) {
    for (char& c : s) {
        if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    }
    return s;
}

static std::string exec_capture(const std::string& cmd) {
    std::array<char, 256> buffer{};
    std::string result;
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return "";
    while (fgets(buffer.data(), buffer.size(), pipe) != nullptr) {
        result += buffer.data();
    }
    pclose(pipe);
    while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) {
        result.pop_back();
    }
    return result;
}

void FileReader::scan_directory(const fs::path& music_dir, const std::string& tsv_path) {
    std::ofstream out(tsv_path, std::ios::binary);
    if (!out) return;

    const std::vector<std::string> exts = {".mp3", ".flac", ".ogg", ".wav", ".m4a", ".opus"};
    std::vector<fs::path> files;

    for (const auto& entry : fs::recursive_directory_iterator(music_dir, fs::directory_options::skip_permission_denied)) {
        if (!entry.is_regular_file()) continue;
        std::string ext = entry.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); });
        if (std::find(exts.begin(), exts.end(), ext) != exts.end()) {
            files.push_back(entry.path());
        }
    }

    std::sort(files.begin(), files.end());

    size_t total = files.size();
    for (size_t i = 0; i < total; ++i) {
        const auto& p = files[i];
        auto [fallback_artist, fallback_title] = parse_filename(p.stem().string());
        std::string title = fallback_title;
        std::string artist = fallback_artist;
        std::string dur_str = "--:--";

        std::string esc = shell_escape(p.string());

        // Tek ffprobe çağrısı ile süre ve etiketleri oku
        std::string raw = exec_capture(
            "ffprobe -v quiet -show_entries format=duration:format_tags=title,artist,album_artist:stream_tags=title,artist "
            "-of default=nw=1 " + esc
        );

        size_t pos = 0;
        while (pos < raw.size()) {
            size_t end = raw.find('\n', pos);
            if (end == std::string::npos) end = raw.size();
            std::string line = raw.substr(pos, end - pos);
            if (!line.empty() && line.back() == '\r') line.pop_back();

            size_t eq = line.find('=');
            if (eq != std::string::npos) {
                std::string key = line.substr(0, eq);
                std::string val = sanitize_tsv(line.substr(eq + 1));

                // Anahtarı küçük harfe çevir (TAG:TITLE -> tag:title)
                std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) { return std::tolower(c); });

                if (!val.empty()) {
                    if (key == "duration") {
                        double sec = std::atof(val.c_str());
                        if (sec > 0.0) dur_str = utils::format_time(sec);
                    } else if (key == "tag:title") {
                        title = val;
                    } else if (key == "tag:artist" || key == "tag:album_artist") {
                        artist = val;
                    }
                }
            }
            pos = end + 1;
        }

        printf("\rTaranıyor: [%zu/%zu] ", i + 1, total);
        fflush(stdout);

        out << title << '\t' << artist << '\t' << dur_str << '\t' << p.string() << '\n';
    }

    if (total > 0) printf("\n");
}

bool FileReader::load_tsv(const std::string& tsv_path) {
    std::ifstream in(tsv_path, std::ios::binary | std::ios::ate);
    if (!in) return false;

    std::streamsize size = in.tellg();
    if (size <= 0) return false;

    in.seekg(0, std::ios::beg);
    raw_buffer_.resize(static_cast<size_t>(size));
    if (!in.read(raw_buffer_.data(), size)) return false;

    tracks.clear();
    std::string_view view(raw_buffer_);
    size_t start = 0;

    while (start < view.size()) {
        size_t end = view.find('\n', start);
        if (end == std::string_view::npos) end = view.size();

        std::string_view line = view.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);

        if (!line.empty()) {
            size_t t1 = line.find('\t');
            size_t t2 = (t1 != std::string_view::npos) ? line.find('\t', t1 + 1) : std::string_view::npos;
            size_t t3 = (t2 != std::string_view::npos) ? line.find('\t', t2 + 1) : std::string_view::npos;

            if (t1 != std::string_view::npos && t2 != std::string_view::npos && t3 != std::string_view::npos) {
                tracks.push_back({
                    line.substr(0, t1),
                    line.substr(t1 + 1, t2 - t1 - 1),
                    line.substr(t2 + 1, t3 - t2 - 1),
                    line.substr(t3 + 1)
                });
            }
        }
        start = end + 1;
    }
    return !tracks.empty();
}
