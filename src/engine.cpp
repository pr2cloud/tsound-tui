// src/engine.cpp
#include "engine.hpp"
#include <string>
#include <algorithm>
#include <cstdio>
#include <unistd.h>
#include <fcntl.h>

AudioEngine::AudioEngine() = default;

AudioEngine::~AudioEngine() {
    if (mpv_) {
        mpv_terminate_destroy(mpv_);
        mpv_ = nullptr;
    }
}

bool AudioEngine::init() {
    mpv_ = mpv_create();
    if (!mpv_) return false;

    mpv_set_option_string(mpv_, "vo", "null");
    mpv_set_option_string(mpv_, "vid", "no");
    mpv_set_option_string(mpv_, "terminal", "no");
    mpv_set_option_string(mpv_, "msg-level", "all=no");
    mpv_set_option_string(mpv_, "ao", "pipewire,pulse,alsa");

    // ALSA/PipeWire başlangıç uyarılarının ncurses ekranını bozmasını önle
    int saved_stderr = dup(STDERR_FILENO);
    int devnull = open("/dev/null", O_WRONLY);
    if (devnull >= 0) dup2(devnull, STDERR_FILENO);

    int status = mpv_initialize(mpv_);

    if (saved_stderr >= 0) {
        dup2(saved_stderr, STDERR_FILENO);
        close(saved_stderr);
    }
    if (devnull >= 0) close(devnull);

    if (status < 0) return false;

    mpv_set_property(mpv_, "volume", MPV_FORMAT_DOUBLE, &volume_);
    return true;
}

void AudioEngine::play(std::string_view path) {
    if (!mpv_) return;
    std::string path_str(path);
    const char* cmd[] = {"loadfile", path_str.c_str(), nullptr};
    mpv_command(mpv_, cmd);

    paused_ = false;
    int flag = 0;
    mpv_set_property(mpv_, "pause", MPV_FORMAT_FLAG, &flag);
}

void AudioEngine::toggle_pause() {
    if (!mpv_) return;
    paused_ = !paused_;
    int flag = paused_ ? 1 : 0;
    mpv_set_property(mpv_, "pause", MPV_FORMAT_FLAG, &flag);
}

void AudioEngine::seek(double seconds) {
    if (!mpv_) return;
    std::string sec_str = std::to_string(seconds);
    const char* cmd[] = {"seek", sec_str.c_str(), "relative", nullptr};
    mpv_command(mpv_, cmd);
}

void AudioEngine::adjust_volume(double delta) {
    if (!mpv_) return;
    volume_ = std::clamp(volume_ + delta, 0.0, 130.0);
    mpv_set_property(mpv_, "volume", MPV_FORMAT_DOUBLE, &volume_);
}

double AudioEngine::time_pos() const {
    if (!mpv_) return 0.0;
    double pos = 0.0;
    mpv_get_property(mpv_, "time-pos", MPV_FORMAT_DOUBLE, &pos);
    return pos;
}

double AudioEngine::duration() const {
    if (!mpv_) return 0.0;
    double dur = 0.0;
    mpv_get_property(mpv_, "duration", MPV_FORMAT_DOUBLE, &dur);
    return dur;
}

bool AudioEngine::poll_track_ended() {
    if (!mpv_) return false;
    bool ended = false;
    while (true) {
        mpv_event* event = mpv_wait_event(mpv_, 0);
        if (event->event_id == MPV_EVENT_NONE) break;
        if (event->event_id == MPV_EVENT_END_FILE) {
            auto* eof = static_cast<mpv_event_end_file*>(event->data);
            if (eof->reason == MPV_END_FILE_REASON_EOF) {
                ended = true;
            }
        }
    }
    return ended;
}
