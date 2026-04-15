#include "AudioManager.h"
#include "ResourceManifest.h"

#include <Windows.h>
#include <mmsystem.h>
#include <tchar.h>
#include <fstream>
#include <string>
#include <cstdlib>

#pragma comment(lib, "Winmm.lib")

namespace {
const wchar_t* const kMainBgmAlias = L"pvz_bgm_main";
const char* const kAudioSettingsPath = "config/audio_settings.cfg";

std::wstring utf8ToWide(const std::string& src) {
    if (src.empty()) {
        return L"";
    }
    int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, src.c_str(), -1, nullptr, 0);
    if (sizeNeeded <= 0) {
        return std::wstring(src.begin(), src.end());
    }
    std::wstring out(sizeNeeded - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, src.c_str(), -1, &out[0], sizeNeeded);
    return out;
}
}

AudioManager::AudioManager()
    : initialized(false),
    muted(false),
    bgmPaused(false),
    currentBgmId(BgmID::MAIN_BATTLE),
    hasCurrentBgm(false),
    currentBgmLoop(true),
    masterVolume(1.0f),
    sfxVolume(1.0f),
    bgmVolume(1.0f),
    loadedFromConfig(false),
    activeBgmAlias(kMainBgmAlias) {
}

AudioManager& AudioManager::getInstance() {
    static AudioManager instance;
    return instance;
}

void AudioManager::initialize() {
    if (initialized) {
        return;
    }

    const ResourceManifest& manifest = ResourceManifest::getInstance();
    auto getAudioPath = [&](const char* key, const char* defaultPath) {
        return utf8ToWide(manifest.getOrDefault(key, defaultPath));
    };

    sfxPathMap[SfxID::PLACE_PLANT] = getAudioPath("audio.sfx.PLACE_PLANT", "res/audio/sfx/place.wav");
    sfxPathMap[SfxID::COLLECT_SUN] = getAudioPath("audio.sfx.COLLECT_SUN", "res/audio/sfx/collect.wav");
    sfxPathMap[SfxID::BULLET_HIT] = getAudioPath("audio.sfx.BULLET_HIT", "res/audio/sfx/hit.wav");
    sfxPathMap[SfxID::BULLET_ICE_HIT] = getAudioPath("audio.sfx.BULLET_ICE_HIT", "res/audio/sfx/hit_ice.wav");
    sfxPathMap[SfxID::ZOMBIE_BITE] = getAudioPath("audio.sfx.ZOMBIE_BITE", "res/audio/sfx/bite.wav");
    sfxPathMap[SfxID::CHERRY_EXPLODE] = getAudioPath("audio.sfx.CHERRY_EXPLODE", "res/audio/sfx/cherry_explode.wav");
    sfxPathMap[SfxID::POTATO_EXPLODE] = getAudioPath("audio.sfx.POTATO_EXPLODE", "res/audio/sfx/potato_explode.wav");
    sfxPathMap[SfxID::SHOVEL_PLANT] = getAudioPath("audio.sfx.SHOVEL_PLANT", "res/audio/sfx/shovel.wav");
    sfxPathMap[SfxID::ZOMBIE_DIE] = getAudioPath("audio.sfx.ZOMBIE_DIE", "res/audio/sfx/zombie_die.wav");

    bgmPathMap[BgmID::MAIN_BATTLE] = getAudioPath("audio.bgm.MAIN_BATTLE", "res/audio/bgm/main.mp3");
    bgmPathMap[BgmID::WIN] = getAudioPath("audio.bgm.WIN", "res/audio/bgm/win.mp3");
    bgmPathMap[BgmID::LOSE] = getAudioPath("audio.bgm.LOSE", "res/audio/bgm/lose.mp3");

    loadSettings();
    applySfxVolume();
    initialized = true;
}

void AudioManager::setMuted(bool isMuted) {
    bool wasMuted = muted;
    muted = isMuted;
    if (muted) {
        stopBgm();
    }
    else if (wasMuted && hasCurrentBgm) {
        playBgm(currentBgmId, currentBgmLoop);
    }
    saveSettings();
}

void AudioManager::toggleMuted() {
    setMuted(!muted);
}

bool AudioManager::playMciCommand(const std::wstring& cmd) const {
    return mciSendStringW(cmd.c_str(), nullptr, 0, nullptr) == 0;
}

float AudioManager::clampVolume(float v) {
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

void AudioManager::applySfxVolume() const {
    float finalVolume = muted ? 0.0f : (masterVolume * sfxVolume);
    DWORD channelValue = static_cast<DWORD>(finalVolume * 65535.0f);
    DWORD stereoValue = (channelValue & 0xFFFF) | ((channelValue & 0xFFFF) << 16);
    waveOutSetVolume(nullptr, stereoValue);
}

void AudioManager::applyBgmVolume() const {
    if (activeBgmAlias.empty()) {
        return;
    }
    float finalVolume = muted ? 0.0f : (masterVolume * bgmVolume);
    int mciVolume = static_cast<int>(finalVolume * 1000.0f);
    std::wstring volumeCmd = L"setaudio ";
    volumeCmd += activeBgmAlias;
    volumeCmd += L" volume to ";
    volumeCmd += std::to_wstring(mciVolume);
    playMciCommand(volumeCmd);
}

void AudioManager::setMasterVolume(float value) {
    masterVolume = clampVolume(value);
    applySfxVolume();
    applyBgmVolume();
    saveSettings();
}

void AudioManager::setSfxVolume(float value) {
    sfxVolume = clampVolume(value);
    applySfxVolume();
    saveSettings();
}

void AudioManager::setBgmVolume(float value) {
    bgmVolume = clampVolume(value);
    applyBgmVolume();
    saveSettings();
}

void AudioManager::loadSettings() {
    loadedFromConfig = false;
    std::ifstream fin(kAudioSettingsPath);
    if (!fin.is_open()) {
        return;
    }

    std::string line;
    while (std::getline(fin, line)) {
        size_t splitPos = line.find('=');
        if (splitPos == std::string::npos) {
            continue;
        }

        std::string key = line.substr(0, splitPos);
        std::string value = line.substr(splitPos + 1);
        if (key == "master_volume") {
            masterVolume = clampVolume(static_cast<float>(atof(value.c_str())));
        }
        else if (key == "bgm_volume") {
            bgmVolume = clampVolume(static_cast<float>(atof(value.c_str())));
        }
        else if (key == "sfx_volume") {
            sfxVolume = clampVolume(static_cast<float>(atof(value.c_str())));
        }
        else if (key == "muted") {
            muted = (value == "1");
        }
    }
    loadedFromConfig = true;
}

void AudioManager::saveSettings() const {
    CreateDirectoryA("config", nullptr);
    std::ofstream fout(kAudioSettingsPath, std::ios::trunc);
    if (!fout.is_open()) {
        return;
    }

    fout << "master_volume=" << masterVolume << "\n";
    fout << "bgm_volume=" << bgmVolume << "\n";
    fout << "sfx_volume=" << sfxVolume << "\n";
    fout << "muted=" << (muted ? 1 : 0) << "\n";
}

std::uint32_t AudioManager::getSfxCooldownMs(SfxID id) const {
    switch (id) {
    case SfxID::ZOMBIE_BITE:
        return 260;
    case SfxID::BULLET_HIT:
    case SfxID::BULLET_ICE_HIT:
        return 70;
    default:
        return 120;
    }
}

void AudioManager::playSfx(SfxID id) {
    if (muted || !initialized) {
        return;
    }

    auto it = sfxPathMap.find(id);
    if (it == sfxPathMap.end()) {
        return;
    }

    std::uint64_t now = static_cast<std::uint64_t>(GetTickCount64());
    std::uint32_t cooldownMs = getSfxCooldownMs(id);
    auto lastIt = sfxLastPlayTick.find(id);
    if (lastIt != sfxLastPlayTick.end() && now - lastIt->second < cooldownMs) {
        return;
    }
    sfxLastPlayTick[id] = now;

    applySfxVolume();
    PlaySoundW(it->second.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
}

void AudioManager::playBgm(BgmID id, bool loop) {
    if (muted || !initialized) {
        return;
    }

    auto it = bgmPathMap.find(id);
    if (it == bgmPathMap.end()) {
        return;
    }

    currentBgmId = id;
    currentBgmLoop = loop;
    hasCurrentBgm = true;

    stopBgm();

    std::wstring openCmd = L"open \"";
    openCmd += it->second;
    openCmd += L"\" type mpegvideo alias ";
    openCmd += activeBgmAlias;

    if (!playMciCommand(openCmd)) {
        return;
    }

    std::wstring playCmd = L"play ";
    playCmd += activeBgmAlias;
    if (loop) {
        playCmd += L" repeat";
    }
    playMciCommand(playCmd);
    applyBgmVolume();
    bgmPaused = false;
}

void AudioManager::stopBgm() {
    if (activeBgmAlias.empty()) {
        return;
    }

    std::wstring stopCmd = L"stop ";
    stopCmd += activeBgmAlias;
    playMciCommand(stopCmd);

    std::wstring closeCmd = L"close ";
    closeCmd += activeBgmAlias;
    playMciCommand(closeCmd);
    bgmPaused = false;
}

void AudioManager::pauseBgm() {
    if (muted || bgmPaused || activeBgmAlias.empty()) {
        return;
    }

    std::wstring pauseCmd = L"pause ";
    pauseCmd += activeBgmAlias;
    if (playMciCommand(pauseCmd)) {
        bgmPaused = true;
    }
}

void AudioManager::resumeBgm() {
    if (muted || !bgmPaused || activeBgmAlias.empty()) {
        return;
    }

    std::wstring resumeCmd = L"resume ";
    resumeCmd += activeBgmAlias;
    if (playMciCommand(resumeCmd)) {
        bgmPaused = false;
    }
}
