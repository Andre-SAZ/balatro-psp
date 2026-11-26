#include "audio.hpp"

namespace balatro::ui {

AudioManager::~AudioManager() {
    shutdown();
}

bool AudioManager::init() {
    if (initialized_) return true;

    Mix_Init(MIX_INIT_OGG);
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) < 0) {
        return false;
    }

    Mix_AllocateChannels(12);

    static constexpr const char* kSfxPaths[static_cast<size_t>(Sfx::Count)] = {
        "assets/sounds/button.ogg",
        "assets/sounds/cancel.ogg",
        "assets/sounds/card1.ogg",
        "assets/sounds/cardSlide1.ogg",
        "assets/sounds/chips1.ogg",
        "assets/sounds/multhit1.ogg",
        "assets/sounds/coin1.ogg",
        "assets/sounds/tarot1.ogg",
        "assets/sounds/win.ogg",
    };

    for (size_t i = 0; i < chunks_.size(); ++i) {
        chunks_[i] = Mix_LoadWAV(kSfxPaths[i]);
        if (chunks_[i]) {
            Mix_VolumeChunk(chunks_[i], 92);
        }
    }

    music_ = Mix_LoadMUS("assets/sounds/music1.ogg");
    Mix_VolumeMusic(48);

    initialized_ = true;
    return true;
}

void AudioManager::shutdown() {
    if (!initialized_) return;

    Mix_HaltMusic();
    Mix_HaltChannel(-1);

    if (music_) {
        Mix_FreeMusic(music_);
        music_ = nullptr;
    }
    for (auto& c : chunks_) {
        if (c) {
            Mix_FreeChunk(c);
            c = nullptr;
        }
    }

    Mix_CloseAudio();
    Mix_Quit();
    initialized_ = false;
}

void AudioManager::startMusic() {
    if (!initialized_ || !music_) return;
    if (!Mix_PlayingMusic()) {
        Mix_PlayMusic(music_, -1);
    }
    if (muted_) {
        Mix_VolumeMusic(0);
    }
}

void AudioManager::play(Sfx sfx) {
    if (!initialized_ || muted_) return;
    const size_t idx = static_cast<size_t>(sfx);
    if (idx < chunks_.size() && chunks_[idx]) {
        Mix_PlayChannel(-1, chunks_[idx], 0);
    }
}

void AudioManager::toggleMute() {
    if (!initialized_) return;
    muted_ = !muted_;
    Mix_VolumeMusic(muted_ ? 0 : 48);
}

} // namespace balatro::ui
