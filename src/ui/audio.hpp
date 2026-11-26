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

private:
    bool initialized_ = false;
    bool muted_ = false;
    Mix_Music* music_ = nullptr;
    std::array<Mix_Chunk*, static_cast<size_t>(Sfx::Count)> chunks_{};
};

} // namespace balatro::ui
