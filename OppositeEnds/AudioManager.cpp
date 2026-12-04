#include "AudioManager.h"
#include <Windows.h>
#include <xaudio2.h>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>

namespace {
    std::uint32_t Read32(const unsigned char* p) {
        return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
            (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
    }
    std::uint16_t Read16(const unsigned char* p) {
        return std::uint16_t(p[0] | (std::uint16_t(p[1]) << 8));
    }
    void Warn(const char* message) { OutputDebugStringA(message); }
}

AudioManager::~AudioManager() { Shutdown(); }

void AudioManager::Initialize() {
    if (m_engine) return;
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    m_comInitialized = SUCCEEDED(com);
    if (FAILED(com) && com != RPC_E_CHANGED_MODE) {
        Warn("Opposite Ends: COM initialization failed; audio disabled.\n");
        return;
    }
    if (FAILED(XAudio2Create(&m_engine, 0, XAUDIO2_DEFAULT_PROCESSOR)) ||
        FAILED(m_engine->CreateMasteringVoice(&m_master))) {
        Warn("Opposite Ends: XAudio2 initialization failed; audio disabled.\n");
        Shutdown();
        return;
    }
    Load(m_menu, "menu_music.wav", 0.40f);
    Load(m_gameplay, "gameplay_music.wav", 0.32f);
    const char* files[] = { "click.wav", "move.wav", "blocked.wav", "death.wav",
        "win.wav", "reset.wav", "undo.wav", "crate.wav", "portal.wav",
        "ice.wav", "goal.wav", "door.wav" };
    static_assert(sizeof(files) / sizeof(files[0]) ==
        static_cast<std::size_t>(Effect::Count), "Missing audio filename");
    const float volumes[] = { 0.52f, 0.40f, 0.36f, 0.70f, 0.68f, 0.48f,
        0.48f, 0.50f, 0.58f, 0.44f, 0.56f, 0.50f };
    for (std::size_t i = 0; i < m_effects.size(); ++i)
        Load(m_effects[i], files[i], volumes[i]);
    StartMusic();
}

bool AudioManager::Load(Clip& clip, const char* filename, float volume) {
    // Match the level loader's working-directory search, including VS builds.
    const char* prefixes[] = { "", "../", "../../", "../../../" };
    for (const char* prefix : prefixes) {
        std::ifstream file(std::string(prefix) + "Media/Audio/" + filename,
            std::ios::binary);
        if (!file) continue;
        unsigned char header[12];
        if (!file.read(reinterpret_cast<char*>(header), sizeof(header)) ||
            std::memcmp(header, "RIFF", 4) || std::memcmp(header + 8, "WAVE", 4)) break;
        WAVEFORMATEX format{};
        bool haveFormat = false;
        unsigned char chunk[8];
        while (file.read(reinterpret_cast<char*>(chunk), sizeof(chunk))) {
            const auto length = Read32(chunk + 4);
            if (length > 64u * 1024u * 1024u) break;
            if (!std::memcmp(chunk, "fmt ", 4)) {
                unsigned char fmt[16];
                if (length < sizeof(fmt) || !file.read(reinterpret_cast<char*>(fmt), sizeof(fmt))) break;
                format.wFormatTag = Read16(fmt);
                format.nChannels = Read16(fmt + 2);
                format.nSamplesPerSec = Read32(fmt + 4);
                format.nAvgBytesPerSec = Read32(fmt + 8);
                format.nBlockAlign = Read16(fmt + 12);
                format.wBitsPerSample = Read16(fmt + 14);
                haveFormat = true;
                file.seekg(length - sizeof(fmt), std::ios::cur);
            } else if (!std::memcmp(chunk, "data", 4)) {
                clip.samples.resize(length);
                if (!file.read(reinterpret_cast<char*>(clip.samples.data()), length)) {
                    clip.samples.clear();
                    break;
                }
            } else {
                file.seekg(length, std::ios::cur);
            }
            if (length & 1) file.seekg(1, std::ios::cur);
            if (haveFormat && !clip.samples.empty()) break;
        }
        if (haveFormat && format.wFormatTag == WAVE_FORMAT_PCM &&
            (format.nChannels == 1 || format.nChannels == 2) &&
            format.wBitsPerSample == 16 && format.nBlockAlign == format.nChannels * 2 &&
            format.nSamplesPerSec >= 8000 && format.nSamplesPerSec <= 48000 &&
            format.nAvgBytesPerSec == format.nSamplesPerSec * format.nBlockAlign &&
            !clip.samples.empty() && clip.samples.size() % format.nBlockAlign == 0 &&
            SUCCEEDED(m_engine->CreateSourceVoice(&clip.voice, &format))) {
            clip.voice->SetVolume(volume);
            return true;
        }
        clip.samples.clear();
        break;
    }
    Warn((std::string("Opposite Ends: missing or unsupported WAV: ") + filename + "\n").c_str());
    return false;
}

void AudioManager::Stop(Clip& clip) {
    if (!clip.voice) return;
    clip.voice->Stop();
    clip.voice->FlushSourceBuffers();
}

void AudioManager::Start(Clip& clip, bool loop) {
    if (!clip.voice || clip.samples.empty()) return;
    Stop(clip);
    XAUDIO2_BUFFER buffer{};
    buffer.Flags = XAUDIO2_END_OF_STREAM;
    buffer.AudioBytes = static_cast<UINT32>(clip.samples.size());
    buffer.pAudioData = clip.samples.data();
    buffer.LoopCount = loop ? XAUDIO2_LOOP_INFINITE : 0;
    if (SUCCEEDED(clip.voice->SubmitSourceBuffer(&buffer))) clip.voice->Start();
}

void AudioManager::Destroy(Clip& clip) {
    if (clip.voice) {
        clip.voice->DestroyVoice();
        clip.voice = nullptr;
    }
    clip.samples.clear();
}

void AudioManager::StopMusic() { Stop(m_menu); Stop(m_gameplay); }
void AudioManager::StartMusic() {
    if (!m_musicEnabled) return;
    if (m_music == Music::Menu) Start(m_menu, true);
    if (m_music == Music::Gameplay) Start(m_gameplay, true);
}
void AudioManager::SetMusic(Music music) {
    if (music == m_music) return; // Do not restart a track every frame.
    StopMusic();
    m_music = music;
    StartMusic();
}
void AudioManager::Play(Effect effect) {
    if (m_effectsEnabled && effect != Effect::Count)
        Start(m_effects[static_cast<std::size_t>(effect)], false);
}
void AudioManager::SetMusicEnabled(bool enabled) {
    if (m_musicEnabled == enabled) return;
    m_musicEnabled = enabled;
    if (enabled) StartMusic(); else StopMusic();
}
void AudioManager::SetEffectsEnabled(bool enabled) {
    m_effectsEnabled = enabled;
    if (!enabled) for (auto& effect : m_effects) Stop(effect);
}
void AudioManager::Shutdown() {
    Destroy(m_menu);
    Destroy(m_gameplay);
    for (auto& effect : m_effects) Destroy(effect);
    if (m_master) { m_master->DestroyVoice(); m_master = nullptr; }
    if (m_engine) { m_engine->Release(); m_engine = nullptr; }
    if (m_comInitialized) { CoUninitialize(); m_comInitialized = false; }
    m_music = Music::None;
}
