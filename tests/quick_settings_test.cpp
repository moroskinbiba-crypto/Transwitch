#include <desknx/QuickSettings.hpp>
#include <cassert>
#include <cstdio>
#include <limits>

using namespace desknx::quicksettings;

void testInit() {
    QuickSettingsState qs;
    assert(!qs.isActive());
    assert(!qs.isFullyVisible());
    assert(qs.brightness() == 0.5f);
    assert(qs.bgmVolume() == 0.5f);
    assert(qs.sfxVolume() == 0.5f);
    assert(!qs.airplaneMode());
    assert(qs.wifiEnabled());
    assert(!qs.isPlaylistOpen());
}

void testShowHide() {
    QuickSettingsState qs;
    qs.show();
    assert(qs.isActive());
    qs.finishShow();
    assert(qs.isFullyVisible());
    qs.hide();
    assert(qs.isActive());
    assert(!qs.isFullyVisible());
    qs.finishHide();
    assert(!qs.isActive());
}

void testSliders() {
    QuickSettingsState qs;
    qs.adjustSlider(ItemIndex::Brightness, 0.2f);
    assert(qs.brightness() == 0.7f);
    qs.setSlider(ItemIndex::Brightness, 0.3f);
    assert(qs.brightness() == 0.3f);
    qs.adjustSlider(ItemIndex::BgmVolume, -0.6f);
    assert(qs.bgmVolume() == 0.f);  // clamped
    qs.setSlider(ItemIndex::SfxVolume, 2.0f);
    assert(qs.sfxVolume() == 1.f);  // clamped
}

void testToggles() {
    QuickSettingsState qs;
    assert(!qs.airplaneMode());
    qs.toggleAirplaneMode();
    assert(qs.airplaneMode());
    assert(qs.wifiEnabled());
    qs.toggleWifi();
    assert(!qs.wifiEnabled());
}

void testNavigation() {
    QuickSettingsState qs;
    assert(qs.selectedItem() == ItemIndex::MusicTransport);
    qs.moveVertical(1);
    assert(qs.selectedItem() == ItemIndex::MusicProgress);
    qs.moveVertical(-1);
    assert(qs.selectedItem() == ItemIndex::MusicTransport);
    qs.moveVertical(-1);
    assert(qs.selectedItem() == ItemIndex::MusicTransport);  // clamped at top
    qs.selectItem(ItemIndex::PowerActions);
    assert(qs.selectedItem() == ItemIndex::PowerActions);
}

void testMusicControlCycle() {
    QuickSettingsState qs;
    assert(qs.selectedMusicControl() == MusicControl::PlayPause);  // 1
    qs.cycleMusicControl(1);
    assert(qs.selectedMusicControl() == MusicControl::Next);       // 2
    qs.cycleMusicControl(2);
    assert(qs.selectedMusicControl() == MusicControl::Shuffle);    // 4
    qs.cycleMusicControl(-1);
    assert(qs.selectedMusicControl() == MusicControl::Repeat);     // 3
    // wrap: Prev(0) -> Count-1 backward from Prev
    qs.selectItem(ItemIndex::MusicTransport);  // just reset nav, not music
    qs.cycleMusicControl(-1);                 // from Repeat(3) -> Next(2)
    assert(qs.selectedMusicControl() == MusicControl::Next);       // 2
    // wrap forward past Playlist(5)
    qs.cycleMusicControl(4);                  // 2+4=6 -> 6%6=0 = Prev
    assert(qs.selectedMusicControl() == MusicControl::Prev);       // 0
}

void testPowerActionCycle() {
    QuickSettingsState qs;
    assert(qs.selectedPower() == PowerAction::Sleep);
    qs.cyclePowerAction(1);
    assert(qs.selectedPower() == PowerAction::Reboot);
    qs.cyclePowerAction(1);
    assert(qs.selectedPower() == PowerAction::Shutdown);
    qs.cyclePowerAction(1);
    assert(qs.selectedPower() == PowerAction::Sleep);  // wrapped
}

void testMusicState() {
    QuickSettingsState qs;
    MusicUiState m;
    m.nowPlaying = "Test Track";
    m.playing = true;
    m.shuffle = true;
    m.repeat = MusicRepeatMode::One;
    m.volume = 0.8f;
    m.positionSeconds = 30.f;
    m.durationSeconds = 200.f;
    m.currentIndex = 5;
    qs.setMusicState(m);
    const auto& s = qs.musicState();
    assert(s.nowPlaying == "Test Track");
    assert(s.playing);
    assert(s.shuffle);
    assert(s.repeat == MusicRepeatMode::One);
    assert(s.volume == 0.8f);
    assert(s.positionSeconds == 30.f);
    assert(s.durationSeconds == 200.f);
    assert(s.currentIndex == 5);
}

void testPlaylistToggle() {
    QuickSettingsState qs;
    assert(!qs.isPlaylistOpen());
    qs.openPlaylist();
    assert(qs.isPlaylistOpen());
    qs.closePlaylist();
    assert(!qs.isPlaylistOpen());
}

void testBatteryStatus() {
    QuickSettingsState qs;
    assert(qs.batteryPercent() == -1);
    assert(!qs.batteryCharging());
    qs.setBatteryStatus(75, true);
    assert(qs.batteryPercent() == 75);
    assert(qs.batteryCharging());
}

void testItemKinds() {
    assert(QuickSettingsState::isSlider(ItemIndex::Brightness));
    assert(QuickSettingsState::isSlider(ItemIndex::BgmVolume));
    assert(QuickSettingsState::isSlider(ItemIndex::SfxVolume));
    assert(!QuickSettingsState::isSlider(ItemIndex::MusicTransport));
    assert(QuickSettingsState::isToggle(ItemIndex::AirplaneMode));
    assert(QuickSettingsState::isToggle(ItemIndex::Wifi));
    assert(!QuickSettingsState::isToggle(ItemIndex::Brightness));
    assert(QuickSettingsState::isPowerActions(ItemIndex::PowerActions));
    assert(QuickSettingsState::isMusicTransport(ItemIndex::MusicTransport));
    assert(QuickSettingsState::isMusicTransport(ItemIndex::MusicProgress));
}


void testNavigationRejectsInvalidEnumsAndHandlesExtremeDeltas() {
    QuickSettingsState qs;
    qs.selectItem(ItemIndex::Brightness);
    qs.selectItem(ItemIndex::Count);
    qs.selectItem(static_cast<ItemIndex>(255));
    assert(qs.selectedItem() == ItemIndex::Brightness);

    qs.moveVertical(std::numeric_limits<int>::max());
    assert(qs.selectedItem() == ItemIndex::PowerActions);
    qs.moveVertical(std::numeric_limits<int>::min());
    assert(qs.selectedItem() == ItemIndex::MusicTransport);

    qs.cycleMusicControl(std::numeric_limits<int>::max());
    assert(qs.selectedMusicControl() == MusicControl::Next);
    qs.cycleMusicControl(std::numeric_limits<int>::min());
    assert(qs.selectedMusicControl() == MusicControl::Prev);

    qs.cyclePowerAction(std::numeric_limits<int>::min());
    assert(qs.selectedPower() == PowerAction::Reboot);
}

void testRejectsInvalidTelemetryAndSliderInputs() {
    QuickSettingsState qs;
    const float originalSfx = qs.sfxVolume();
    qs.setSlider(ItemIndex::MusicTransport, 0.9f);
    qs.adjustSlider(static_cast<ItemIndex>(255), 0.2f);
    qs.setSlider(ItemIndex::SfxVolume, std::numeric_limits<float>::quiet_NaN());
    qs.adjustSlider(ItemIndex::Brightness, std::numeric_limits<float>::infinity());
    qs.setAnimProgress(std::numeric_limits<float>::quiet_NaN());
    assert(qs.sfxVolume() == originalSfx);
    assert(qs.brightness() == 0.5f);
    assert(qs.animProgress() == 0.f);

    MusicUiState music;
    music.volume = std::numeric_limits<float>::quiet_NaN();
    music.positionSeconds = -10.f;
    music.durationSeconds = 12.f;
    music.currentIndex = -4;
    music.repeat = static_cast<MusicRepeatMode>(255);
    qs.setMusicState(music);
    assert(qs.musicState().volume == 0.f);
    assert(qs.musicState().positionSeconds == 0.f);
    assert(qs.musicState().currentIndex == 0);
    assert(qs.musicState().repeat == MusicRepeatMode::Off);

    music.volume = 4.f;
    music.positionSeconds = 20.f;
    qs.setMusicState(music);
    assert(qs.musicState().volume == 1.f);
    assert(qs.musicState().positionSeconds == 12.f);

    qs.setBatteryStatus(150, true);
    assert(qs.batteryPercent() == -1);
    assert(!qs.batteryCharging());
    qs.setBatteryStatus(100, true);
    assert(qs.batteryPercent() == 100);
    assert(qs.batteryCharging());
}

int main() {
    testInit();
    testShowHide();
    testSliders();
    testToggles();
    testNavigation();
    testMusicControlCycle();
    testPowerActionCycle();
    testMusicState();
    testPlaylistToggle();
    testBatteryStatus();
    testItemKinds();
    testNavigationRejectsInvalidEnumsAndHandlesExtremeDeltas();
    testRejectsInvalidTelemetryAndSliderInputs();
    std::puts("quick_settings_test: ok");
    return 0;
}
