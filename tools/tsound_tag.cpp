// tsound_tag.cpp
#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <cstdio>
#include <cstdlib>
#include <array>

namespace fs = std::filesystem;

struct TagData {
    std::string title;
    std::string artist;
    std::string album;
};

// Kabuk komutları için tek tırnak kaçış güvenliği
std::string shell_escape(const std::string& s) {
    std::string out = "'";
    for (char c : s) {
        if (c == '\'') out += "'\\''";
        else out += c;
    }
    out += "'";
    return out;
}

std::string exec_capture(const std::string& cmd) {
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

TagData read_tags(const fs::path& file) {
    TagData tags;
    std::string esc = shell_escape(file.string());

    tags.title  = exec_capture("ffprobe -v quiet -show_entries format_tags=title -of default=nw=1:nk=1 " + esc);
    tags.artist = exec_capture("ffprobe -v quiet -show_entries format_tags=artist -of default=nw=1:nk=1 " + esc);
    tags.album  = exec_capture("ffprobe -v quiet -show_entries format_tags=album -of default=nw=1:nk=1 " + esc);

    // OGG/FLAC dosyalarında etiketler stream seviyesinde olabilir
    if (tags.title.empty())
        tags.title  = exec_capture("ffprobe -v quiet -show_entries stream_tags=title -of default=nw=1:nk=1 " + esc);
    if (tags.artist.empty())
        tags.artist = exec_capture("ffprobe -v quiet -show_entries stream_tags=artist -of default=nw=1:nk=1 " + esc);
    if (tags.album.empty())
        tags.album  = exec_capture("ffprobe -v quiet -show_entries stream_tags=album -of default=nw=1:nk=1 " + esc);

    return tags;
}

bool write_tags(const fs::path& file, const TagData& new_tags, bool has_title, bool has_artist, bool has_album) {
    fs::path tmp_file = file.parent_path() / (".tmp_" + file.filename().string());

    std::string cmd = "ffmpeg -y -v quiet -i " + shell_escape(file.string()) + " -map 0 -c copy";
    if (has_title)  cmd += " -metadata title="  + shell_escape(new_tags.title);
    if (has_artist) cmd += " -metadata artist=" + shell_escape(new_tags.artist);
    if (has_album)  cmd += " -metadata album="  + shell_escape(new_tags.album);
    cmd += " " + shell_escape(tmp_file.string());

    int ret = std::system(cmd.c_str());
    if (ret != 0 || !fs::exists(tmp_file)) {
        if (fs::exists(tmp_file)) fs::remove(tmp_file);
        return false;
    }

    std::error_code ec;
    fs::rename(tmp_file, file, ec);
    if (ec) {
        fs::remove(tmp_file);
        return false;
    }
    return true;
}

void print_usage(const char* prog) {
    std::cout << "Kullanım:\n"
              << "  Etiketleri oku : " << prog << " <dosya_yolu>\n"
              << "  Etiketleri yaz : " << prog << " <dosya_yolu> [--title \"Ad\"] [--artist \"Sanatçı\"] [--album \"Albüm\"]\n\n"
              << "Örnek:\n"
              << "  " << prog << " sarki.mp3\n"
              << "  " << prog << " sarki.mp3 --title \"Calling\" --artist \"Sound\" --album \"Single\"\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    std::string arg1 = argv[1];
    if (arg1 == "-h" || arg1 == "--help") {
        print_usage(argv[0]);
        return 0;
    }

    fs::path file(arg1);
    if (!fs::exists(file) || !fs::is_regular_file(file)) {
        std::cerr << "Hata: Dosya bulunamadı -> " << file << "\n";
        return 1;
    }

    // Sadece dosya yolu verildiyse oku ve göster
    if (argc == 2) {
        TagData tags = read_tags(file);
        std::cout << "Dosya  : " << file.filename().string() << "\n"
                  << "Title  : " << (tags.title.empty()  ? "(boş)" : tags.title)  << "\n"
                  << "Artist : " << (tags.artist.empty() ? "(boş)" : tags.artist) << "\n"
                  << "Album  : " << (tags.album.empty()  ? "(boş)" : tags.album)  << "\n";
        return 0;
    }

    TagData new_tags;
    bool has_title = false, has_artist = false, has_album = false;

    for (int i = 2; i < argc; ++i) {
        std::string opt = argv[i];
        if ((opt == "--title" || opt == "-t") && i + 1 < argc) {
            new_tags.title = argv[++i];
            has_title = true;
        } else if ((opt == "--artist" || opt == "-a") && i + 1 < argc) {
            new_tags.artist = argv[++i];
            has_artist = true;
        } else if ((opt == "--album" || opt == "-l") && i + 1 < argc) {
            new_tags.album = argv[++i];
            has_album = true;
        } else {
            std::cerr << "Bilinmeyen veya eksik parametre: " << opt << "\n";
            print_usage(argv[0]);
            return 1;
        }
    }

    if (!has_title && !has_artist && !has_album) {
        print_usage(argv[0]);
        return 1;
    }

    if (write_tags(file, new_tags, has_title, has_artist, has_album)) {
        std::cout << "Etiketler güncellendi: " << file.filename().string() << "\n";
        TagData updated = read_tags(file);
        std::cout << "  Title  : " << updated.title << "\n"
                  << "  Artist : " << updated.artist << "\n"
                  << "  Album  : " << updated.album << "\n";
        return 0;
    } else {
        std::cerr << "Hata: Etiketler yazılamadı (sistemde 'ffmpeg' kurulu olduğundan emin olun).\n";
        return 1;
    }
}
