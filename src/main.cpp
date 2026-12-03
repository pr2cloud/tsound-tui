//  main.cpp
#include "filereader.hpp"
#include "engine.hpp"
#include "utils.hpp"
#include "ui.hpp"
#include <clocale>
#include <cwchar>
#include <cstdio>
#include <algorithm>
#include <random>
#include <unistd.h>
#include <fcntl.h>

namespace fs = std::filesystem;

int main(int argc, char* argv[]) {
    setlocale(LC_ALL, "");
    setlocale(LC_NUMERIC, "C");

    const std::string tsv_file = "playlist.tsv";
    if (argc > 1 && fs::exists(argv[1])) {
        FileReader::scan_directory(argv[1], tsv_file);
    }

    FileReader reader;
    if (!reader.load_tsv(tsv_file)) {
        printf("Kullanım: %s /muzik/klasoru/yolu\n", argv[0]);
        return 1;
    }

    AudioEngine engine;
    if (!engine.init()) {
        fprintf(stderr, "Ses motoru (libmpv) başlatılamadı.\n");
        return 1;
    }

    // TUI açıkken PipeWire/ALSA uyarılarının ekranı bozmasını tamamen engelle
    int saved_stderr = dup(STDERR_FILENO);
    int devnull = open("/dev/null", O_WRONLY);
    if (devnull >= 0) dup2(devnull, STDERR_FILENO);

    UI ui;
    ui.init();

    std::vector<int> filtered;
    std::string search_query;
    bool search_mode = false;

    auto rebuild_filter = [&]() {
        filtered.clear();
        for (int i = 0; i < (int)reader.tracks.size(); ++i) {
            if (utils::icontains(reader.tracks[i].title, search_query) ||
                utils::icontains(reader.tracks[i].artist, search_query)) {
                filtered.push_back(i);
            }
        }
    };
    rebuild_filter();

    int selected = 0;
    int offset = 0;
    int playing_idx = -1;
    bool shuffle = false;
    std::mt19937 rng(std::random_device{}());

    auto play_track = [&](int real_idx) {
        if (real_idx < 0 || real_idx >= (int)reader.tracks.size()) return;
        engine.play(reader.tracks[real_idx].path);
        playing_idx = real_idx;
        ui.force_sync(); // Parça değişiminde tüm ekranı senkronize yenile
        utils::trigger_hook(reader.tracks[real_idx], "playing");
    };

    auto play_next = [&]() {
        if (reader.tracks.empty()) return;
        if (shuffle) {
            std::uniform_int_distribution<int> dist(0, (int)reader.tracks.size() - 1);
            play_track(dist(rng));
        } else if (playing_idx + 1 < (int)reader.tracks.size()) {
            play_track(playing_idx + 1);
        }
    };

    bool running = true;
    while (running) {
        if (selected >= (int)filtered.size()) {
            selected = std::max(0, (int)filtered.size() - 1);
        }

        UIState state{
            reader.tracks,
            filtered,
            selected,
            offset,
            playing_idx,
            engine.is_paused(),
            shuffle,
            engine.volume(),
            engine.time_pos(),
            engine.duration(),
            search_mode,
            search_query
        };

        ui.render(state);

        if (engine.poll_track_ended()) {
            play_next();
        }

        InputEvent ev = ui.poll_input();
        if (!ev.valid) continue;

        if (search_mode) {
            if (ev.special == SpecialKey::Escape) {
                search_mode = false;
                search_query.clear();
                rebuild_filter();
                selected = offset = 0;
            } else if (ev.special == SpecialKey::Enter) {
                search_mode = false;
            } else if (ev.special == SpecialKey::Backspace) {
                if (!search_query.empty()) {
                    while (!search_query.empty() && (search_query.back() & 0xC0) == 0x80) {
                        search_query.pop_back();
                    }
                    if (!search_query.empty()) search_query.pop_back();
                    rebuild_filter();
                    selected = offset = 0;
                }
            } else if (ev.special == SpecialKey::None && ev.ch >= 32) {
                char mb[MB_CUR_MAX];
                mbstate_t mbs{};
                size_t len = wcrtomb(mb, ev.ch, &mbs);
                if (len != static_cast<size_t>(-1) && len > 0) {
                    search_query.append(mb, len);
                    rebuild_filter();
                    selected = offset = 0;
                }
            }
            continue;
        }

        // Normal mod tuşları
        if (ev.special != SpecialKey::None) {
            switch (ev.special) {
                case SpecialKey::Up:       if (selected > 0) selected--; break;
                case SpecialKey::Down:     if (selected + 1 < (int)filtered.size()) selected++; break;
                case SpecialKey::PageUp:   selected = std::max(0, selected - ui.list_height()); break;
                case SpecialKey::PageDown:
                    if (!filtered.empty())
                        selected = std::min((int)filtered.size() - 1, selected + ui.list_height());
                    break;
                case SpecialKey::Right:    if (playing_idx >= 0) engine.seek(5.0); break;
                case SpecialKey::Left:     if (playing_idx >= 0) engine.seek(-5.0); break;
                case SpecialKey::Enter:    if (!filtered.empty()) play_track(filtered[selected]); break;
                case SpecialKey::Escape:
                    if (!search_query.empty()) {
                        search_query.clear();
                        rebuild_filter();
                        selected = offset = 0;
                    }
                    break;
                default: break;
            }
        } else {
            switch (ev.ch) {
                case L'q': case L'Q': running = false; break;
                case L'/': case 6: // '/' veya Ctrl+F
                    search_mode = true;
                    break;
                case L'k': if (selected > 0) selected--; break;
                case L'j': if (selected + 1 < (int)filtered.size()) selected++; break;
                case L' ':
                    if (playing_idx >= 0) {
                        engine.toggle_pause();
                        utils::trigger_hook(reader.tracks[playing_idx], engine.is_paused() ? "paused" : "playing");
                    }
                    break;
                case L'+': case L'=': engine.adjust_volume(5.0); break;
                case L'-': case L'_': engine.adjust_volume(-5.0); break;
                case L'n': play_next(); break;
                case L'p': if (playing_idx > 0) play_track(playing_idx - 1); break;
                case L's': shuffle = !shuffle; break;
            }
        }
    }

    if (saved_stderr >= 0) {
        dup2(saved_stderr, STDERR_FILENO);
        close(saved_stderr);
    }
    if (devnull >= 0) close(devnull);

    return 0;
}
