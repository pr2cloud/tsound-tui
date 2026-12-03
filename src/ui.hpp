// ui.hpp
#pragma once
#include "filereader.hpp"
#include <vector>
#include <string>
#include <cwchar>

enum class SpecialKey {
    None,
    Up,
    Down,
    Left,
    Right,
    PageUp,
    PageDown,
    Enter,
    Backspace,
    Escape
};

struct InputEvent {
    bool valid = false;
    SpecialKey special = SpecialKey::None;
    wchar_t ch = 0;
};

struct UIState {
    const std::vector<Track>& tracks;
    const std::vector<int>& filtered;
    int selected = 0;
    int& offset;
    int playing_idx = -1;
    bool paused = false;
    bool shuffle = false;
    double volume = 80.0;
    double time_pos = 0.0;
    double duration = 0.0;
    bool search_mode = false;
    const std::string& search_query;
};

class UI {
public:
    static constexpr int HEADER_Y = 0;
    static constexpr int COL_HEADER_Y = 1;
    static constexpr int SEARCH_Y = 2;
    static constexpr int LIST_START_Y = 3;
    static constexpr int FOOTER_HEIGHT = 2;

    UI();
    ~UI();

    void init();
    void force_sync();
    void render(UIState& state);
    InputEvent poll_input();
    int list_height() const;

private:
    struct Layout {
        int num_digits;
        int title_col;
        bool show_artist;
        int artist_col;
        bool show_dur;
        int dur_col;
    };

    Layout calc_layout(int cols, size_t total_tracks) const;
    void draw_header_with_progress(const UIState& state, int cols);
    void draw_column_headers(int cols, const Layout& lay);
    void draw_search_bar(const UIState& state, int cols);
    void draw_track_list(UIState& state, int cols, int visible_rows, const Layout& lay);
    void draw_footer(const UIState& state, int rows, int cols);
};
