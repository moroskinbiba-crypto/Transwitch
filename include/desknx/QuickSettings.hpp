#pragma once

// Quick Settings overlay domain: the state machine behind HomeNX's
// QuickSettingsOverlay — sliders, toggles, power actions, and the music
// transport controls.
//
// Mirrors HomeNX QuickSettingsOverlay.hpp: ItemIndex (the panel rows),
// MusicControl (the transport buttons), and PowerAction (the power menu).
// This file owns the state and the navigation rules; it does not own
// rendering, input polling, or the audio device.
//
// Threading: all mutators are single-caller (the main update loop).
// The render thread reads only const accessors.

#include <cstdint>
#include <cmath>
#include <string>

namespace desknx::quicksettings {

// ---- Panel items (matches HomeNX ItemIndex) ------------------------------

enum class ItemIndex : unsigned char {
    MusicTransport = 0,
    MusicProgress,
    BgmVolume,
    SfxVolume,
    Brightness,
    AirplaneMode,
    Wifi,
    PowerActions,
    Count
};

constexpr int kItemCount = static_cast<int>(ItemIndex::Count);

// ---- Music transport controls --------------------------------------------

enum class MusicControl : unsigned char {
    Prev = 0,
    PlayPause,
    Next,
    Repeat,
    Shuffle,
    Playlist,
    Count
};

constexpr int kMusicControlCount = static_cast<int>(MusicControl::Count);

// ---- Power actions -------------------------------------------------------

enum class PowerAction : unsigned char {
    Sleep = 0,
    Reboot,
    Shutdown,
    Count
};

constexpr int kPowerActionCount = static_cast<int>(PowerAction::Count);

// ---- Repeat mode (HomeNX MusicRepeatMode) --------------------------------

enum class MusicRepeatMode : unsigned char {
    Off = 0,
    All,    // advance to next track on end
    One,    // repeat the current track
};

// ---- UI state snapshot (read by the render thread) -----------------------

struct MusicUiState {
    std::string nowPlaying;
    bool        playing{false};
    bool        shuffle{false};
    MusicRepeatMode repeat{MusicRepeatMode::Off};
    float       volume{0.4f};       // 0..1
    float       positionSeconds{0.f};
    float       durationSeconds{0.f};
    int         currentIndex{0};
};

// ---- Quick Settings state machine ----------------------------------------

class QuickSettingsState final {
public:
    // ---- Visibility -------------------------------------------------------

    void show()    { m_active = true; m_animating = true; m_animProgress = 0.f; }
    void hide()    { m_animating = true; m_animProgress = 0.f; }
    void finishShow() { m_animating = false; m_animProgress = 1.f; }
    void finishHide() { m_active = false; m_animating = false; m_animProgress = 0.f; }

    bool isActive()       const { return m_active || m_animating; }
    bool isFullyVisible() const { return m_active && !m_animating; }
    float animProgress()  const { return m_animProgress; }
    void setAnimProgress(float p) {
        if (std::isfinite(p)) m_animProgress = clamp01(p);
    }

    // ---- Navigation ------------------------------------------------------

    ItemIndex selectedItem() const { return m_selectedItem; }

    void moveVertical(int dir) {
        const long long next =
            static_cast<long long>(m_selectedItem) + static_cast<long long>(dir);
        const int idx = next < 0 ? 0 :
            (next >= kItemCount ? kItemCount - 1 : static_cast<int>(next));
        m_selectedItem = static_cast<ItemIndex>(idx);
    }

    void selectItem(ItemIndex item) {
        if (item < ItemIndex::Count)
            m_selectedItem = item;
    }

    // ---- Music transport navigation -------------------------------------

    MusicControl selectedMusicControl() const { return m_selectedMusicControl; }

    void cycleMusicControl(int dir) {
        // Reduce the delta before adding it. This keeps INT_MIN/INT_MAX safe.
        int idx = (static_cast<int>(m_selectedMusicControl) +
                   (dir % kMusicControlCount)) % kMusicControlCount;
        if (idx < 0) idx += kMusicControlCount;
        m_selectedMusicControl = static_cast<MusicControl>(idx);
    }

    // ---- Power action navigation ----------------------------------------

    PowerAction selectedPower() const { return m_selectedPower; }

    void cyclePowerAction(int dir) {
        // Reduce the delta before adding it. This keeps INT_MIN/INT_MAX safe.
        int idx = (static_cast<int>(m_selectedPower) +
                   (dir % kPowerActionCount)) % kPowerActionCount;
        if (idx < 0) idx += kPowerActionCount;
        m_selectedPower = static_cast<PowerAction>(idx);
    }

    // ---- Sliders (brightness, BGM volume, SFX volume) -------------------

    // All sliders are 0..1 internally (HomeNX uses 0..1 for brightness and
    // 0..0.6 for volume, but the UI normalises to 0..1 for drawing).
    void adjustSlider(ItemIndex item, float delta) {
        if (!isSlider(item) || !std::isfinite(delta)) return;
        float& target = sliderRef(item);
        target = clamp01(target + delta);
    }

    void setSlider(ItemIndex item, float value) {
        if (!isSlider(item) || !std::isfinite(value)) return;
        sliderRef(item) = clamp01(value);
    }

    float brightness() const { return m_brightness; }
    float bgmVolume()   const { return m_bgmVolume; }
    float sfxVolume()   const { return m_sfxVolume; }

    // ---- Toggles ----------------------------------------------------------

    bool airplaneMode() const { return m_airplaneMode; }
    bool wifiEnabled()  const { return m_wifiEnabled; }

    void toggleAirplaneMode() { m_airplaneMode = !m_airplaneMode; }
    void toggleWifi()         { m_wifiEnabled = !m_wifiEnabled; }

    // ---- Music state (fed by the audio device) ---------------------------

    const MusicUiState& musicState() const { return m_music; }
    void setMusicState(const MusicUiState& state) {
        m_music = state;
        if (!std::isfinite(m_music.volume)) m_music.volume = 0.f;
        m_music.volume = clamp01(m_music.volume);
        if (!std::isfinite(m_music.positionSeconds) || m_music.positionSeconds < 0.f)
            m_music.positionSeconds = 0.f;
        if (!std::isfinite(m_music.durationSeconds) || m_music.durationSeconds < 0.f)
            m_music.durationSeconds = 0.f;
        if (m_music.durationSeconds > 0.f &&
            m_music.positionSeconds > m_music.durationSeconds)
            m_music.positionSeconds = m_music.durationSeconds;
        if (m_music.currentIndex < 0) m_music.currentIndex = 0;
        if (static_cast<unsigned>(m_music.repeat) >
            static_cast<unsigned>(MusicRepeatMode::One))
            m_music.repeat = MusicRepeatMode::Off;
    }

    // ---- Playlist overlay ------------------------------------------------

    bool isPlaylistOpen() const { return m_playlistOpen; }
    void openPlaylist()  { m_playlistOpen = true; }
    void closePlaylist() { m_playlistOpen = false; }

    // ---- Battery / status (fed by hardware polling) ----------------------

    void setBatteryStatus(int percent, bool charging) {
        m_batteryPercent = (percent < 0 || percent > 100) ? -1 : percent;
        m_batteryCharging = m_batteryPercent >= 0 && charging;
    }
    int  batteryPercent()  const { return m_batteryPercent; }
    bool batteryCharging() const { return m_batteryCharging; }

    // ---- Item kinds (for navigation logic) --------------------------------

    static bool isSlider(ItemIndex item) {
        return item == ItemIndex::BgmVolume
            || item == ItemIndex::SfxVolume
            || item == ItemIndex::Brightness;
    }
    static bool isToggle(ItemIndex item) {
        return item == ItemIndex::AirplaneMode || item == ItemIndex::Wifi;
    }
    static bool isPowerActions(ItemIndex item) {
        return item == ItemIndex::PowerActions;
    }
    static bool isMusicTransport(ItemIndex item) {
        return item == ItemIndex::MusicTransport || item == ItemIndex::MusicProgress;
    }

private:
    static float clamp01(float value) {
        return value < 0.f ? 0.f : (value > 1.f ? 1.f : value);
    }

    float& sliderRef(ItemIndex item) {
        if (item == ItemIndex::Brightness) return m_brightness;
        if (item == ItemIndex::BgmVolume)  return m_bgmVolume;
        return m_sfxVolume;  // SfxVolume
    }

    bool        m_active{false};
    bool        m_animating{false};
    float       m_animProgress{0.f};

    ItemIndex     m_selectedItem{ItemIndex::MusicTransport};
    MusicControl m_selectedMusicControl{MusicControl::PlayPause};
    PowerAction  m_selectedPower{PowerAction::Sleep};

    float       m_brightness{0.5f};
    float       m_bgmVolume{0.5f};
    float       m_sfxVolume{0.5f};
    bool        m_airplaneMode{false};
    bool        m_wifiEnabled{true};

    MusicUiState m_music{};

    bool        m_playlistOpen{false};

    int         m_batteryPercent{-1};
    bool        m_batteryCharging{false};
};

} // namespace desknx::quicksettings
