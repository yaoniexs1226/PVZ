#pragma once

#include <map>
#include <string>
#include <cstdint>

enum class SfxID {
    PLACE_PLANT,
    COLLECT_SUN,
    BULLET_HIT,
    BULLET_ICE_HIT,
    ZOMBIE_BITE,
    CHERRY_EXPLODE,
    POTATO_EXPLODE,
    SHOVEL_PLANT,
    ZOMBIE_DIE
};

enum class BgmID {
    MAIN_BATTLE,
    WIN,
    LOSE
};

class AudioManager {
private:
    AudioManager();
    std::map<SfxID, std::wstring> sfxPathMap;
    std::map<BgmID, std::wstring> bgmPathMap;
    bool initialized;
    bool muted;
    bool bgmPaused;
    BgmID currentBgmId;
    bool hasCurrentBgm;
    bool currentBgmLoop;
    float masterVolume;
    float sfxVolume;
    float bgmVolume;
    bool loadedFromConfig;
    std::wstring activeBgmAlias;
    std::map<SfxID, std::uint64_t> sfxLastPlayTick;

    bool playMciCommand(const std::wstring& cmd) const;
    std::uint32_t getSfxCooldownMs(SfxID id) const;
    static float clampVolume(float v);
    void applySfxVolume() const;
    void applyBgmVolume() const;
    void loadSettings();
    void saveSettings() const;

public:
    static AudioManager& getInstance();
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    void initialize();
    void setMuted(bool isMuted);
    bool isMuted() const { return muted; }
    void toggleMuted();

    void setMasterVolume(float value);
    void setSfxVolume(float value);
    void setBgmVolume(float value);
    float getMasterVolume() const { return masterVolume; }
    float getSfxVolume() const { return sfxVolume; }
    float getBgmVolume() const { return bgmVolume; }
    bool isLoadedFromConfig() const { return loadedFromConfig; }

    void playSfx(SfxID id);
    void playBgm(BgmID id, bool loop = true);
    void stopBgm();
    void pauseBgm();
    void resumeBgm();
};
