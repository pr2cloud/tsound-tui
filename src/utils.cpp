// utils.cpp
#define _XOPEN_SOURCE 700
#include "utils.hpp"
#include <cwchar>
#include <cwctype>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <filesystem>

namespace fs = std::filesystem;

namespace utils {

static std::wstring to_wstring_lower(std::string_view sv) {
    if (sv.empty()) return L"";
    std::string tmp(sv);
    size_t len = mbstowcs(nullptr, tmp.c_str(), 0);
    if (len == static_cast<size_t>(-1)) return L"";

    std::wstring wstr(len, L'\0');
    mbstowcs(wstr.data(), tmp.c_str(), len);
    for (wchar_t& wc : wstr) {
        wc = towlower(wc);
    }
    return wstr;
}

std::string fit_utf8(std::string_view sv, int max_cols) {
    if (max_cols <= 0 || sv.empty()) return "";
    std::string input(sv);
    std::string out;
    out.reserve(input.size());

    mbstate_t state{};
    const char* ptr = input.data();
    const char* end = input.data() + input.size();
    int used_cols = 0;

    while (ptr < end) {
        wchar_t wc;
        size_t bytes = mbrtowc(&wc, ptr, end - ptr, &state);
        if (bytes == (size_t)-1 || bytes == (size_t)-2 || bytes == 0) {
            ptr++;
            state = mbstate_t{};
            continue;
        }
        int w = wcwidth(wc);
        if (w < 0) w = 0;
        if (used_cols + w > max_cols) break;

        out.append(ptr, bytes);
        used_cols += w;
        ptr += bytes;
    }
    return out;
}

std::string format_time(double seconds) {
    if (seconds < 0) return "00:00";
    int total = static_cast<int>(seconds);
    char buf[16];
    snprintf(buf, sizeof(buf), "%02d:%02d", total / 60, total % 60);
    return buf;
}

bool icontains(std::string_view haystack, std::string_view needle) {
    if (needle.empty()) return true;
    std::wstring w_hay = to_wstring_lower(haystack);
    std::wstring w_ndl = to_wstring_lower(needle);
    if (w_ndl.empty()) return true;
    return w_hay.find(w_ndl) != std::wstring::npos;
}

void trigger_hook(const Track& track, const char* state) {
    const char* home = getenv("HOME");
    if (!home) return;
    fs::path hook = fs::path(home) / ".config/tsound/on_track_change.sh";
    if (fs::exists(hook)) {
        std::string cmd = "\"" + hook.string() + "\" \"" + state + "\" \"" +
                          std::string(track.artist) + "\" \"" + std::string(track.title) + "\" >/dev/null 2>&1 &";
        int res = system(cmd.c_str());
        (void)res;
    }
}

} // namespace utils
