#pragma once

#include <array>
#include <cstddef>
#include <vector>

// XAudio2 is already linked by the game's x64 Visual Studio configurations.
struct IXAudio2;
struct IXAudio2MasteringVoice;
struct IXAudio2SourceVoice;

class AudioManager {
public:
    enum class Music { None, Menu, Gameplay };
    enum class Effect { Click, Move, Blocked, Death, Win, Reset, Undo,
                        Crate, Portal, Ice, Goal, Door, Count };

    AudioManager() = default;
    ~AudioManager();
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    void Initialize();
    void Shutdown();
    void SetMusic(Music music);
    void Play(Effect effect);
    void SetMusicEnabled(bool enabled);
    void SetEffectsEnabled(bool enabled);
    bool MusicEnabled() const { return m_musicEnabled; }
    bool EffectsEnabled() const { return m_effectsEnabled; }

private:
    struct Clip {
        std::vector<unsigned char> samples;
        IXAudio2SourceVoice* voice = nullptr;
    };
    bool Load(Clip& clip, const char* filename, float volume);
    static void Stop(Clip& clip);
    static void Start(Clip& clip, bool loop);
    static void Destroy(Clip& clip);
    void StopMusic();
    void StartMusic();

    IXAudio2* m_engine = nullptr;
    IXAudio2MasteringVoice* m_master = nullptr;
    bool m_comInitialized = false;
    bool m_musicEnabled = true;
    bool m_effectsEnabled = true;
    Music m_music = Music::None;
    Clip m_menu;
    Clip m_gameplay;
    std::array<Clip, static_cast<std::size_t>(Effect::Count)> m_effects;
};
