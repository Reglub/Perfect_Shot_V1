#pragma once

#include <map>
#include <string>
#include <vector>
#include "raylib.h"

// Owns all game audio: sound effects (by name) and one music track.
// Audio starts when created and everything is unloaded when destroyed (like Window).
// Based on raylib's audio_sound_loading, audio_sound_multi and audio_music_stream examples.
// Missing files are safe: they log a warning and simply play nothing.
class Audio
{
public:
    Audio();
    ~Audio();

    // Only one audio device can exist, so copying makes no sense
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    // Sound effects. 'voices' = how many copies of the sound can play at once.
    bool LoadSound(const std::string& name, const std::string& filePath, int voices = 4);
    void Play(const std::string& name);

    // Music (one track at a time). Call Update() every frame while music plays.
    bool LoadMusic(const std::string& filePath);
    void PlayMusic();
    void StopMusic();
    void SetMusicVolume(float volume);   // 0.0 to 1.0
    void Update();

private:
    struct Effect
    {
        std::vector<Sound> voices;   // [0] owns the sound data, the rest are aliases
        int next = 0;                // Which voice plays next
    };

    void UnloadEffect(Effect& effect);
    void UnloadMusic();

    std::map<std::string, Effect> m_effects;
    Music m_music = {};
    bool  m_hasMusic = false;
};
