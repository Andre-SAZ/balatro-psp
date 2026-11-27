#pragma once

#include <SDL2/SDL_mixer.h>
#include <array>
#include <cstdint>

namespace balatro::ui {

enum class Sfx : uint8_t {
    Button = 0,
    Cancel,
    CardSelect,
    CardSlide,
    Chips,
    MultHit,
    Coin,
    Tarot,
    Win,
    Count
};

class AudioManager {
public:
    AudioManager() = default;
    ~AudioManager();

    bool init();
    void shutdown();

    void play(Sfx sfx);
    void startMusic();
    void toggleMute();
    bool isMuted() const { return muted_; }

    void setMusicVolume(int percent);
    void setSfxVolume(int percent);
    int musicVolume() const { return musicVolume_; }
    int sfxVolume() const { return sfxVolume_; }

private:
    void applyVolumes();

    bool initialized_ = false;
    bool muted_ = false;
    int musicVolume_ = 40;
    int sfxVolume_ = 70;
    Mix_Music* music_ = nullptr;
    std::array<Mix_Chunk*, static_cast<size_t>(Sfx::Count)> chunks_{};
};

} // namespace balatro::ui
