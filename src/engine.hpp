// src/engine.hpp
#pragma once
#include <mpv/client.h>
#include <string_view>

class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();

    bool init();
    void play(std::string_view path);
    void toggle_pause();
    void seek(double seconds);
    void adjust_volume(double delta);

    // Durum sorguları
    bool is_paused() const { return paused_; }
    double volume() const { return volume_; }
    double time_pos() const;
    double duration() const;

    // Olay döngüsü: parça doğal olarak bittiyse true döner
    bool poll_track_ended();

private:
    mpv_handle* mpv_ = nullptr;
    bool paused_ = false;
    double volume_ = 80.0;
};
