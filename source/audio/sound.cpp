#include "sound.h"

// NOTE: Some member functions share names with raylib functions (LoadSound,
// SetMusicVolume). Inside the class, '::' means "use raylib's version".

Audio::Audio()
{
    InitAudioDevice();   // From audio_sound_loading: initialize audio device
}

Audio::~Audio()
{
    // Everything must be unloaded before the audio device closes
    for (auto& entry : m_effects) UnloadEffect(entry.second);
    m_effects.clear();
    UnloadMusic();

    CloseAudioDevice();  // From audio_sound_loading: close audio device
}

//------------------------------------------------------------------------------------
// Sound effects
//------------------------------------------------------------------------------------
bool Audio::LoadSound(const std::string& name, const std::string& filePath, int voices)
{
    // Replace a sound already loaded under this name
    auto existing = m_effects.find(name);
    if (existing != m_effects.end()) { UnloadEffect(existing->second); m_effects.erase(existing); }

    // From audio_sound_loading: load WAV/OGG audio file
    Sound source = ::LoadSound(filePath.c_str());

    // If the file is missing, raylib logs a warning and returns an empty sound.
    // Stop here: making aliases of an empty sound could crash.
    if (source.frameCount == 0) return false;

    Effect effect;
    effect.voices.push_back(source);

    // From audio_sound_multi: aliases share the source's data but can play at the
    // same time, so quick repeated sounds (e.g. bounces) don't cut each other off
    for (int i = 1; i < voices; i++) effect.voices.push_back(LoadSoundAlias(source));

    m_effects[name] = effect;
    return true;
}

void Audio::Play(const std::string& name)
{
    auto it = m_effects.find(name);
    if (it == m_effects.end()) return;   // Not loaded (or file missing): play nothing

    // From audio_sound_multi: play the next voice, wrapping back to the first
    Effect& effect = it->second;
    PlaySound(effect.voices[effect.next]);
    effect.next = (effect.next + 1) % (int)effect.voices.size();
}

void Audio::UnloadEffect(Effect& effect)
{
    // From audio_sound_multi: unload aliases first, then the source that owns the data
    for (size_t i = 1; i < effect.voices.size(); i++) UnloadSoundAlias(effect.voices[i]);
    if (!effect.voices.empty()) UnloadSound(effect.voices[0]);
    effect.voices.clear();
}

//------------------------------------------------------------------------------------
// Music
//------------------------------------------------------------------------------------
bool Audio::LoadMusic(const std::string& filePath)
{
    UnloadMusic();

    // From audio_music_stream: music streams from the file instead of loading it all
    m_music = LoadMusicStream(filePath.c_str());
    m_hasMusic = (m_music.frameCount > 0);   // False if the file was missing
    return m_hasMusic;
}

void Audio::PlayMusic()
{
    if (m_hasMusic) PlayMusicStream(m_music);
}

void Audio::StopMusic()
{
    if (m_hasMusic) StopMusicStream(m_music);
}

void Audio::SetMusicVolume(float volume)
{
    if (m_hasMusic) ::SetMusicVolume(m_music, volume);
}

void Audio::Update()
{
    // From audio_music_stream: update music buffer with new stream data (every frame)
    if (m_hasMusic) UpdateMusicStream(m_music);
}

void Audio::UnloadMusic()
{
    if (m_hasMusic) UnloadMusicStream(m_music);
    m_music = {};
    m_hasMusic = false;
}