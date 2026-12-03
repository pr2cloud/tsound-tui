// utils.hpp
#pragma once
#include "filereader.hpp"
#include <string>
#include <string_view>

namespace utils {

// UTF-8 string_view'ı terminal sütun genişliğine (max_cols) göre güvenli kırpar
std::string fit_utf8(std::string_view sv, int max_cols);

// Saniyeyi MM:SS formatına çevirir
std::string format_time(double seconds);

// Büyük/küçük harf duyarsız alt metin araması yapar
bool icontains(std::string_view haystack, std::string_view needle);

// Harici eklenti kancasını (~/.config/tsound/on_track_change.sh) tetikler
void trigger_hook(const Track& track, const char* state);

} // namespace utils
