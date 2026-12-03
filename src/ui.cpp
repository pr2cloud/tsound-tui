// ui.cpp
#define _XOPEN_SOURCE_EXTENDED
#include "ui.hpp"
#include "utils.hpp"
#include <ncurses.h>
#include <algorithm>
#include <cstdio>

UI::UI() = default;

UI::~UI() {
    endwin();
}

void UI::init() {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    timeout(80);

    if (has_colors()) {
        start_color();
        use_default_colors();
        init_pair(1, COLOR_WHITE, COLOR_BLUE);    // Üst bar boş kısım
        init_pair(2, COLOR_BLACK, COLOR_CYAN);    // Üst bar ilerleme dolgusu
        init_pair(3, COLOR_CYAN, -1);             // Çalan parça vurgusu
        init_pair(4, COLOR_YELLOW, -1);           // Sanatçı & Arama vurgusu
        init_pair(5, COLOR_BLACK, COLOR_WHITE);   // Alt ayarlar barı
        init_pair(6, COLOR_CYAN, -1);             // Sütun başlıkları & kısayollar
    }
}

void UI::force_sync() {
    clearok(stdscr, TRUE);
}

int UI::list_height() const {
    int rows, cols;
    getmaxyx(stdscr, rows, cols);
    (void)cols;
    return std::max(1, rows - LIST_START_Y - FOOTER_HEIGHT - 2);
}

InputEvent UI::poll_input() {
    wint_t wch = 0;
    int res = get_wch(&wch);
    if (res == ERR) return {};

    if (res == KEY_CODE_YES) {
        switch (wch) {
            case KEY_UP:        return {true, SpecialKey::Up, 0};
            case KEY_DOWN:      return {true, SpecialKey::Down, 0};
            case KEY_LEFT:      return {true, SpecialKey::Left, 0};
            case KEY_RIGHT:     return {true, SpecialKey::Right, 0};
            case KEY_PPAGE:     return {true, SpecialKey::PageUp, 0};
            case KEY_NPAGE:     return {true, SpecialKey::PageDown, 0};
            case KEY_ENTER:     return {true, SpecialKey::Enter, 0};
            case KEY_BACKSPACE: return {true, SpecialKey::Backspace, 0};
            default:            return {};
        }
    }

    if (wch == 27) return {true, SpecialKey::Escape, 0};
    if (wch == L'\n' || wch == L'\r') return {true, SpecialKey::Enter, 0};
    if (wch == 127 || wch == 8) return {true, SpecialKey::Backspace, 0};

    return {true, SpecialKey::None, static_cast<wchar_t>(wch)};
}

UI::Layout UI::calc_layout(int cols, size_t total_tracks) const {
    Layout lay{};
    int total = std::max(1, (int)total_tracks);
    lay.num_digits = std::max(2, static_cast<int>(std::to_string(total).size()));
    lay.title_col = 3 + lay.num_digits + 2;

    lay.show_dur = (cols >= 44);
    lay.dur_col = lay.show_dur ? (cols - 6) : cols; // Sağda "00:00 " için 6 sütun

    lay.show_artist = (cols >= 68);
    int usable_right = lay.show_dur ? (lay.dur_col - 2) : (cols - 1);
    lay.artist_col = lay.show_artist ? static_cast<int>(usable_right * 0.62) : usable_right;
    return lay;
}

void UI::render(UIState& state) {
    int rows, cols;
    getmaxyx(stdscr, rows, cols);

    if (rows < 8 || cols < 28) {
        erase();
        mvprintw(0, 0, "Terminal cok kucuk");
        wnoutrefresh(stdscr);
        doupdate();
        return;
    }

    int total_list_rows = std::max(1, rows - LIST_START_Y - FOOTER_HEIGHT);
    int effective_items = std::max(1, total_list_rows - 2);

    if (state.selected < state.offset) {
        state.offset = state.selected;
    } else if (state.selected >= state.offset + effective_items) {
        state.offset = state.selected - effective_items + 1;
    }
    if (state.offset < 0) state.offset = 0;

    Layout lay = calc_layout(cols, state.tracks.size());

    erase();

    draw_header_with_progress(state, cols);
    draw_column_headers(cols, lay);
    draw_search_bar(state, cols);
    draw_track_list(state, cols, total_list_rows, lay);
    draw_footer(state, rows, cols);

    wnoutrefresh(stdscr);
    doupdate();
}

void UI::draw_header_with_progress(const UIState& state, int cols) {
    std::string header_text;
    int progress_cols = 0;

    if (state.playing_idx >= 0 && state.playing_idx < (int)state.tracks.size()) {
        const auto& tr = state.tracks[state.playing_idx];
        std::string t_cur = utils::format_time(state.time_pos);
        std::string t_tot = utils::format_time(state.duration);
        const char* icon = state.paused ? "||" : ">>";

        header_text = " " + std::string(icon) + " [" + t_cur + "/" + t_tot + "] " +
                      std::string(tr.title) + " - " + std::string(tr.artist);

        if (state.duration > 0.0) {
            double ratio = std::clamp(state.time_pos / state.duration, 0.0, 1.0);
            progress_cols = static_cast<int>(ratio * cols);
        }
    } else {
        header_text = " TSound TUI | Hazır (Çalmak için Enter'a basın)";
    }

    std::string fitted = utils::fit_utf8(header_text, cols);

    attron(COLOR_PAIR(1) | A_BOLD);
    mvhline(HEADER_Y, 0, ' ', cols);
    mvaddstr(HEADER_Y, 0, fitted.c_str());
    attroff(COLOR_PAIR(1) | A_BOLD);

    if (progress_cols > 0) {
        mvchgat(HEADER_Y, 0, progress_cols, A_BOLD, 2, nullptr);
    }
}

void UI::draw_column_headers(int cols, const Layout& lay) {
    attron(COLOR_PAIR(6) | A_BOLD);
    mvhline(COL_HEADER_Y, 0, ' ', cols);
    mvprintw(COL_HEADER_Y, 3, "%*s", lay.num_digits, "#");
    mvaddstr(COL_HEADER_Y, lay.title_col, "PARÇA ADI");
    if (lay.show_artist) {
        mvaddstr(COL_HEADER_Y, lay.artist_col, "SANATÇI");
    }
    if (lay.show_dur) {
        mvaddstr(COL_HEADER_Y, lay.dur_col, "SÜRE");
    }
    attroff(COLOR_PAIR(6) | A_BOLD);
}

void UI::draw_search_bar(const UIState& state, int cols) {
    mvhline(SEARCH_Y, 0, ' ', cols);
    if (state.search_mode) {
        attron(COLOR_PAIR(4) | A_BOLD);
        std::string s_line = " Ara (Ctrl+F): " + state.search_query + "_   [Enter] Tamam | [ESC] Temizle";
        mvaddstr(SEARCH_Y, 0, utils::fit_utf8(s_line, cols).c_str());
        attroff(COLOR_PAIR(4) | A_BOLD);
    } else if (!state.search_query.empty()) {
        attron(COLOR_PAIR(4));
        std::string s_line = " Filtre: \"" + state.search_query + "\"   [Ctrl+F] Düzenle | [ESC] Temizle";
        mvaddstr(SEARCH_Y, 0, utils::fit_utf8(s_line, cols).c_str());
        attroff(COLOR_PAIR(4));
    }
}

void UI::draw_track_list(UIState& state, int cols, int total_list_rows, const Layout& lay) {
    int right_limit = lay.show_dur ? (lay.dur_col - 2) : (cols - 1);
    int title_max_cols = lay.show_artist ? (lay.artist_col - lay.title_col - 2) : (right_limit - lay.title_col);
    int artist_max_cols = lay.show_artist ? (right_limit - lay.artist_col) : 0;

    int y = LIST_START_Y;
    int max_y = LIST_START_Y + total_list_rows;

    for (int idx = state.offset; idx < (int)state.filtered.size() && y < max_y; ++idx) {
        bool is_sel = (idx == state.selected);

        if (is_sel) {
            if (y < max_y) {
                mvhline(y, 0, ' ', cols);
                y++;
            }
            if (y >= max_y) break;
        }

        int real_idx = state.filtered[idx];
        const auto& tr = state.tracks[real_idx];
        bool is_play = (real_idx == state.playing_idx);

        if (is_sel) attron(A_REVERSE);
        mvhline(y, 0, ' ', cols);

        if (is_play) {
            if (!is_sel) attron(COLOR_PAIR(3) | A_BOLD);
            else attron(A_BOLD);
        }

        mvaddch(y, 1, is_play ? '>' : ' ');
        mvprintw(y, 3, "%0*d", lay.num_digits, real_idx + 1);
        mvaddstr(y, lay.title_col, utils::fit_utf8(tr.title, title_max_cols).c_str());

        if (lay.show_artist && artist_max_cols > 0) {
            if (!is_sel && !is_play) attron(COLOR_PAIR(4));
            mvaddstr(y, lay.artist_col, utils::fit_utf8(tr.artist, artist_max_cols).c_str());
            if (!is_sel && !is_play) attroff(COLOR_PAIR(4));
        }

        if (lay.show_dur) {
            mvaddstr(y, lay.dur_col, utils::fit_utf8(tr.duration, 5).c_str());
        }

        if (is_play) {
            if (!is_sel) attroff(COLOR_PAIR(3) | A_BOLD);
            else attroff(A_BOLD);
        }
        if (is_sel) attroff(A_REVERSE);

        y++;

        if (is_sel && y < max_y) {
            mvhline(y, 0, ' ', cols);
            y++;
        }
    }
}

void UI::draw_footer(const UIState& state, int rows, int cols) {
    int settings_y = rows - 2;
    int keys_y = rows - 1;

    attron(COLOR_PAIR(5));
    mvhline(settings_y, 0, ' ', cols);
    char settings_buf[256];
    snprintf(settings_buf, sizeof(settings_buf),
             " Parça: %d/%zu | Ses: %.0f%% | Shuffle: %s | Durum: %s",
             state.filtered.empty() ? 0 : (state.selected + 1),
             state.filtered.size(),
             state.volume,
             state.shuffle ? "AÇIK" : "KAPALI",
             state.playing_idx < 0 ? "Bekliyor" : (state.paused ? "Duraklatıldı" : "Çalıyor"));
    mvaddstr(settings_y, 0, utils::fit_utf8(settings_buf, cols).c_str());
    attroff(COLOR_PAIR(5));

    attron(COLOR_PAIR(6));
    mvhline(keys_y, 0, ' ', cols);
    const char* shortcuts = " [Enter] Çal | [Space] Duraklat | [←/→] Sar | [+/-] Ses | [n/p] Sonraki/Önceki | [s] Karışık | [Ctrl+F] Ara | [q] Çık";
    mvaddstr(keys_y, 0, utils::fit_utf8(shortcuts, cols).c_str());
    attroff(COLOR_PAIR(6));
}
