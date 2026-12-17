#include <switch.h>
#include <switch/applets/hid_la.h>
#include <switch/applets/album_la.h>
#include <switch/applets/friends_la.h>
#include <switch/services/audctl.h>
#include <switch/services/nifm.h>
#include <switch/services/lbl.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <desknx/Protocol.hpp>
#include <desknx/SafeReplace.hpp>
#include "../include/desknx/Model.hpp"
#include "../include/desknx/LibraryGrid.hpp"
#include "../include/desknx/DottedGrid.hpp"
#include "../include/desknx/WorkspaceOps.hpp"
#include "../include/desknx/HomeNXGridAdapter.hpp"
#include "../include/desknx/ShutdownPersistence.hpp"
#include "../include/desknx/CoalescedLayoutSaveScheduler.hpp"
#include "../include/desknx/Layout.hpp"
#include "../include/desknx/ProductionPersistence.hpp"
#include "../include/desknx/WorkspaceStorage.hpp"
#include "../include/desknx/ThemeVisualPolicy.hpp"
#include "../include/desknx/StorageControlPlane.hpp"
#include "../include/desknx/GenerationSafeReplace.hpp"
#include "../include/desknx/StorageMigrations.hpp"
#include "../include/desknx/SettingsFile.hpp"
#include "../include/desknx/LaunchHistory.hpp"
#include "catalog.hpp"
#include "slaunch_applications.hpp"
#include "../include/desknx/Diagnostics.hpp"
#include "../include/desknx/Localization.hpp"
#include "../include/desknx/WidgetLayout.hpp"
#include "../include/desknx/WidgetSensors.hpp"
#include "catalog_view.hpp"
#include "../include/desknx/Artwork.hpp"
#include "FontRenderer.hpp"
#include "IconCache.hpp"
#include "../include/desknx/ArtworkRequestPolicy.hpp"
#include "../include/desknx/BitmapFont.hpp"
#include <desknx/VisualContracts.hpp>
#include "../include/desknx/RendererStatePolicy.hpp"
#include "../include/desknx/RendererStateRecovery.hpp"
#include "../include/desknx/RuntimeMetrics.hpp"
#include "WorkspaceBackgroundCache.hpp"
#include "SteamGridDbService.hpp"
#include "desknx/WidgetConfig.hpp"
#include <desknx/StorageStats.hpp>
#include <desknx/NetworkStatus.hpp>
#include <desknx/ControllerStatus.hpp>
#include "SvgIconCache.hpp"
#include "VisualEngine.hpp"
#include "UiComponents.hpp"
#include "TileRenderer.hpp"
#include "SystemTelemetry.hpp"
#include "../include/desknx/UiMotion.hpp"
#include "../include/desknx/ModalLayer.hpp"
#include "../include/desknx/SurfaceManager.hpp"
#include "../include/desknx/InputOwnership.hpp"

#include <algorithm>
#include <atomic>
#include <iterator>
#include <array>
#include <cctype>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <ctime>
#include <dirent.h>
#include <fstream>
#include <filesystem>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <utility>
#include <unordered_map>
#include <vector>
#include <map>
#include <memory>

namespace {
using namespace desknx::model;
constexpr int SW = 1280, SH = 720, COLS = Columns, ROWS = Rows;
constexpr int CW = desknx::ui::HomeWorkspaceGridLayout::CellWidth;
constexpr int CH = desknx::ui::HomeWorkspaceGridLayout::CellHeight;
constexpr int GX = desknx::ui::HomeWorkspaceGridLayout::GapX;
constexpr int GY = desknx::ui::HomeWorkspaceGridLayout::GapY;
constexpr int LEFT = desknx::ui::HomeWorkspaceGridLayout::Left;
constexpr int TOP = desknx::ui::HomeWorkspaceGridLayout::Top;
constexpr int VisibleDeskTabs=desknx::ui::WorkspaceDockLayout::VisibleTabCount;
constexpr int MAX_ITEMS = MaxItems, MAX_DESKS = MaxDesks;
// NsApplicationView flag bits follow SLaunch's documented mapping.
constexpr u32 NsViewFlagIsGameCard = BIT(6);
constexpr const char* CFG_DIR = "sdmc:/switch/DeskNX";
constexpr const char* CFG_FILE = "sdmc:/switch/DeskNX/layout.tsv";
constexpr const char* CFG_TMP = "sdmc:/switch/DeskNX/layout.tmp";
constexpr const char* CFG_BACKUP_BASE = "sdmc:/switch/DeskNX/layout.corrupt";
constexpr const char* CFG_BAK_FILE = "sdmc:/switch/DeskNX/layout.bak";
constexpr const char* ACTIVE_WORKSPACE_FILE = "sdmc:/switch/DeskNX/active-workspace.dat";
constexpr const char* ACTIVE_WORKSPACE_TMP = "sdmc:/switch/DeskNX/active-workspace.tmp";
constexpr const char* ACTIVE_WORKSPACE_BAK = "sdmc:/switch/DeskNX/active-workspace.bak";
constexpr int UiCornerRadius = 10;
size_t layoutRecoveredTiles = 0, layoutDroppedTiles = 0;
constexpr const char* HISTORY_FILE = "sdmc:/switch/DeskNX/recent.tsv";
constexpr const char* HISTORY_TMP = "sdmc:/switch/DeskNX/recent.tmp";
constexpr const char* HISTORY_BAK_FILE = "sdmc:/switch/DeskNX/recent.bak";
constexpr const char* CALENDAR_NOTES_FILE = "sdmc:/switch/DeskNX/calendar-notes.tsv";
constexpr const char* CALENDAR_NOTES_TMP = "sdmc:/switch/DeskNX/calendar-notes.tmp";
constexpr const char* CALENDAR_NOTES_BAK = "sdmc:/switch/DeskNX/calendar-notes.bak";
constexpr const char* FAVORITES_FILE = "sdmc:/switch/DeskNX/favorites.tsv";
constexpr const char* FAVORITES_TMP = "sdmc:/switch/DeskNX/favorites.tmp";
constexpr const char* FAVORITES_BAK = "sdmc:/switch/DeskNX/favorites.bak";
constexpr const char* SETTINGS_FILE = "sdmc:/switch/DeskNX/settings.ini";
constexpr const char* SETTINGS_TMP = "sdmc:/switch/DeskNX/settings.tmp";
constexpr const char* SETTINGS_BAK = "sdmc:/switch/DeskNX/settings.bak";
constexpr const char* MEDIA_ROOT = "sdmc:/switch/DeskNX/media";
constexpr const char* GAME_ICON_OVERRIDES_DIR = "sdmc:/switch/DeskNX/media/game-icons";
constexpr const char* GAME_NAME_OVERRIDES_FILE = "sdmc:/switch/DeskNX/cache/game-overrides.tsv";
constexpr const char* GAME_NAME_OVERRIDES_TMP = "sdmc:/switch/DeskNX/cache/game-overrides.tmp";
constexpr const char* ALBUM_ROOT = "sdmc:/Nintendo/Album";

struct Color { Uint8 r, g, b, a; };
Color BG{10,14,22,255};
Color WHITE{246,248,252,255};
Color MUTED{145,158,180,255}, BLUE{83,157,255,255};
Color GREEN{52,211,153,255}, RED{255,99,112,255};
Color THEME_TOP{16,27,44,255}, THEME_BOTTOM{9,17,31,255};
std::array<Color,12> COLORS{{
    {91,145,226,255},{53,169,151,255},{155,116,226,255},{222,151,83,255},
    {218,105,133,255},{79,169,206,255},{147,171,94,255},{113,130,158,255},
    {242,85,65,255},{45,212,191,255},{236,72,153,255},{250,204,21,255}
}};
int themeIndex=0; // 0 = Windows 98, 1 = SOCOMA; accent colours are independent.
int accentColorIndex=-1; // -1 = follow selected theme, 0..11 = explicit palette colour.
bool languageRussian=true;
int iconStyle=0; // 0 clean SVG, 1 soft SVG, 2 SVG badge
int headerStyle=0; // 0 glass bar, 1 tactical rail, 2 minimal floating
int dockStyle=0;   // 0 glass dock, 1 segmented rail, 2 floating dock
int surfaceOpacity=255; // 0..255; scales all soft surfaces and widget cards
int selectionStyle=0;   // 0 outline, 1 accent rail, 2 halo, 3 corner brackets
bool motionEffects=false; // optional one-shot screen fade on screen changes
Uint32 uiTransitionStart=0;
std::uint32_t lastUiScreenState=UINT32_MAX;
std::string wallpaperPath, fontPath, iconPackPath, steamGridDbApiKey;
bool launcherSettingsSavePending=false;
Uint32 launcherSettingsSaveDue=0;
struct LauncherSettingsSaveJob { std::string contents; std::uint64_t storageGeneration{0}; };
enum class LauncherSettingsSaveStatus { Success, SdUnavailable, OpenFailed, WriteFailed, TempCommitFailed, PublishFailed, FinalCommitFailed };
SDL_Thread* launcherSettingsSaveThread=nullptr;
std::unique_ptr<LauncherSettingsSaveJob> activeLauncherSettingsSaveJob;
SDL_atomic_t launcherSettingsSaveDone{};
LauncherSettingsSaveStatus launcherSettingsSaveOutcome=LauncherSettingsSaveStatus::Success;
std::uint64_t layoutMutationRevision=0;
std::unordered_map<std::string,std::string> gameNameOverrides;
std::string pendingGameIconTitleId;

enum class MediaPickerType { Wallpaper, Font, IconPack, WorkspaceBackground, GameIcon };
struct MediaEntry { std::string name, path; bool directory{false}; };
bool mediaPickerOpen=false;
MediaPickerType mediaPickerType=MediaPickerType::Wallpaper;
std::string mediaPickerDirectory;
std::vector<MediaEntry> mediaPickerEntries;
int mediaPickerIndex=0, mediaPickerOffset=0;

SDL_Window* window = nullptr;
SDL_Renderer* renderer = nullptr;
desknx::visual::VisualEngine gVisualEngine;
desknx::ui::UiComponents gUiComponents;
desknx::ui::TileRenderer gTileRenderer;
desknx::ui::SurfaceManager gSurfaceManager;
desknx::ui::ModalLayer gModalLayer;
bool rendererVsync=false;
std::vector<Workspace> desks;
std::vector<Candidate> catalogue;
SDL_mutex* catalogueMutex = nullptr;
SDL_mutex* ipcMutex = nullptr;
SDL_mutex* storageCommitMutex = nullptr;
desknx::storage::ControlPlane gStorageControlPlane;
SDL_Thread* catalogueThread = nullptr;
SDL_atomic_t catalogueStop{};
struct CatalogueScanRequest {
    bool forceRefresh{false};
    bool reinitializeNs{false};
    std::uint64_t storageGeneration{0};
};
CatalogueScanRequest catalogueRefreshRequest{true, true, 0};
CatalogueScanRequest catalogueInitialRequest{false, false, 0};
#ifdef DESKNX_SYSTEM_APPLET
SDL_Thread* heartbeatThread = nullptr;
SDL_atomic_t heartbeatRunning{};
SDL_atomic_t heartbeatError{};
#endif
bool catalogueReady = false, catalogueScanComplete = false, catalogueTruncated = false;
bool catalogueSnapshotStale = false;
bool catalogueNsAvailable = false;
Uint32 catalogueNsError = 0;
size_t catalogueGameCount = 0, catalogueNroCount = 0;
uint64_t catalogueRevision = 0, catalogueViewRevision = 0, recentLaunchRevision = 0;
std::vector<Candidate> visibleCatalogueCache;
uint64_t visibleCacheCatalogueRevision = UINT64_MAX;
uint64_t visibleCacheViewRevision = UINT64_MAX;
uint64_t visibleCacheRecentRevision = UINT64_MAX;
bool layoutLoaded = false, layoutNeedsMigration = false, catalogueWarningShown = false;
bool layoutSaveBlocked = false;
bool layoutUserModified = false;
bool defaultLayoutPending = false;
uint64_t persistedLayoutShapeHash = 0;
bool persistedLayoutShapeKnown = false;
bool layoutPrimaryNeedsRewrite = true;
bool activeWorkspaceMarkerPending=false;
Uint32 activeWorkspaceMarkerDue=0;
bool activeWorkspaceMarkerKnown=false;
std::string persistedActiveWorkspaceMarker;
struct LayoutSaveJob {
    // Full saves own an immutable model copy. Marker-only saves carry just the
    // active index/name and the already-persisted shape hash; they never copy tiles.
    std::vector<Workspace> workspaceSnapshot;
    int activeWorkspace{0};
    std::string serializedLayout;
    std::string activeWorkspaceState;
    std::string previousActiveMarker;
    uint64_t persistedShapeHash{0};
    uint64_t shapeHash{0};
    bool persistedShapeKnown{false};
    bool primaryNeedsRewrite{true};
    bool needsMigration{false};
    bool rewritePrimary{false};
    bool markerOnly{false};
    bool previousMarkerKnown{false};
    std::uint64_t storageGeneration{0};
};
struct LayoutSaveOutcome {
    bool success{false};
    bool blocked{false};
    bool primaryWritten{false};
    bool markerWritten{false};
    bool markerOnly{false};
    uint64_t shapeHash{0};
    char message[128]{};
};
std::unique_ptr<LayoutSaveJob> activeLayoutSaveJob;
SDL_Thread* layoutSaveThread=nullptr;
SDL_atomic_t layoutSaveDone{};
LayoutSaveOutcome layoutSaveOutcome{};
desknx::persistence::CoalescedLayoutSaveScheduler layoutSaveScheduler{2000};

enum class AuxiliarySaveSlot : std::size_t {
    Favorites, History, CalendarNotes, GameNames,
    SteamGridPreview, SteamGridArtwork, GameIcon, Count
};
constexpr std::size_t AuxiliarySaveSlotCount=static_cast<std::size_t>(AuxiliarySaveSlot::Count);
struct AuxiliaryFileSaveJob {
    std::string contents;
    std::string sourcePath;
    std::string temporaryPath;
    std::string targetPath;
    std::string backupPath;
    std::string directory;
    std::vector<std::string> obsoletePaths;
    std::string tempCommitOperation;
    std::string publishCommitOperation;
    std::string failureMessage;
    std::string invalidateGameData;
    std::uint64_t maximumSourceBytes{2u*1024u*1024u};
    bool copySourceToTemporary{false};
    bool commitOnly{false};
};
struct AuxiliarySaveBatch {
    std::array<AuxiliaryFileSaveJob,AuxiliarySaveSlotCount> jobs{};
    std::uint64_t storageGeneration{0};
    std::array<bool,AuxiliarySaveSlotCount> present{};
};
struct AuxiliarySaveOutcome {
    std::array<bool,AuxiliarySaveSlotCount> success{};
    std::array<char,128> messages[AuxiliarySaveSlotCount]{};
};
std::array<AuxiliaryFileSaveJob,AuxiliarySaveSlotCount> pendingAuxiliarySaveJobs{};
std::array<bool,AuxiliarySaveSlotCount> pendingAuxiliarySaveValid{};
std::array<Uint32,AuxiliarySaveSlotCount> pendingAuxiliarySaveDue{};
std::unique_ptr<AuxiliarySaveBatch> activeAuxiliarySaveBatch;
SDL_Thread* auxiliarySaveThread=nullptr;
SDL_atomic_t auxiliarySaveDone{};
AuxiliarySaveOutcome auxiliarySaveOutcome{};

bool enqueueLayoutSave(bool markerOnly=false);
void pumpAuxiliarySaves(bool waitForCompletion=false);
desknx::steamgriddb::CacheStorageContext steamGridDbStorageContext();
void drainAuxiliarySaves();
void pumpAsyncLayoutSaver(bool waitForCompletion=false);
void drainAsyncLayoutSaver();
struct ConsoleUserProfile { AccountUid uid{}; std::string nickname; };
std::vector<ConsoleUserProfile> consoleUsers;
bool consoleUsersLoaded=false, userPickerOpen=false, uiHasSelectedUser=false;
bool accountServiceReady=false;
bool setsysServiceReady=false;
int userPickerIndex=0;
AccountUid uiSelectedUser{};
std::string selectedUserLabel="SELECT PLAYER";
bool sameAccountUid(const AccountUid& a,const AccountUid& b);
FontRenderer gFontRenderer;
IconCache gIconCache;
desknx::runtime::RollingMetrics gRuntimeMetrics;
desknx::ui::MotionController gMotionController;
desknx::ui::MotionTrack gTileFocusTransition{};
int gMotionWorkspace=-1,gMotionSelectedX=-1,gMotionSelectedY=-1;
float gTileFocusProgress=1.0f;

void changeMotionMode(int direction) noexcept {
    const int current=static_cast<int>(gMotionController.mode());
    const int next=(current+direction+3)%3;
    const auto mode=static_cast<desknx::ui::MotionMode>(next);
    gMotionController.setMode(mode);
    motionEffects=mode!=desknx::ui::MotionMode::Reduced;
}
WorkspaceBackgroundCache gWorkspaceBackgroundCache;
desknx::steamgriddb::SteamGridDbService gSteamGridDbService;
enum class SteamGridDbPickerView { Matches, Assets };
bool steamGridDbPickerOpen=false, steamGridDbOfflineFallback=false, steamGridDbApplyPending=false, steamGridDbStartupPruned=false;
bool steamGridDbPreviewAppliedNotified=false;
std::uint64_t steamGridDbCacheMutationHandledRevision=0;
std::uint64_t steamGridDbCacheSnapshotHandledRevision=0;
bool steamGridDbCacheInspectRequested=false;
bool steamGridDbCacheInspectUsesSelectedKind=true;
bool steamGridDbRestorePending=false;
desknx::steamgriddb::SteamGridDbCache::TitleSnapshot steamGridDbCacheSnapshot;
bool steamGridDbTouchTracking=false, steamGridDbTouchDragged=false;
SDL_FingerID steamGridDbTouchFingerId=0;
int steamGridDbTouchStartX=0, steamGridDbTouchStartY=0;
int steamGridDbMatchIndex=0, steamGridDbMatchOffset=0;
int steamGridDbKindIndex=1, steamGridDbAssetOffset=0;
std::string steamGridDbPreviewLoadedPath;
SDL_Texture* steamGridDbPreviewTexture=nullptr;
uint64_t steamGridDbPreviewRevision=UINT64_MAX;
std::uint64_t steamGridDbPreviewStorageGeneration=0;
SteamGridDbPickerView steamGridDbPickerView=SteamGridDbPickerView::Matches;
VectorIconCache gVectorIconCache;
using HistoryEntry = desknx::launch_history::Entry;
std::vector<HistoryEntry> recentLaunches;
std::map<std::string,std::string> calendarNotes;
std::vector<std::string> favoriteTitleIds;
std::uint64_t favoritesRevision=0;
std::vector<Tile> favoritesView;
// Widget collections are rebuilt only when their source revisions change.
std::vector<Tile> widgetFavoritesCache;
std::vector<Tile> widgetGameLibraryRecentCache;
std::vector<Tile> widgetGameLibraryAlphabeticalCache;
std::uint64_t widgetCollectionCatalogueRevision=UINT64_MAX;
std::uint64_t widgetCollectionFavoritesRevision=UINT64_MAX;
std::uint64_t widgetCollectionRecentRevision=UINT64_MAX;
bool favoritesOpen=false, recentGamesOnly=false, gameLibraryMode=false;
int favoritesIndex=0, favoritesOffset=0;
enum class ModalListTouchMode : std::uint8_t { None, Recent, Favorites, RemoveFavorite, WorkspacePicker, MediaPicker };
enum class SettingsTouchMode : std::uint8_t { None, Row, Decrease, Increase };
bool settingsTouchTracking=false,settingsTouchMoved=false;
SDL_FingerID settingsTouchFingerId=0;
int settingsTouchStartX=0,settingsTouchStartY=0,settingsTouchStartLocal=0,settingsTouchSetting=-1;
SettingsTouchMode settingsTouchMode=SettingsTouchMode::None;
bool modalListTouchTracking=false,modalListTouchMoved=false;
SDL_FingerID modalListTouchFingerId=0;
int modalListTouchStartX=0,modalListTouchStartY=0,modalListTouchStartIndex=0;
ModalListTouchMode modalListTouchMode=ModalListTouchMode::None;
bool widgetEditorOpen=false;
int widgetEditorRow=0;
Kind widgetEditorKind=Kind::Clock;
struct PdmQuerySnapshot {
    char titleId[17]{};
    bool available{false};
    uint64_t playtimeSeconds{0}, lastPlayed{0};
    uint32_t launchCount{0}, initRc{0}, queryRc{0};
};
SDL_Thread* playStatsThread=nullptr;
SDL_mutex* playStatsMutex=nullptr;
SDL_atomic_t playStatsDone{};
PdmQuerySnapshot playStatsResult{};
std::string pendingPlayStatsTitle;
Uint32 pendingPlayStatsDue=0;
bool playStatsPending=false;
std::string catalogueQuery;
desknx::catalog_view::FilterMode catalogueFilter=desknx::catalog_view::FilterMode::All;
desknx::catalog_view::SortMode catalogueSort=desknx::catalog_view::SortMode::Name;
int deskIndex=0, selectedX=0, selectedY=0, listIndex=0, listOffset=0, battery=-1;
int batteryChargerType=-1;
struct JoyconBatteryState {
    bool connected{false};
    int level{-1}; // libnx reports 0..4, not an exact percentage.
    bool charging{false};
};
JoyconBatteryState joyconLeft{},joyconRight{};

bool joyconBatteryAvailable=false;
std::string atmosphereVersion;
bool atmosphereVersionAvailable=false,atmosphereVersionChecked=false;
Uint32 nextAtmosphereVersionRetryTick=0;
uint64_t sdFreeBytes=0, sdTotalBytes=0;
uint64_t processRamUsed=0,processRamTotal=0;
size_t installedGameCount=0,installedHomebrewCount=0;
bool storageStatsAvailable=false,storageStatsFresh=false,processRamStatsAvailable=false;
Uint32 lastStorageUpdate=0;
SDL_Thread* storageStatsThread=nullptr;
SDL_mutex* storageStatsMutex=nullptr;
SDL_atomic_t storageStatsStop{};
uint64_t backgroundSdFreeBytes=0,backgroundSdTotalBytes=0;
Uint64 backgroundStorageUpdatedAt=0,backgroundStorageMountGeneration=0;
// The ControlPlane itself stays behind storageCommitMutex. Render code reads
// this atomic generation mirror without blocking behind fsdevCommitDevice.
std::atomic<std::uint64_t> storageMountGenerationSnapshot{0};
bool backgroundStorageStatsAvailable=false;

bool systemPcbTemperatureAvailable=false, systemSocTemperatureAvailable=false;
float systemPcbTemperature=-1.0f, systemSocTemperature=-1.0f;
bool systemCpuClockAvailable=false, systemGpuClockAvailable=false;
std::uint32_t systemCpuClockHz=0, systemGpuClockHz=0;

std::unordered_map<std::string,uint64_t> nroSizeCache;
std::unordered_map<std::string,std::vector<std::string>> tileTitleWrapCache;
bool widgetPickerMode=false;
desknx::catalog_view::FilterMode widgetPickerPreviousFilter=desknx::catalog_view::FilterMode::All;
desknx::catalog_view::SortMode widgetPickerPreviousSort=desknx::catalog_view::SortMode::Name;
std::string widgetPickerPreviousQuery;
SDL_FingerID catalogueTouchFingerId=0;
bool catalogueTouchActive=false, catalogueTouchMoved=false;
bool touchPressActive=false;
// A normal-mode tile tap selects; a deliberate second tap opens it.
int lastHomeTapX=-1,lastHomeTapY=-1,lastHomeTapDesk=-1;
Uint32 lastHomeTapTick=0;
SDL_FingerID touchPressFingerId=0;
// A finger-down on any UI control owns the pointer until its matching release,
// including immediate one-tap actions that do not start a screen-local gesture.
desknx::input::ExclusivePointerCapture<SDL_FingerID> gUiPointerCapture;
int touchPressStartX=0, touchPressStartY=0;
int touchDragOffsetX=0, touchDragOffsetY=0;
int catalogueTouchStartY=0, catalogueTouchRow=0, lastCatalogueTap=-1;
Uint32 lastCatalogueTapTick=0;
bool editing=false, dragging=false, listOpen=false, recentOpen=false, systemMenu=false, appSettingsMenu=false, diagnosticsOpen=false, workspaceMenu=false, workspaceSettingsMenu=false, workspacePicker=false, workspacePickerMoveTile=false, deletePrompt=false, workspaceAppearanceResetPrompt=false, running=true;
int recentIndex=0, recentOffset=0, systemMenuIndex=0, appSettingsIndex=0, appSettingsOffset=0, appSettingsCategory=0, workspaceMenuIndex=0, workspaceSettingsIndex=0, workspacePickerIndex=0, workspacePickerOffset=0, workspaceDeleteFocus=desknx::ui::WorkspaceDeleteConfirmationInitialFocus, workspaceAppearanceResetFocus=desknx::ui::WorkspaceAppearanceResetConfirmationLayout::initialFocus, lastWorkspaceTabTap=-1;
bool resetAppearancePrompt=false;
int resetAppearanceFocus=1;
bool workspaceSettingsReturnToLauncher=false;
// Focus loss invalidates held-stick repeat state on the next controller poll.
bool gInputFocusResetPending=false;
bool quickSettingsOpen=false;
int quickSettingsIndex=0;
bool quickSettingsSnapshotLoaded=false;
bool quickSettingsSnapshotLoading=false;
Uint32 quickSettingsSnapshotTick=0;
bool quickAirplaneMode=false,quickWifiEnabled=false,quickBluetoothEnabled=false,quickSoundMuted=false;
bool quickAirplaneAvailable=false,quickWifiAvailable=false,quickBluetoothAvailable=false,
     quickSoundAvailable=false,quickBrightnessAvailable=false,
     quickInternetAvailable=false,quickInternetConnected=false;
NifmInternetConnectionType quickConnectionType=NifmInternetConnectionType_WiFi;
desknx::widgets::network::ConnectionState quickInternetConnectionState=
    desknx::widgets::network::ConnectionState::Unknown;
desknx::widgets::controllers::Snapshot controllerStatusSnapshot{};
Uint64 quickSettingsDataUpdatedAt=0;
float quickBrightness=0.5f;
unsigned quickWifiStrength=0;
AudioTarget quickAudioTarget=AudioTarget_Speaker;
std::string quickNetworkStatus="NETWORK STATUS UNAVAILABLE";
struct RuntimeFrameMetrics {
    double fps{0.0};
    double averageFrameMs{0.0};
    double averageRenderMs{0.0};
    double maximumFrameMs{0.0};
    double averageInputMs{0.0};
    double averagePresentWaitMs{0.0};
    double p95FrameMs{0.0};
    double maximumInputMs{0.0};
    double maximumPresentWaitMs{0.0};
    double lastWorkspaceSwitchMs{0.0};
    double maximumWorkspaceSwitchMs{0.0};
    std::uint64_t workspaceSwitches{0};
    std::uint64_t slowFrames{0};
    Uint32 updatedAt{0};
};
RuntimeFrameMetrics runtimeFrameMetrics;
SystemTelemetry gSystemTelemetry;
bool gSystemTelemetryReady=false;
std::uint64_t lastSystemCommandSequence=0;
double gLastPresentWaitMs=0.0;
Uint64 workspaceSwitchStartedAt=0;
bool workspaceSwitchPending=false;

void markWorkspaceSwitchBegin() {
    workspaceSwitchStartedAt=SDL_GetPerformanceCounter();
    workspaceSwitchPending=true;
    lastHomeTapX=lastHomeTapY=lastHomeTapDesk=-1;
    lastHomeTapTick=0;
}
Uint32 lastDiagnosticsRefresh=0;
std::uint64_t diagnosticsCacheBytes=0;
std::size_t diagnosticsCacheFiles=0;
int touchDragTabStart=-1;
Uint32 lastWorkspaceTabTapTick=0;
// PowerMenu modal (ТЗ 6.1: "- opens the power menu"). In system mode the
// action is delegated to the backend (PWR-03); in standalone we honour it
// locally through the applet power APIs, which are available to NROs too.
bool powerMenu=false;
s32 powerIndex=0;
std::atomic<bool> sdMounted{false};
bool touchDragging=false;
std::string statusText="Y ADD   X EDIT   L3 TOOLS", lastLaunched="Nothing launched yet";
Uint32 statusUntil=0;
#ifdef DESKNX_SYSTEM_APPLET
// Backend -> menu state (IPC-06/§4.4). The menu keeps no app state of its own:
// everything here comes from the initial block or live events.
AccountUid g_backendUser{};         // zero uid = backend decides (LNC-03)
bool g_backendHasUser=false;
u64 g_backendAppTitle=0;            // current foreground/suspended title id
bool g_backendAppSuspended=false;   // true only after a confirmed app_state == 3 snapshot
desknx::ipc::InitialState g_initialState{};
#endif

void setStatus(const std::string& s, Uint32 duration=2500) {
    statusText=s; statusUntil=SDL_GetTicks()+duration;
    desknx::diag::Write("ui","status","message=%s",s.c_str());
}

void pumpSystemTelemetrySnapshot() {
    const SystemTelemetry::Snapshot snap=gSystemTelemetry.snapshot();
    if(snap.batteryUpdatedAt!=0) {
        controllerStatusSnapshot=snap.controllerStatus;
        battery=snap.battery;
        batteryChargerType=snap.chargerType;
        joyconLeft=JoyconBatteryState{snap.left.connected,snap.left.level,snap.left.charging};
        joyconRight=JoyconBatteryState{snap.right.connected,snap.right.level,snap.right.charging};
        joyconBatteryAvailable=snap.joyconAvailable;
    }
    if(snap.systemUpdatedAt!=0) {
        systemPcbTemperature=snap.pcbTemperature;
        systemSocTemperature=snap.socTemperature;
        systemPcbTemperatureAvailable=snap.pcbTemperatureAvailable;
        systemSocTemperatureAvailable=snap.socTemperatureAvailable;
        systemCpuClockHz=snap.cpuClockHz;
        systemGpuClockHz=snap.gpuClockHz;
        systemCpuClockAvailable=snap.cpuClockAvailable;
        systemGpuClockAvailable=snap.gpuClockAvailable;
    }
    if(snap.diagnosticsUpdatedAt!=0) {
        processRamStatsAvailable=snap.processRamAvailable;
        processRamUsed=snap.processRamUsed;
        processRamTotal=snap.processRamTotal;
    }

    if(snap.quickLoaded && (quickSettingsSnapshotLoading ||
       !quickSettingsSnapshotLoaded || snap.quickUpdatedAt!=quickSettingsSnapshotTick)) {
        quickAirplaneMode=snap.airplaneMode;
        quickWifiEnabled=snap.wifiEnabled;
        quickBluetoothEnabled=snap.bluetoothEnabled;
        quickSoundMuted=snap.soundMuted;
        quickAirplaneAvailable=snap.airplaneAvailable;
        quickWifiAvailable=snap.wifiAvailable;
        quickBluetoothAvailable=snap.bluetoothAvailable;
        quickSoundAvailable=snap.soundAvailable;
        quickBrightnessAvailable=snap.brightnessAvailable;
        quickInternetAvailable=snap.internetAvailable;
        quickInternetConnected=snap.internetConnected;
        quickConnectionType=snap.connectionType;
        quickInternetConnectionState=!snap.internetAvailable
            ?desknx::widgets::network::ConnectionState::Unknown
            :(snap.internetConnected
                ?desknx::widgets::network::ConnectionState::Connected
                :desknx::widgets::network::ConnectionState::Checking);
        quickSettingsDataUpdatedAt=SDL_GetTicks64();
        quickWifiStrength=snap.wifiStrength;
        quickAudioTarget=snap.audioTarget;
        quickBrightness=snap.brightness;
        if(quickAirplaneAvailable&&quickAirplaneMode)
            quickNetworkStatus=languageRussian?"АВИАРЕЖИМ ВКЛЮЧЁН":"AIRPLANE MODE ON";
        else if(quickInternetAvailable&&quickInternetConnected)
            quickNetworkStatus=snap.connectionType==NifmInternetConnectionType_Ethernet
                ?(languageRussian?"ПРОВОДНАЯ СЕТЬ ПОДКЛЮЧЕНА":"ETHERNET CONNECTED")
                :(languageRussian?"WI-FI ПОДКЛЮЧЁН  /  СИГНАЛ ":"WI-FI CONNECTED  /  SIGNAL ")+
                    std::to_string(quickWifiStrength)+"/3";
        else if(quickInternetAvailable&&quickInternetConnectionState==
                desknx::widgets::network::ConnectionState::Checking)
            quickNetworkStatus=languageRussian?"ПРОВЕРКА СОЕДИНЕНИЯ...":"CHECKING CONNECTION...";
        else if(quickInternetAvailable)
            quickNetworkStatus=languageRussian?"НЕТ ДОСТУПА К ИНТЕРНЕТУ":"NO INTERNET CONNECTION";
        else if(quickWifiAvailable&&quickWifiEnabled)
            quickNetworkStatus=languageRussian?"WI-FI ВКЛЮЧЁН  /  СТАТУС ИНТЕРНЕТА НЕИЗВЕСТЕН":
                "WI-FI ENABLED  /  INTERNET STATUS UNKNOWN";
        else if(quickWifiAvailable)
            quickNetworkStatus=languageRussian?"WI-FI ВЫКЛЮЧЕН":"WI-FI DISABLED";
        else
            quickNetworkStatus=languageRussian?"СТАТУС СЕТИ НЕДОСТУПЕН":"NETWORK STATUS UNAVAILABLE";
        quickSettingsSnapshotLoaded=true;
        quickSettingsSnapshotLoading=false;
        quickSettingsSnapshotTick=snap.quickUpdatedAt;
    }

    if(snap.commandSequence!=0 && snap.commandSequence!=lastSystemCommandSequence) {
        lastSystemCommandSequence=snap.commandSequence;
        if(snap.commandRejected) {
            setStatus("BLUETOOTH IS KEPT ON WHILE DOCKED",2400);
        } else if(R_FAILED(snap.commandResult)) {
            char error[48]{};
            std::snprintf(error,sizeof(error),"0X%08X",
                static_cast<unsigned int>(snap.commandResult));
            setStatus(std::string("QUICK SETTING CHANGE FAILED  ")+error,2600);
        } else {
            switch(snap.commandAction) {
                case 0: setStatus(quickSoundMuted?"SOUND MUTED":"SOUND ENABLED",1800);break;
                case 1: setStatus(quickAirplaneMode?"AIRPLANE MODE ENABLED":"AIRPLANE MODE DISABLED",2000);break;
                case 2: setStatus(quickWifiEnabled?"WI-FI ENABLED":"WI-FI DISABLED",1800);break;
                case 3: setStatus(quickBluetoothEnabled?"BLUETOOTH ENABLED":"BLUETOOTH DISABLED",1800);break;
                case 4:
                    setStatus("BRIGHTNESS  "+
                        std::to_string(static_cast<int>(std::lround(quickBrightness*100.0f)))+"%",1600);
                    break;
                default: break;
            }
        }
    }
}

void refreshQuickSettingsSnapshot(bool force=false) {
    const Uint32 now=SDL_GetTicks();
    if(!gSystemTelemetryReady) {
        quickSettingsSnapshotLoaded=true;
        quickSettingsSnapshotLoading=false;
        quickSettingsSnapshotTick=0;
        quickNetworkStatus=languageRussian
            ?"СИСТЕМНАЯ СЛУЖБА НЕДОСТУПНА"
            :"SYSTEM TELEMETRY UNAVAILABLE";
        return;
    }
    if(!force&&(quickSettingsSnapshotLoading||
       (quickSettingsSnapshotLoaded&&now-quickSettingsSnapshotTick<3500)))return;
    quickSettingsSnapshotTick=now;
    quickSettingsSnapshotLoading=true;
    gSystemTelemetry.requestQuickSettings();
}

void openQuickSettings() {
    quickSettingsIndex=0;
    quickSettingsOpen=true;
    refreshQuickSettingsSnapshot(true);
    if(!quickSettingsSnapshotLoaded)setStatus("READING SYSTEM STATUS...",1600);
}

void closeQuickSettings() {
    quickSettingsOpen=false;
}

void adjustQuickBrightness(int direction) {
    if(!gSystemTelemetry.enqueueQuickAction(4,direction))
        setStatus("SYSTEM SERVICE BUSY - TRY AGAIN",1800);
    else
        setStatus("APPLYING BRIGHTNESS...",1200);
}

void toggleQuickSetting(int index) {
    if(index==4) {adjustQuickBrightness(1);return;}
    if(index<0||index>3)return;
    if(!gSystemTelemetry.enqueueQuickAction(index,0))
        setStatus("SYSTEM SERVICE BUSY - TRY AGAIN",1800);
    else
        setStatus("APPLYING SYSTEM SETTING...",1200);
}

bool commitSdCard(const char* operation,
                  const std::uint64_t* expectedGeneration=nullptr) {
    if(!storageCommitMutex) {
        desknx::diag::Write("storage","commit_rejected",
            "operation=%s reason=commit_mutex_unavailable",
            operation?operation:"unknown");
        return false;
    }

    const Uint64 frequency=SDL_GetPerformanceFrequency();
    const Uint64 lockStarted=SDL_GetPerformanceCounter();
    if(SDL_LockMutex(storageCommitMutex)!=0)return false;
    const Uint64 lockAcquired=SDL_GetPerformanceCounter();

    // Check state only after acquiring the same mutex used by the storage monitor.
    if(!sdMounted.load(std::memory_order_acquire) ||
       !gStorageControlPlane.mounted()) {
        SDL_UnlockMutex(storageCommitMutex);
        return false;
    }

    const std::uint64_t activeGeneration=gStorageControlPlane.mountGeneration();
    const auto begin=expectedGeneration
        ?gStorageControlPlane.beginCommitForGeneration(SDL_GetTicks(),*expectedGeneration)
        :gStorageControlPlane.beginCommit(SDL_GetTicks());
    if(begin.status==desknx::storage::CommitBeginStatus::StaleGeneration) {
        SDL_UnlockMutex(storageCommitMutex);
        desknx::diag::Write("storage","commit_rejected",
            "operation=%s reason=stale_generation expected=%llu actual=%llu",
            operation?operation:"unknown",
            static_cast<unsigned long long>(*expectedGeneration),
            static_cast<unsigned long long>(activeGeneration));
        return false;
    }
    if(begin.status!=desknx::storage::CommitBeginStatus::Acquired) {
        const auto failures=gStorageControlPlane.consecutiveFailures();
        const auto retryAt=gStorageControlPlane.retryAt();
        const auto generation=gStorageControlPlane.mountGeneration();
        SDL_UnlockMutex(storageCommitMutex);
        const char* reason=begin.status==desknx::storage::CommitBeginStatus::Unavailable
            ?"unavailable":begin.status==desknx::storage::CommitBeginStatus::Busy
            ?"busy":"backoff";
        desknx::diag::Write("storage","commit_deferred",
            "operation=%s reason=%s failures=%u retry_at=%u generation=%llu",
            operation?operation:"unknown",reason,failures,retryAt,
            static_cast<unsigned long long>(generation));
        return false;
    }

    const Result rc=fsdevCommitDevice("sdmc");
    const Uint64 commitFinished=SDL_GetPerformanceCounter();
    const auto finished=gStorageControlPlane.finishCommit(
        begin.lease,R_SUCCEEDED(rc),SDL_GetTicks());
    // Copy every diagnostic field while holding the ControlPlane mutex.
    const auto failures=gStorageControlPlane.consecutiveFailures();
    const auto retryAt=gStorageControlPlane.retryAt();
    const auto generation=gStorageControlPlane.mountGeneration();
    SDL_UnlockMutex(storageCommitMutex);

    const double lockWaitMs=frequency>0
        ?static_cast<double>(lockAcquired-lockStarted)*1000.0/static_cast<double>(frequency):0.0;
    const double commitMs=frequency>0
        ?static_cast<double>(commitFinished-lockAcquired)*1000.0/static_cast<double>(frequency):0.0;
    if(lockWaitMs>=0.5||commitMs>=3.0)
        desknx::diag::Write("storage","commit_timing",
            "operation=%s mutex_wait_ms=%.3f commit_ms=%.3f",
            operation?operation:"unknown",lockWaitMs,commitMs);

    if(finished!=desknx::storage::CommitFinishStatus::Accepted) {
        desknx::diag::Write("storage","commit_lease_stale",
            "operation=%s generation=%llu finish=%u",
            operation?operation:"unknown",
            static_cast<unsigned long long>(begin.lease.mountGeneration),
            static_cast<unsigned int>(finished));
        return false;
    }
    if(R_FAILED(rc)) {
        desknx::diag::Write("storage","commit_failed",
            "operation=%s rc=0x%08X failures=%u retry_delay_ms=%u retry_at=%u",
            operation?operation:"unknown",static_cast<unsigned int>(rc),failures,
            desknx::storage::ControlPlane::retryDelayMs(failures),retryAt);
        return false;
    }
    desknx::diag::Write("storage","commit_ok",
        "operation=%s generation=%llu",operation?operation:"unknown",
        static_cast<unsigned long long>(generation));
    return true;
}

bool commitSdCardForPersistence(void*, const char* operation) {
    return commitSdCard(operation);
}

bool captureStorageGenerationEpoch(std::uint64_t& generation) {
    if(!storageCommitMutex || SDL_LockMutex(storageCommitMutex)!=0)return false;
    generation=gStorageControlPlane.mountGeneration();
    SDL_UnlockMutex(storageCommitMutex);
    return true;
}

bool captureStorageGeneration(std::uint64_t& generation) {
    if(!storageCommitMutex || SDL_LockMutex(storageCommitMutex)!=0)return false;
    const bool mounted=sdMounted.load(std::memory_order_acquire) &&
        gStorageControlPlane.mounted();
    generation=gStorageControlPlane.mountGeneration();
    SDL_UnlockMutex(storageCommitMutex);
    return mounted;
}

bool storageGenerationMatches(std::uint64_t generation) {
    if(!storageCommitMutex || SDL_LockMutex(storageCommitMutex)!=0)return false;
    const bool matches=gStorageControlPlane.matchesGeneration(generation);
    SDL_UnlockMutex(storageCommitMutex);
    return matches;
}

bool storageGenerationIsCurrent(std::uint64_t generation) {
    if(!storageCommitMutex || SDL_LockMutex(storageCommitMutex)!=0)return false;
    const bool current=sdMounted.load(std::memory_order_acquire) &&
        gStorageControlPlane.mounted() &&
        gStorageControlPlane.mountGeneration()==generation;
    SDL_UnlockMutex(storageCommitMutex);
    return current;
}

bool commitCatalogueCacheFileForGeneration(std::uint64_t expectedGeneration,
    const char* temporaryPath,const char* destinationPath,const char* backupPath,
    bool keepBackupOnSuccess,void*) {
    if(!temporaryPath||!destinationPath||!backupPath||!storageCommitMutex)return false;
    if(SDL_LockMutex(storageCommitMutex)!=0)return false;
    if(!sdMounted.load(std::memory_order_acquire)||!gStorageControlPlane.mounted()) {
        SDL_UnlockMutex(storageCommitMutex);return false;
    }
    const Uint32 beginNow=SDL_GetTicks();
    const auto outcome=desknx::storage::replaceFileForGeneration(
        gStorageControlPlane,beginNow,SDL_GetTicks(),expectedGeneration,
        temporaryPath,destinationPath,backupPath,keepBackupOnSuccess);
    SDL_UnlockMutex(storageCommitMutex);
    if(!outcome.success)desknx::diag::Write("catalogue","cache_publish_rejected",
        "expected_generation=%llu begin=%u replace=%u finish=%u attempted=%d",
        static_cast<unsigned long long>(expectedGeneration),
        static_cast<unsigned int>(outcome.beginStatus),
        static_cast<unsigned int>(outcome.replaceStatus),
        static_cast<unsigned int>(outcome.finishStatus),outcome.attempted?1:0);
    return outcome.success;
}

bool commitSdCardForGeneration(void* context, const char* operation) {
    if(!context)return false;
    return commitSdCard(operation,static_cast<const std::uint64_t*>(context));
}

bool removeSteamGridDbPreviewForGeneration(std::uint64_t expectedGeneration,
    const char* path,void*) {
    if(!path||!path[0]||!storageCommitMutex)return false;
    if(SDL_LockMutex(storageCommitMutex)!=0)return false;
    if(!sdMounted.load(std::memory_order_acquire)||!gStorageControlPlane.mounted()) {
        SDL_UnlockMutex(storageCommitMutex);
        return false;
    }
    const auto removed=desknx::storage::removeFileForGeneration(
        gStorageControlPlane,SDL_GetTicks(),SDL_GetTicks(),expectedGeneration,path);
    SDL_UnlockMutex(storageCommitMutex);
    if(!removed.success)
        desknx::diag::Write("steamgriddb","preview_cleanup_rejected",
            "expected_generation=%llu begin=%u finish=%u attempted=%d",
            static_cast<unsigned long long>(expectedGeneration),
            static_cast<unsigned int>(removed.beginStatus),
            static_cast<unsigned int>(removed.finishStatus),
            removed.attempted?1:0);
    return removed.success;
}

bool steamGridDbCachePathUnderRoot(const char* path) {
    if(!path||!path[0])return false;
    const std::string root=desknx::steamgriddb::SteamGridDbCache::kCacheRoot;
    const std::string value(path);
    return value.size()>root.size()&&value.compare(0,root.size(),root)==0&&
        value[root.size()]=='/'&&value.find("..")==std::string::npos&&
        value.find('\\')==std::string::npos&&value.find("//")==std::string::npos;
}
bool steamGridDbCacheTitleDirectory(const char* path) {
    if(!steamGridDbCachePathUnderRoot(path))return false;
    const std::string root=desknx::steamgriddb::SteamGridDbCache::kCacheRoot;
    const std::string value(path);
    const std::string name=value.substr(root.size()+1);
    if(name.size()!=16)return false;
    for(unsigned char ch:name)
        if(!((ch>='0'&&ch<='9')||(ch>='a'&&ch<='f')||
             (ch>='A'&&ch<='F')))return false;
    return true;
}
bool steamGridDbCacheFilePath(const char* path) {
    if(!steamGridDbCachePathUnderRoot(path))return false;
    const std::string root=desknx::steamgriddb::SteamGridDbCache::kCacheRoot;
    const std::string value(path);
    const std::string relative=value.substr(root.size()+1);
    const auto slash=relative.find('/');
    if(slash==std::string::npos) {
        const bool preview=relative.rfind(".preview-",0)==0;
        const bool download=relative.rfind(".download-",0)==0;
        return (preview||download)&&relative.size()>4&&
            relative.compare(relative.size()-4,4,".tmp")==0;
    }
    const std::string titleDirectory=std::string(root)+"/"+relative.substr(0,slash);
    return steamGridDbCacheTitleDirectory(titleDirectory.c_str())&&
        relative.find('/',slash+1)==std::string::npos&&
        slash+1<relative.size();
}
bool steamGridDbCacheSiblingFiles(const char* temporary,const char* destination,
                                  const char* backup) {
    if(!steamGridDbCacheFilePath(temporary)||
       !steamGridDbCacheFilePath(destination)||
       !steamGridDbCacheFilePath(backup))return false;
    const std::filesystem::path tempPath(temporary),destinationPath(destination),
        backupPath(backup);
    return tempPath.parent_path()==destinationPath.parent_path()&&
        backupPath.parent_path()==destinationPath.parent_path()&&
        std::string(backup)==std::string(destination)+".bak";
}

bool steamGridDbStorageCurrent(std::uint64_t generation,void*) {
    return storageGenerationIsCurrent(generation);
}

bool steamGridDbEnsureDirectory(std::uint64_t generation,const char* path,void*) {
    const std::string root=desknx::steamgriddb::SteamGridDbCache::kCacheRoot;
    if(!path||(root!=path&&!steamGridDbCacheTitleDirectory(path))||
       !storageCommitMutex||SDL_LockMutex(storageCommitMutex)!=0)
        return false;
    if(!sdMounted.load(std::memory_order_acquire)||!gStorageControlPlane.mounted()) {
        SDL_UnlockMutex(storageCommitMutex);
        return false;
    }
    const auto result=desknx::storage::createDirectoriesForGeneration(
        gStorageControlPlane,SDL_GetTicks(),SDL_GetTicks(),generation,path);
    SDL_UnlockMutex(storageCommitMutex);
    return result.success;
}

bool steamGridDbReplaceFile(std::uint64_t generation,const char* temporary,
    const char* destination,const char* backup,bool keepBackup,void*) {
    if(!steamGridDbCacheSiblingFiles(temporary,destination,backup)||!storageCommitMutex||
       SDL_LockMutex(storageCommitMutex)!=0)return false;
    if(!sdMounted.load(std::memory_order_acquire)||!gStorageControlPlane.mounted()) {
        SDL_UnlockMutex(storageCommitMutex);
        return false;
    }
    const auto result=desknx::storage::replaceFileForGeneration(
        gStorageControlPlane,SDL_GetTicks(),SDL_GetTicks(),generation,
        temporary,destination,backup,keepBackup);
    SDL_UnlockMutex(storageCommitMutex);
    return result.success;
}

bool steamGridDbRemoveFile(std::uint64_t generation,const char* path,void*) {
    if(!steamGridDbCacheFilePath(path)||!storageCommitMutex||SDL_LockMutex(storageCommitMutex)!=0)
        return false;
    if(!sdMounted.load(std::memory_order_acquire)||!gStorageControlPlane.mounted()) {
        SDL_UnlockMutex(storageCommitMutex);
        return false;
    }
    const auto result=desknx::storage::removeFileForGeneration(
        gStorageControlPlane,SDL_GetTicks(),SDL_GetTicks(),generation,path);
    SDL_UnlockMutex(storageCommitMutex);
    return result.success;
}

bool steamGridDbRemoveTree(std::uint64_t generation,const char* path,void*) {
    if(!steamGridDbCacheTitleDirectory(path)||!storageCommitMutex||SDL_LockMutex(storageCommitMutex)!=0)
        return false;
    if(!sdMounted.load(std::memory_order_acquire)||!gStorageControlPlane.mounted()) {
        SDL_UnlockMutex(storageCommitMutex);
        return false;
    }
    const auto result=desknx::storage::removeTreeForGeneration(
        gStorageControlPlane,SDL_GetTicks(),SDL_GetTicks(),generation,path);
    SDL_UnlockMutex(storageCommitMutex);
    return result.success;
}

bool steamGridDbRestoreBackup(std::uint64_t generation,const char* destination,
    const char* backup,void*) {
    if(!steamGridDbCacheFilePath(destination)||!steamGridDbCacheFilePath(backup)||
       std::string(backup)!=std::string(destination)+".bak"||!storageCommitMutex||
       SDL_LockMutex(storageCommitMutex)!=0)return false;
    if(!sdMounted.load(std::memory_order_acquire)||!gStorageControlPlane.mounted()) {
        SDL_UnlockMutex(storageCommitMutex);
        return false;
    }
    const auto result=desknx::storage::restoreBackupForGeneration(
        gStorageControlPlane,SDL_GetTicks(),SDL_GetTicks(),generation,destination,backup);
    SDL_UnlockMutex(storageCommitMutex);
    return result.success;
}

desknx::steamgriddb::CacheStorageContext steamGridDbStorageContext() {
    std::uint64_t generation=0;
    if(!captureStorageGeneration(generation))return {};
    return {generation,steamGridDbStorageCurrent,steamGridDbEnsureDirectory,
        steamGridDbReplaceFile,steamGridDbRemoveFile,steamGridDbRemoveTree,
        steamGridDbRestoreBackup,nullptr};
}

const char* auxiliarySaveSlotName(AuxiliarySaveSlot slot) {
    switch(slot) {
        case AuxiliarySaveSlot::Favorites:return "favorites";
        case AuxiliarySaveSlot::History:return "history";
        case AuxiliarySaveSlot::CalendarNotes:return "calendar_notes";
        case AuxiliarySaveSlot::GameNames:return "game_name_overrides";
        case AuxiliarySaveSlot::SteamGridPreview:return "steamgriddb_preview";
        case AuxiliarySaveSlot::SteamGridArtwork:return "steamgriddb_artwork";
        case AuxiliarySaveSlot::GameIcon:return "game_icon";
        default:return "unknown";
    }
}

bool writeAuxiliaryFileSnapshot(const AuxiliaryFileSaveJob& job,
                                const std::uint64_t* expectedGeneration,
                                char* errorMessage,std::size_t errorCapacity) {
    auto fail=[&](const char* message) {
        if(errorMessage&&errorCapacity>0)
            std::snprintf(errorMessage,errorCapacity,"%s",
                          message?message:"BACKGROUND SAVE FAILED");
        return false;
    };
    if(!sdMounted)return fail("SD CARD UNAVAILABLE");
    if(expectedGeneration && !storageGenerationIsCurrent(*expectedGeneration))
        return fail("SD CARD CHANGED; SAVE CANCELLED");
    if(job.commitOnly) {
        if(!commitSdCard(job.publishCommitOperation.c_str(),expectedGeneration))
            return fail(job.failureMessage.empty()
                ?"BACKGROUND SD COMMIT FAILED":job.failureMessage.c_str());
        return true;
    }

    mkdir("sdmc:/switch",0777);
    mkdir(CFG_DIR,0777);
    if(!job.directory.empty())mkdir(job.directory.c_str(),0777);

    // The ordinary snapshot path, including launch history, uses the same
    // tested transaction function as settings, layouts and workspace markers.
    if(!job.copySourceToTemporary && job.obsoletePaths.empty()) {
        const auto status=desknx::persist::writeAtomically(
            job.temporaryPath.c_str(),job.targetPath.c_str(),job.backupPath.c_str(),
            job.contents,
            expectedGeneration?commitSdCardForGeneration:commitSdCardForPersistence,
            const_cast<std::uint64_t*>(expectedGeneration),
            job.tempCommitOperation.c_str(),job.publishCommitOperation.c_str(),
            true,true);
        if(status!=desknx::persist::WriteStatus::Success) {
            const char* message=job.failureMessage.empty()
                ?"BACKGROUND SAVE FAILED":job.failureMessage.c_str();
            return fail(message);
        }
        for(const auto& obsolete:job.obsoletePaths)
            if(obsolete!=job.targetPath)std::remove(obsolete.c_str());
        return true;
    }

    std::ofstream out(job.temporaryPath,std::ios::binary|std::ios::trunc);
    if(!out)return fail(job.failureMessage.empty()
        ?"BACKGROUND SAVE OPEN FAILED":job.failureMessage.c_str());

    bool good=false;
    if(job.copySourceToTemporary) {
        struct stat sourceStat{};
        if(lstat(job.sourcePath.c_str(),&sourceStat)!=0||
           !S_ISREG(sourceStat.st_mode)||sourceStat.st_size<=0||
           static_cast<std::uint64_t>(sourceStat.st_size)>job.maximumSourceBytes) {
            out.close();
            std::remove(job.temporaryPath.c_str());
            return fail("SOURCE FILE UNAVAILABLE OR TOO LARGE");
        }
        std::ifstream source(job.sourcePath,std::ios::binary);
        if(!source) {
            out.close();
            std::remove(job.temporaryPath.c_str());
            return fail("SOURCE FILE READ FAILED");
        }
        char buffer[8192];
        while(source) {
            source.read(buffer,sizeof(buffer));
            const std::streamsize bytes=source.gcount();
            if(bytes>0)out.write(buffer,bytes);
            if(!out)break;
        }
        good=!source.bad()&&out.good();
    } else {
        out.write(job.contents.data(),static_cast<std::streamsize>(job.contents.size()));
        good=out.good();
    }
    out.flush();
    good=good&&out.good();
    out.close();
    if(!good) {
        std::remove(job.temporaryPath.c_str());
        return fail(job.failureMessage.empty()
            ?"BACKGROUND SAVE WRITE FAILED":job.failureMessage.c_str());
    }
    if(!commitSdCard(job.tempCommitOperation.c_str(),expectedGeneration)) {
        std::remove(job.temporaryPath.c_str());
        return fail(job.failureMessage.empty()
            ?"BACKGROUND SD COMMIT FAILED":job.failureMessage.c_str());
    }
    if(expectedGeneration && !storageGenerationIsCurrent(*expectedGeneration)) {
        std::remove(job.temporaryPath.c_str());
        return fail("SD CARD CHANGED BEFORE SAVE PUBLISH");
    }
    const auto replaceStatus=desknx::safeio::replaceFilePreservingOnFailure(
        job.temporaryPath.c_str(),job.targetPath.c_str(),
        job.backupPath.c_str(),true);
    if(replaceStatus!=desknx::safeio::ReplaceStatus::Success) {
        std::remove(job.temporaryPath.c_str());
        return fail(job.failureMessage.empty()
            ?"BACKGROUND SAVE PUBLISH FAILED":job.failureMessage.c_str());
    }
    if(expectedGeneration && !storageGenerationIsCurrent(*expectedGeneration))
        return fail("SD CARD CHANGED AFTER SAVE PUBLISH; BACKUP KEPT");
    for(const auto& obsolete:job.obsoletePaths)
        if(obsolete!=job.targetPath)std::remove(obsolete.c_str());
    if(!commitSdCard(job.publishCommitOperation.c_str(),expectedGeneration))
        return fail(job.failureMessage.empty()
            ?"BACKGROUND PUBLISH COMMIT FAILED; BACKUP KEPT":job.failureMessage.c_str());
    return true;
}
int auxiliarySaveThreadMain(void* context) {
    SDL_SetThreadPriority(SDL_THREAD_PRIORITY_LOW);
    const auto* batch=static_cast<const AuxiliarySaveBatch*>(context);
    AuxiliarySaveOutcome outcome{};
    if(batch) {
        for(std::size_t i=0;i<AuxiliarySaveSlotCount;++i) {
            if(!batch->present[i])continue;
            outcome.success[i]=writeAuxiliaryFileSnapshot(
                batch->jobs[i],&batch->storageGeneration,outcome.messages[i].data(),
                outcome.messages[i].size());
        }
    }
    auxiliarySaveOutcome=outcome;
    SDL_AtomicSet(&auxiliarySaveDone,1);
    return 0;
}

void scheduleAuxiliaryFileSave(AuxiliarySaveSlot slot,
                               AuxiliaryFileSaveJob job,
                               Uint32 debounceMs=350) {
    const std::size_t index=static_cast<std::size_t>(slot);
    if(index>=AuxiliarySaveSlotCount)return;
    pendingAuxiliarySaveJobs[index]=std::move(job);
    pendingAuxiliarySaveValid[index]=true;
    pendingAuxiliarySaveDue[index]=SDL_GetTicks()+debounceMs;
}

void scheduleAuxiliaryCommit(AuxiliarySaveSlot slot,const char* operation,
                             const std::string& invalidateGameData) {
    AuxiliaryFileSaveJob job;
    job.commitOnly=true;
    job.publishCommitOperation=operation?operation:"background-commit";
    job.failureMessage="STEAMGRIDDB ARTWORK COMMIT FAILED";
    job.invalidateGameData=invalidateGameData;
    scheduleAuxiliaryFileSave(slot,std::move(job),0);
}

void pumpAuxiliarySaves(bool waitForCompletion) {
    for(;;) {
        if(auxiliarySaveThread) {
            if(!waitForCompletion&&!SDL_AtomicGet(&auxiliarySaveDone))
                return;
            SDL_WaitThread(auxiliarySaveThread,nullptr);
            auxiliarySaveThread=nullptr;
            const AuxiliarySaveOutcome outcome=auxiliarySaveOutcome;
            if(activeAuxiliarySaveBatch) {
                for(std::size_t i=0;i<AuxiliarySaveSlotCount;++i) {
                    if(!activeAuxiliarySaveBatch->present[i])continue;
                    const auto slot=static_cast<AuxiliarySaveSlot>(i);
                    if(outcome.success[i]) {
                        if(!activeAuxiliarySaveBatch->jobs[i].invalidateGameData.empty())
                            gIconCache.invalidate(Kind::Game,
                                activeAuxiliarySaveBatch->jobs[i].invalidateGameData);
                        desknx::diag::Write("storage","async_file_save_ok",
                            "slot=%s bytes=%zu",auxiliarySaveSlotName(slot),
                            activeAuxiliarySaveBatch->jobs[i].contents.size());
                    } else {
                        const char* message=outcome.messages[i][0]
                            ?outcome.messages[i].data()
                            :"BACKGROUND SAVE FAILED";
                        setStatus(message,3500);
                        desknx::diag::Write("storage","async_file_save_failed",
                            "slot=%s bytes=%zu",auxiliarySaveSlotName(slot),
                            activeAuxiliarySaveBatch->jobs[i].contents.size());
                        // Keep the newest pending snapshot if the user changed
                        // the same setting while this worker was committing.
                        if(!pendingAuxiliarySaveValid[i]) {
                            pendingAuxiliarySaveJobs[i]=
                                activeAuxiliarySaveBatch->jobs[i];
                            pendingAuxiliarySaveValid[i]=true;
                            pendingAuxiliarySaveDue[i]=SDL_GetTicks()+5000;
                        }
                    }
                }
            }
            activeAuxiliarySaveBatch.reset();
        }

        auto batch=std::make_unique<AuxiliarySaveBatch>();
        const Uint32 now=SDL_GetTicks();
        bool any=false;
        for(std::size_t i=0;i<AuxiliarySaveSlotCount;++i) {
            if(!pendingAuxiliarySaveValid[i])continue;
            const bool due=static_cast<Sint32>(now-pendingAuxiliarySaveDue[i])>=0;
            if(!due)continue;
            batch->jobs[i]=std::move(pendingAuxiliarySaveJobs[i]);
            batch->present[i]=true;
            pendingAuxiliarySaveValid[i]=false;
            pendingAuxiliarySaveDue[i]=0;
            any=true;
        }
        if(!any)return;

        if(!captureStorageGeneration(batch->storageGeneration)) {
            for(std::size_t i=0;i<AuxiliarySaveSlotCount;++i) {
                if(!batch->present[i]||pendingAuxiliarySaveValid[i])continue;
                pendingAuxiliarySaveJobs[i]=std::move(batch->jobs[i]);
                pendingAuxiliarySaveValid[i]=true;
                pendingAuxiliarySaveDue[i]=SDL_GetTicks()+5000;
            }
            return;
        }
        activeAuxiliarySaveBatch=std::move(batch);
        auxiliarySaveOutcome=AuxiliarySaveOutcome{};
        SDL_AtomicSet(&auxiliarySaveDone,0);
        auxiliarySaveThread=SDL_CreateThread(auxiliarySaveThreadMain,
            "DeskNX auxiliary persistence",activeAuxiliarySaveBatch.get());
        if(!auxiliarySaveThread) {
            for(std::size_t i=0;i<AuxiliarySaveSlotCount;++i) {
                if(!activeAuxiliarySaveBatch->present[i]||
                   pendingAuxiliarySaveValid[i])continue;
                pendingAuxiliarySaveJobs[i]=
                    std::move(activeAuxiliarySaveBatch->jobs[i]);
                pendingAuxiliarySaveValid[i]=true;
                pendingAuxiliarySaveDue[i]=SDL_GetTicks()+2500;
            }
            activeAuxiliarySaveBatch.reset();
            setStatus("BACKGROUND STORAGE WORKER UNAVAILABLE",3000);
            return;
        }
        if(!waitForCompletion)return;
        // Drain mode waits, reaps, then continues until every queued snapshot
        // has been committed or the platform refuses to create a worker.
    }
}

void drainAuxiliarySaves() {
    for(std::size_t i=0;i<AuxiliarySaveSlotCount;++i)
        if(pendingAuxiliarySaveValid[i])pendingAuxiliarySaveDue[i]=0;
    for(;;) {
        pumpAuxiliarySaves(true);
        if(auxiliarySaveThread||activeAuxiliarySaveBatch)continue;
        bool anyPending=false;
        for(std::size_t i=0;i<AuxiliarySaveSlotCount;++i)
            anyPending=anyPending||pendingAuxiliarySaveValid[i];
        // A failed write is retained for retry, but never spin or block shutdown
        // for seconds repeatedly retrying a missing/removed SD card.
        if(anyPending)break;
        return;
    }
}

void color(Color c) { SDL_SetRenderDrawColor(renderer,c.r,c.g,c.b,c.a); }
void rect(int x,int y,int w,int h,Color c) {
    if(w<=0||h<=0) return;
    if(gVisualEngine.ready() &&
       gVisualEngine.fillRect(x,y,w,h,SDL_Color{c.r,c.g,c.b,c.a}))
        return;
    color(c);
    SDL_Rect r{x,y,w,h};
    SDL_RenderFillRect(renderer,&r);
}
void outline(int x,int y,int w,int h,Color c) {
    if(w<=0||h<=0) return;
    if(gVisualEngine.ready() &&
       gVisualEngine.drawRoundedOutline(
           x,y,w,h,UiCornerRadius,SDL_Color{c.r,c.g,c.b,c.a}))
        return;
    const int r=std::max(0,std::min(UiCornerRadius,std::min(w,h)/2));
    color(c);
    if(r==0) {
        SDL_Rect bounds{x,y,w,h};
        SDL_RenderDrawRect(renderer,&bounds);
        return;
    }
    if(w>2*r) {
        SDL_RenderDrawLine(renderer,x+r,y,x+w-r-1,y);
        SDL_RenderDrawLine(renderer,x+r,y+h-1,x+w-r-1,y+h-1);
    }
    if(h>2*r) {
        SDL_RenderDrawLine(renderer,x,y+r,x,y+h-r-1);
        SDL_RenderDrawLine(renderer,x+w-1,y+r,x+w-1,y+h-r-1);
    }
    for(int row=0;row<r;++row) {
        const double dy=static_cast<double>(r-row);
        const int inset=static_cast<int>(std::ceil(r-std::sqrt(
            std::max(0.0,static_cast<double>(r*r)-dy*dy))));
        SDL_RenderDrawPoint(renderer,x+inset,y+row);
        SDL_RenderDrawPoint(renderer,x+w-1-inset,y+row);
        SDL_RenderDrawPoint(renderer,x+inset,y+h-1-row);
        SDL_RenderDrawPoint(renderer,x+w-1-inset,y+h-1-row);
    }
}

void applyThemePalette() {
    const int themeCount=static_cast<int>(desknx::ui::ThemeRegistry::count());
    if(themeIndex<0||themeIndex>=themeCount)
        themeIndex=desknx::ui::ThemeRegistry::legacyIndexFor(
            desknx::ui::ThemeId::Windows98);
    desknx::ui::ColorToken requestedAccent{0,0,0,0};
    if(accentColorIndex>=0&&accentColorIndex<static_cast<int>(COLORS.size())) {
        const Color selected=COLORS[static_cast<size_t>(accentColorIndex)];
        requestedAccent={selected.r,selected.g,selected.b,selected.a};
    }
    const auto design=desknx::ui::CreateDesignSystem(themeIndex,requestedAccent);
    const auto& colors=design.colors;
    BG=Color{colors.canvas.r,colors.canvas.g,colors.canvas.b,colors.canvas.a};
    THEME_TOP=Color{colors.canvasGradientStart.r,colors.canvasGradientStart.g,
                    colors.canvasGradientStart.b,colors.canvasGradientStart.a};
    THEME_BOTTOM=Color{colors.canvasGradientEnd.r,colors.canvasGradientEnd.g,
                       colors.canvasGradientEnd.b,colors.canvasGradientEnd.a};
    WHITE=Color{colors.textPrimary.r,colors.textPrimary.g,
                colors.textPrimary.b,colors.textPrimary.a};
    MUTED=Color{colors.textSecondary.r,colors.textSecondary.g,
                colors.textSecondary.b,colors.textSecondary.a};
    BLUE=Color{colors.accent.r,colors.accent.g,colors.accent.b,colors.accent.a};
    GREEN=Color{colors.success.r,colors.success.g,colors.success.b,colors.success.a};
    RED=Color{colors.danger.r,colors.danger.g,colors.danger.b,colors.danger.a};
}

// Focus accent is deliberately static. A sine-driven alpha pulse re-rendered
// the glyph atlases every frame at ~1Hz on the software compositor, which
// users perceived as fonts flickering. Steady alpha keeps text rock-solid.
Color focusAccent() {
    return Color{BLUE.r,BLUE.g,BLUE.b,220};
}

const char* themeName(int index) {
    static const char* const names[]={"Windows 98","SOCOMA"};
    return names[index==1?1:0];
}
const char* accentColorName(int index) {
    static const char* const namesEn[]={"Blue","Teal","Violet","Amber","Rose","Sky","Sage","Slate","Coral","Mint","Pink","Yellow"};
    static const char* const namesRu[]={"Синий","Бирюзовый","Фиолетовый","Янтарный","Розовый","Голубой","Шалфей","Сланец","Коралловый","Мятный","Малиновый","Жёлтый"};
    if(index<0||index>=static_cast<int>(COLORS.size()))return languageRussian?"Авто":"Auto";
    return languageRussian?namesRu[index]:namesEn[index];
}
const char* selectionStyleName(int value) {
    static const char* const namesEn[]={"Outline","Accent rail","Pulse","Corner brackets"};
    static const char* const namesRu[]={"Контур","Акцент","Пульс","Углы"};
    const int index=std::max(0,std::min(3,value));
    return languageRussian?namesRu[index]:namesEn[index];
}

bool hasExtension(const std::string& path,const char* const* extensions,size_t count) {
    const size_t dot=path.find_last_of('.');
    if(dot==std::string::npos)return false;
    std::string ext=path.substr(dot);
    for(char& ch:ext)ch=static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    for(size_t i=0;i<count;++i)if(ext==extensions[i])return true;
    return false;
}

bool isAllowedMediaPath(const std::string& path,MediaPickerType type) {
    const std::string mediaPrefix=std::string(MEDIA_ROOT)+"/";
    const std::string albumPrefix=std::string(ALBUM_ROOT)+"/";
    const bool mediaPath=path.compare(0,mediaPrefix.size(),mediaPrefix)==0;
    const bool albumPath=type==MediaPickerType::WorkspaceBackground &&
        path.compare(0,albumPrefix.size(),albumPrefix)==0;
    if((!mediaPath&&!albumPath)||path.size()>240||
       path.find("..")!=std::string::npos||path.find('\0')!=std::string::npos)
        return false;
    static const char* imageExts[]={".jpg",".jpeg",".png"};
    static const char* fontExts[]={".ttf",".otf",".ttc"};
    return type==MediaPickerType::Font
        ?hasExtension(path,fontExts,3):hasExtension(path,imageExts,3);
}

bool validateLauncherSettingsSnapshot(const std::string& contents,void*) {
    std::vector<desknx::settings_file::Entry> entries;
    return desknx::settings_file::parse(contents,entries);
}

LauncherSettingsSaveStatus writeLauncherSettingsSnapshot(
    const std::string& contents,const std::uint64_t* expectedGeneration=nullptr);

void loadLauncherSettings() {
    gMotionController.setMode(desknx::ui::MotionMode::Reduced);
    if(!sdMounted){motionEffects=false;applyThemePalette();return;}
    languageRussian=true;
    iconStyle=0;
    headerStyle=0;
    dockStyle=0;
    surfaceOpacity=255;
    selectionStyle=0;
    motionEffects=false;

    std::string serialized;
    const auto source=desknx::persist::readValidatedWithBackup(
        SETTINGS_FILE,SETTINGS_BAK,desknx::settings_file::MaxBytes,
        validateLauncherSettingsSnapshot,nullptr,serialized);
    if(source==desknx::persist::FileSource::None) {
        applyThemePalette();
        return;
    }
    const auto settingsSchema=desknx::migration::inspect(
        serialized,desknx::migration::SettingsSchema);
    std::string settingsMigrationPreview;
    const auto settingsMigrationPlan=desknx::migration::run(
        serialized,desknx::migration::SettingsSchema,
        desknx::migration::SettingsSteps,desknx::migration::SettingsStepCount,
        true,settingsMigrationPreview,validateLauncherSettingsSnapshot);
    desknx::diag::Write("migration","schema_inspected",
        "domain=settings source_version=%u target_version=%u status=%u plan=%u",
        settingsSchema.sourceVersion,settingsSchema.targetVersion,
        static_cast<unsigned int>(settingsSchema.status),
        static_cast<unsigned int>(settingsMigrationPlan.status));
    if(source==desknx::persist::FileSource::Backup) {
        desknx::diag::Write("settings","backup_restored","path=%s",SETTINGS_BAK);
        setStatus("APPEARANCE SETTINGS RESTORED FROM BACKUP",4000);
    }

    std::vector<desknx::settings_file::Entry> settingsEntries;
    if(!desknx::settings_file::parse(serialized,settingsEntries)) {
        applyThemePalette();
        return;
    }
    const bool settingsV2=serialized.compare(0,10,"DESKNXSET2")==0;
    bool modernSteamGridKeySeen=false;
    bool motionModeSeen=false;
    for(const auto& setting:settingsEntries) {
        const std::string& key=setting.key;
        const std::string& value=setting.value;
        if(key=="theme") {
            char* end=nullptr;
            const long valueLong=std::strtol(value.c_str(),&end,10);
            if(end&&*end=='\0') {
                if(settingsV2) {
                    if(valueLong>=0&&valueLong<=1)themeIndex=static_cast<int>(valueLong);
                } else if(valueLong>=0&&valueLong<=8)themeIndex=valueLong==8?1:0;
            }
        } else if(key=="accent") {
            char* end=nullptr;
            const long parsed=std::strtol(value.c_str(),&end,10);
            if(end&&*end=='\0'&&parsed>=-1&&parsed<static_cast<long>(COLORS.size()))
                accentColorIndex=static_cast<int>(parsed);
        } else if(key=="steamgriddb_key") {
            modernSteamGridKeySeen=true;
            bool valid=value.size()<=64;
            for(unsigned char ch:value)if(!(std::isalnum(ch)||ch=='_'||ch=='-'))valid=false;
            if(valid)steamGridDbApiKey=value;
        } else if(key=="wallpaper"&&isAllowedMediaPath(value,MediaPickerType::Wallpaper)) {
            wallpaperPath=value;
        } else if(key=="font"&&isAllowedMediaPath(value,MediaPickerType::Font)) {
            fontPath=value;
        } else if(key=="steamgriddbkey"&&!modernSteamGridKeySeen) {
            bool valid=value.size()<=64;
            for(unsigned char ch:value)if(!(std::isalnum(ch)||ch=='_'||ch=='-'))valid=false;
            if(valid)steamGridDbApiKey=value;
        } else if(key=="language") {
            languageRussian=(value=="ru" || value=="russian");
        } else if(key=="iconstyle") {
            char* end=nullptr;
            const long parsed=std::strtol(value.c_str(),&end,10);
            if(end&&*end=='\0'&&parsed>=0&&parsed<=2)iconStyle=static_cast<int>(parsed);
        } else if(key=="headerstyle") {
            char* end=nullptr;
            const long parsed=std::strtol(value.c_str(),&end,10);
            if(end&&*end=='\0'&&parsed>=0&&parsed<=2)headerStyle=static_cast<int>(parsed);
        } else if(key=="dockstyle") {
            char* end=nullptr;
            const long parsed=std::strtol(value.c_str(),&end,10);
            if(end&&*end=='\0'&&parsed>=0&&parsed<=2)dockStyle=static_cast<int>(parsed);
        } else if(key=="surfaceopacity") {
            char* end=nullptr;
            const long parsed=std::strtol(value.c_str(),&end,10);
            if(end&&*end=='\0'&&parsed>=0&&parsed<=255)surfaceOpacity=static_cast<int>(parsed);
        } else if(key=="selectionstyle") {
            char* end=nullptr;
            const long parsed=std::strtol(value.c_str(),&end,10);
            if(end&&*end=='\0'&&parsed>=0&&parsed<=3)selectionStyle=static_cast<int>(parsed);
        } else if(key=="effects") {
            motionEffects=(value=="1"||value=="true"||value=="on");
        } else if(key=="motion") {
            desknx::ui::MotionMode parsedMode{};
            if(desknx::ui::ParseMotionModeSetting(value.c_str(),parsedMode)) {
                gMotionController.setMode(parsedMode);
                motionModeSeen=true;
            }
        } else if(key=="iconpack") {
            struct stat packStat{};
            const std::string prefix=std::string(MEDIA_ROOT)+"/iconpacks/";
            if(value.compare(0,prefix.size(),prefix)==0&&value.find("..")==std::string::npos&&
               value.size()<240&&stat(value.c_str(),&packStat)==0&&S_ISDIR(packStat.st_mode))
                iconPackPath=value;
        }
    }
    if(!motionModeSeen)
        gMotionController.setMode(motionEffects
            ?desknx::ui::MotionMode::Full:desknx::ui::MotionMode::Reduced);
    else
        motionEffects=gMotionController.mode()!=desknx::ui::MotionMode::Reduced;
    applyThemePalette();

    // Do not rewrite a recovered backup in place: it may be the only known-good
    // copy while the primary is corrupt. A primary v1 file can be migrated
    // through the atomic writer, which keeps its exact original bytes in .bak.
    if(source==desknx::persist::FileSource::Primary &&
       settingsMigrationPlan.status==desknx::migration::RunStatus::DryRunReady) {
        std::string migratedSettings;
        const auto migrationResult=desknx::migration::run(
            serialized,desknx::migration::SettingsSchema,
            desknx::migration::SettingsSteps,desknx::migration::SettingsStepCount,
            false,migratedSettings,validateLauncherSettingsSnapshot);
        if(migrationResult.status==desknx::migration::RunStatus::AppliedInMemory) {
            const auto saveStatus=writeLauncherSettingsSnapshot(migratedSettings);
            desknx::diag::Write("migration","settings_migration_publish",
                "status=%u source_version=%u target_version=%u backup_preserved=1",
                static_cast<unsigned int>(saveStatus),
                migrationResult.sourceVersion,migrationResult.targetVersion);
            if(saveStatus==LauncherSettingsSaveStatus::Success)
                setStatus("SETTINGS FORMAT UPDATED",2500);
        } else {
            desknx::diag::Write("migration","settings_migration_rejected",
                "status=%u source_version=%u",
                static_cast<unsigned int>(migrationResult.status),
                migrationResult.sourceVersion);
        }
    }
}

std::string serializeLauncherSettingsSnapshot() {
    std::ostringstream out;
    out<<"DESKNXSET2\n"
       <<"theme="<<themeIndex<<"\n"
       <<"headerstyle="<<headerStyle<<"\n"
       <<"dockstyle="<<dockStyle<<"\n"
       <<"surfaceopacity="<<surfaceOpacity<<"\n"
       <<"selectionstyle="<<selectionStyle<<"\n"
       <<"effects="<<(motionEffects?1:0)<<"\n"
       <<"motion="<<desknx::ui::MotionModeSettingName(gMotionController.mode())<<"\n"
       <<"accent="<<accentColorIndex<<"\n"
       <<"steamgriddb_key="<<steamGridDbApiKey<<"\n"
       <<"wallpaper="<<safeField(wallpaperPath)<<"\n"
       <<"font="<<safeField(fontPath)<<"\n"
       <<"iconpack="<<safeField(iconPackPath)<<"\n"
       <<"language="<<(languageRussian?"ru":"en")<<"\n"
       <<"iconstyle="<<iconStyle<<"\n";
    return out.str();
}
LauncherSettingsSaveStatus writeLauncherSettingsSnapshot(
        const std::string& contents,const std::uint64_t* expectedGeneration) {
    if(!sdMounted || (expectedGeneration &&
       !storageGenerationIsCurrent(*expectedGeneration)))
        return LauncherSettingsSaveStatus::SdUnavailable;
    mkdir("sdmc:/switch",0777);mkdir(CFG_DIR,0777);mkdir(MEDIA_ROOT,0777);
    const auto status=desknx::persist::writeAtomically(
        SETTINGS_TMP,SETTINGS_FILE,SETTINGS_BAK,contents,
        expectedGeneration?commitSdCardForGeneration:commitSdCardForPersistence,
        const_cast<std::uint64_t*>(expectedGeneration),
        "settings-temp","settings-publish",
        true,true);
    switch(status) {
        case desknx::persist::WriteStatus::Success:
            return LauncherSettingsSaveStatus::Success;
        case desknx::persist::WriteStatus::OpenFailed:
            return LauncherSettingsSaveStatus::OpenFailed;
        case desknx::persist::WriteStatus::WriteFailed:
            return LauncherSettingsSaveStatus::WriteFailed;
        case desknx::persist::WriteStatus::TempCommitFailed:
            return LauncherSettingsSaveStatus::TempCommitFailed;
        case desknx::persist::WriteStatus::PublishCommitFailed:
            return LauncherSettingsSaveStatus::FinalCommitFailed;
        case desknx::persist::WriteStatus::ReplaceFailed:
        case desknx::persist::WriteStatus::RollbackFailed:
        case desknx::persist::WriteStatus::InvalidArgument:
            return LauncherSettingsSaveStatus::PublishFailed;
    }
    return LauncherSettingsSaveStatus::PublishFailed;
}
void reportLauncherSettingsSaveFailure(LauncherSettingsSaveStatus status) {
    switch(status) {
        case LauncherSettingsSaveStatus::SdUnavailable:setStatus("SD CARD REQUIRED TO SAVE APPEARANCE",3000);break;
        case LauncherSettingsSaveStatus::OpenFailed:setStatus("SETTINGS SAVE FAILED",3000);break;
        case LauncherSettingsSaveStatus::WriteFailed:setStatus("SETTINGS WRITE FAILED",3000);break;
        case LauncherSettingsSaveStatus::TempCommitFailed:setStatus("SETTINGS SD COMMIT FAILED",3000);break;
        case LauncherSettingsSaveStatus::PublishFailed:setStatus("SETTINGS PUBLISH FAILED",3000);break;
        case LauncherSettingsSaveStatus::FinalCommitFailed:setStatus("SETTINGS COMMIT FAILED; BACKUP KEPT",4000);break;
        case LauncherSettingsSaveStatus::Success:break;
    }
}
bool saveLauncherSettings() {
    launcherSettingsSavePending=false;
    const auto result=writeLauncherSettingsSnapshot(serializeLauncherSettingsSnapshot());
    if(result!=LauncherSettingsSaveStatus::Success){reportLauncherSettingsSaveFailure(result);return false;}
    return true;
}
int launcherSettingsSaveThreadMain(void* context) {
    SDL_SetThreadPriority(SDL_THREAD_PRIORITY_LOW);
    const auto* job=static_cast<const LauncherSettingsSaveJob*>(context);
    launcherSettingsSaveOutcome=job?writeLauncherSettingsSnapshot(
        job->contents,&job->storageGeneration):LauncherSettingsSaveStatus::WriteFailed;
    SDL_AtomicSet(&launcherSettingsSaveDone,1);
    return 0;
}
void scheduleLauncherSettingsSave(Uint32 debounceMs=450) {
    launcherSettingsSavePending=true;launcherSettingsSaveDue=SDL_GetTicks()+debounceMs;
}
void reapLauncherSettingsSave(bool waitForCompletion=false) {
    if(!launcherSettingsSaveThread)return;
    if(!waitForCompletion&&!SDL_AtomicGet(&launcherSettingsSaveDone))return;
    SDL_WaitThread(launcherSettingsSaveThread,nullptr);
    launcherSettingsSaveThread=nullptr;activeLauncherSettingsSaveJob.reset();
    if(launcherSettingsSaveOutcome!=LauncherSettingsSaveStatus::Success) {
        reportLauncherSettingsSaveFailure(launcherSettingsSaveOutcome);
        if(!launcherSettingsSavePending){launcherSettingsSavePending=true;launcherSettingsSaveDue=SDL_GetTicks()+5000;}
    }
}
void pumpLauncherSettingsSave() {
    reapLauncherSettingsSave(false);
    if(launcherSettingsSaveThread||!launcherSettingsSavePending||
       static_cast<Sint32>(SDL_GetTicks()-launcherSettingsSaveDue)<0)return;
    if(!sdMounted){reportLauncherSettingsSaveFailure(LauncherSettingsSaveStatus::SdUnavailable);launcherSettingsSaveDue=SDL_GetTicks()+5000;return;}
    std::uint64_t storageGeneration=0;
    if(!captureStorageGeneration(storageGeneration)) {
        reportLauncherSettingsSaveFailure(LauncherSettingsSaveStatus::SdUnavailable);
        launcherSettingsSaveDue=SDL_GetTicks()+5000;
        return;
    }
    auto job=std::make_unique<LauncherSettingsSaveJob>();
    job->contents=serializeLauncherSettingsSnapshot();
    job->storageGeneration=storageGeneration;
    activeLauncherSettingsSaveJob=std::move(job);
    launcherSettingsSaveOutcome=LauncherSettingsSaveStatus::Success;SDL_AtomicSet(&launcherSettingsSaveDone,0);
    launcherSettingsSavePending=false;
    launcherSettingsSaveThread=SDL_CreateThread(launcherSettingsSaveThreadMain,"DeskNX settings persistence",activeLauncherSettingsSaveJob.get());
    if(!launcherSettingsSaveThread) {
        activeLauncherSettingsSaveJob.reset();launcherSettingsSavePending=true;
        launcherSettingsSaveDue=SDL_GetTicks()+5000;setStatus("BACKGROUND SETTINGS SAVE UNAVAILABLE",3000);
    }
}
void drainLauncherSettingsSave() {
    reapLauncherSettingsSave(true);
    if(launcherSettingsSavePending)(void)saveLauncherSettings();
}

void loadGameNameOverrides() {
    gameNameOverrides.clear();
    struct stat st{};
    if(stat(GAME_NAME_OVERRIDES_FILE,&st)!=0||!S_ISREG(st.st_mode)||
       st.st_size<=0||st.st_size>512*1024)return;
    std::ifstream input(GAME_NAME_OVERRIDES_FILE,std::ios::binary);
    if(!input)return;
    std::string line;
    size_t count=0;
    while(std::getline(input,line)) {
        if(line.size()>640||++count>4096)break;
        const auto fields=desknx::model::splitTabs(line);
        if(fields.size()!=2||!desknx::model::isTitleId(fields[0])||
           fields[1].empty()||fields[1].size()>124)continue;
        gameNameOverrides[fields[0]]=fields[1];
    }
    desknx::diag::Write("library","name_overrides_loaded","entries=%zu",gameNameOverrides.size());
}

bool saveGameNameOverrides() {
    if(!sdMounted) {
        setStatus("SD CARD REQUIRED TO SAVE GAME NAMES",3000);
        return false;
    }
    std::ostringstream snapshot;
    for(const auto& entry:gameNameOverrides) {
        if(!desknx::model::isTitleId(entry.first)||entry.second.empty()||
           entry.second.size()>124)continue;
        snapshot<<entry.first<<'\t'<<desknx::model::safeField(entry.second)<<'\n';
    }
    AuxiliaryFileSaveJob job;
    job.contents=snapshot.str();
    job.temporaryPath=GAME_NAME_OVERRIDES_TMP;
    job.targetPath=GAME_NAME_OVERRIDES_FILE;
    job.backupPath="sdmc:/switch/DeskNX/cache/game-overrides.bak";
    job.directory="sdmc:/switch/DeskNX/cache";
    job.tempCommitOperation="game-name-overrides-temp";
    job.publishCommitOperation="game-name-overrides-publish";
    job.failureMessage="GAME NAME OVERRIDES SAVE FAILED";
    scheduleAuxiliaryFileSave(AuxiliarySaveSlot::GameNames,std::move(job));
    return true;
}

void applyGameNameOverridesToWorkspaces() {
    for(auto& desk:desks)for(auto& tile:desk.tiles) {
        if(tile.kind!=Kind::Game)continue;
        const auto found=gameNameOverrides.find(tile.data);
        if(found!=gameNameOverrides.end())tile.title=found->second;
    }
}

bool loadWallpaperTexture(const std::string& path) {
    // Validate the selection without decoding it on the UI thread. The actual
    // read/decode is queued by drawWallpaper() and processed by a low-priority
    // worker; the previous wallpaper remains visible until the new one is ready.
    if(path.empty()) return true;
    if(!isAllowedMediaPath(path,MediaPickerType::Wallpaper)) return false;
    struct stat st{};
    return stat(path.c_str(),&st)==0 && S_ISREG(st.st_mode) &&
        st.st_size>0 && st.st_size<=24LL*1024*1024;
}

void drawWallpaper(bool fallback=false) {
    if(wallpaperPath.empty()) return;
    int width=0,height=0;
    SDL_Texture* texture=gWorkspaceBackgroundCache.get(
        wallpaperPath,width,height,!fallback);
    if(!texture||width<=0||height<=0) return;
    const auto fit=desknx::artwork::coverDestination(0,0,SW,SH,width,height);
    SDL_Rect dst{fit.x,fit.y,fit.w,fit.h},viewport{0,0,SW,SH};
    SDL_RenderSetClipRect(renderer,&viewport);
    SDL_RenderCopy(renderer,texture,nullptr,&dst);
    SDL_RenderSetClipRect(renderer,nullptr);
    SDL_SetRenderDrawColor(renderer,3,7,14,92);
    SDL_RenderFillRect(renderer,&viewport);
}

void drawWorkspaceBackground(const Workspace& desk) {
    if(desk.backgroundPath.empty()) {
        if(wallpaperPath.empty()) gWorkspaceBackgroundCache.clearPriority();
        drawWallpaper();
        return;
    }
    int width=0,height=0;
    SDL_Texture* texture=gWorkspaceBackgroundCache.get(
        desk.backgroundPath,width,height,true);
    if(!texture||width<=0||height<=0) { drawWallpaper(true); return; }
    const auto fit=desknx::artwork::destination(0,0,SW,SH,width,height,
        static_cast<desknx::artwork::FitMode>(desk.backgroundFit));
    SDL_Rect dst{fit.x,fit.y,fit.w,fit.h},viewport{0,0,SW,SH};
    SDL_RenderSetClipRect(renderer,&viewport);
    SDL_RenderCopy(renderer,texture,nullptr,&dst);
    SDL_RenderSetClipRect(renderer,nullptr);
    SDL_SetRenderDrawColor(renderer,3,7,14,92);
    SDL_RenderFillRect(renderer,&viewport);
}

void refreshMediaPicker() {
    const Uint64 started=SDL_GetTicks64();
    mediaPickerEntries.clear();
    DIR* dir=opendir(mediaPickerDirectory.c_str());
    if(!dir) {
        desknx::diag::Write("media","picker_scan_failed","path=%s errno=%d",
            mediaPickerDirectory.c_str(),errno);
        setStatus("CANNOT OPEN MEDIA FOLDER",2500);
        return;
    }
    while(dirent* entry=readdir(dir)) {
        const char* name=entry->d_name;
        if(!name||name[0]=='.')continue;
        const std::string path=mediaPickerDirectory+"/"+name;
        struct stat st{};
        if(lstat(path.c_str(),&st)!=0||S_ISLNK(st.st_mode))continue;
        if(S_ISDIR(st.st_mode))mediaPickerEntries.push_back({name,path,true});
        else if(S_ISREG(st.st_mode)&&isAllowedMediaPath(path,mediaPickerType))
            mediaPickerEntries.push_back({name,path,false});
        if(mediaPickerEntries.size()>=256)break;
    }
    closedir(dir);
    std::sort(mediaPickerEntries.begin(),mediaPickerEntries.end(),
        [](const MediaEntry& a,const MediaEntry& b) {
            if(a.directory!=b.directory)return a.directory>b.directory;
            return a.name<b.name;
        });
    mediaPickerIndex=std::max(0,std::min(mediaPickerIndex,
        std::max(0,static_cast<int>(mediaPickerEntries.size())-1)));
    mediaPickerOffset=desknx::ui::MediaPickerLayout::offsetForSelection(
        mediaPickerIndex,mediaPickerOffset,static_cast<int>(mediaPickerEntries.size()));
    desknx::diag::Write("media","picker_scan_complete",
        "path=%s entries=%zu elapsed_ms=%llu",
        mediaPickerDirectory.c_str(),mediaPickerEntries.size(),
        static_cast<unsigned long long>(SDL_GetTicks64()-started));
}

void openMediaPicker(MediaPickerType type) {
    mkdir("sdmc:/switch",0777);mkdir(CFG_DIR,0777);mkdir(MEDIA_ROOT,0777);
    mkdir((std::string(MEDIA_ROOT)+"/iconpacks").c_str(),0777);
    mediaPickerType=type;
    mediaPickerDirectory=(type==MediaPickerType::IconPack)
        ?std::string(MEDIA_ROOT)+"/iconpacks":std::string(MEDIA_ROOT);
    mediaPickerIndex=mediaPickerOffset=0;
    refreshMediaPicker();
    mediaPickerOpen=true;
}

void mediaPickerBack() {
    if(mediaPickerDirectory==MEDIA_ROOT) {
        mediaPickerOpen=false;
        if(mediaPickerType==MediaPickerType::GameIcon)pendingGameIconTitleId.clear();
        return;
    }
    if(mediaPickerDirectory==ALBUM_ROOT) {
        mediaPickerDirectory=MEDIA_ROOT;
        mediaPickerIndex=mediaPickerOffset=0;
        refreshMediaPicker();
        return;
    }
    const size_t slash=mediaPickerDirectory.find_last_of('/');
    mediaPickerDirectory=(slash==std::string::npos)?std::string(MEDIA_ROOT):
        mediaPickerDirectory.substr(0,slash);
    mediaPickerIndex=mediaPickerOffset=0;
    refreshMediaPicker();
}
bool saveLayout();
bool saveNow();

void applyMediaPickerSelection(int index) {
    if(index<0||index>=static_cast<int>(mediaPickerEntries.size()))return;
    const MediaEntry selected=mediaPickerEntries[static_cast<size_t>(index)];
    if(selected.directory && mediaPickerType==MediaPickerType::IconPack) {
        const std::string prefix=std::string(MEDIA_ROOT)+"/iconpacks/";
        if(selected.path.compare(0,prefix.size(),prefix)!=0 ||
           selected.path.find("..")!=std::string::npos) {
            setStatus("INVALID ICON PACK FOLDER",2500);
            return;
        }
        iconPackPath=selected.path;
        gIconCache.setCustomIconPackDir(iconPackPath);
        scheduleLauncherSettingsSave(0);
        setStatus("ICON PACK APPLIED");
        mediaPickerOpen=false;
        return;
    }
    if(selected.directory) {
        mediaPickerDirectory=selected.path;
        mediaPickerIndex=mediaPickerOffset=0;
        refreshMediaPicker();
        return;
    }
    if(mediaPickerType==MediaPickerType::IconPack) {
        setStatus("CHOOSE A FOLDER TO APPLY AN ICON PACK",2500);
        return;
    }
    if(mediaPickerType==MediaPickerType::GameIcon) {
        if(!desknx::model::isTitleId(pendingGameIconTitleId)||
           !isAllowedMediaPath(selected.path,MediaPickerType::GameIcon)) {
            setStatus("INVALID GAME ICON FILE",2500);return;
        }
        struct stat sourceStat{};
        if(stat(selected.path.c_str(),&sourceStat)!=0||!S_ISREG(sourceStat.st_mode)||
           sourceStat.st_size<4||sourceStat.st_size>2*1024*1024) {
            setStatus("ICON MUST BE A VALID IMAGE UNDER 2 MB",3000);return;
        }
        std::string extension=selected.path.substr(selected.path.find_last_of('.'));
        for(char& ch:extension)
            ch=static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        const std::string titleId=pendingGameIconTitleId;
        const std::string target=std::string(GAME_ICON_OVERRIDES_DIR)+"/"+
            titleId+extension;

        AuxiliaryFileSaveJob job;
        job.sourcePath=selected.path;
        job.copySourceToTemporary=true;
        job.maximumSourceBytes=2u*1024u*1024u;
        job.temporaryPath=target+".tmp";
        job.targetPath=target;
        job.backupPath=target+".bak";
        job.directory=GAME_ICON_OVERRIDES_DIR;
        job.tempCommitOperation="game-icon-temp";
        job.publishCommitOperation="game-icon-publish";
        job.failureMessage="GAME ICON SAVE FAILED";
        job.invalidateGameData=titleId;
        for(const char* ext:{".svg",".jpg",".jpeg",".png"}) {
            const std::string obsolete=std::string(GAME_ICON_OVERRIDES_DIR)+"/"+
                titleId+ext;
            if(obsolete!=target)job.obsoletePaths.push_back(obsolete);
        }
        scheduleAuxiliaryFileSave(AuxiliarySaveSlot::GameIcon,std::move(job),0);
        pendingGameIconTitleId.clear();
        mediaPickerOpen=false;
        setStatus("CUSTOM GAME ICON SAVE QUEUED",2500);
        return;
    }
    if(mediaPickerType==MediaPickerType::WorkspaceBackground) {
        if (!isAllowedMediaPath(selected.path,MediaPickerType::WorkspaceBackground)) {
            setStatus("INVALID DESKTOP BACKGROUND",3000); return;
        }
        Workspace& desk=desks[static_cast<size_t>(deskIndex)];
        desk.backgroundPath=selected.path;
        layoutUserModified=true;
        if(saveNow())setStatus("DESKTOP BACKGROUND SAVE QUEUED");
        mediaPickerOpen=false;
        return;
    }
    if(mediaPickerType==MediaPickerType::Wallpaper) {
        if(!loadWallpaperTexture(selected.path)) {
            setStatus("IMAGE LOAD FAILED - USE JPG OR PNG",3500);
            return;
        }
        wallpaperPath=selected.path;
    } else {
        std::uint64_t fontStorageGeneration=0;
        if(!captureStorageGeneration(fontStorageGeneration) ||
           !gFontRenderer.setCustomFont(selected.path,fontStorageGeneration,
                                        storageGenerationIsCurrent)) {
            setStatus("FONT BUSY OR LOAD FAILED - CHOOSE AGAIN",3500);
            return;
        }
        fontPath=selected.path;
        scheduleLauncherSettingsSave(0);
        setStatus("CUSTOM FONT LOADING IN BACKGROUND");
        mediaPickerOpen=false;
        return;
    }
    scheduleLauncherSettingsSave(0);
    setStatus("WALLPAPER APPLIED");
    mediaPickerOpen=false;
}

void roundRect(int x,int y,int w,int h,int radius,Color c) {
    if(w<=0||h<=0)return;
    (void)gUiComponents.roundedRect(SDL_Rect{x,y,w,h},radius,
        SDL_Color{c.r,c.g,c.b,c.a},UiCornerRadius);
}
Color themeSurfaceTint(Color source) {
    const auto treated=gUiComponents.applyThemeColor(
        desknx::ui::ThemeColorRole::SurfaceFill,
        desknx::ui::ColorToken{source.r,source.g,source.b,source.a});
    return Color{treated.r,treated.g,treated.b,treated.a};
}
Color themeEdgeTint(Color source) {
    const auto treated=gUiComponents.applyThemeColor(
        desknx::ui::ThemeColorRole::SurfaceEdge,
        desknx::ui::ColorToken{source.r,source.g,source.b,source.a});
    return Color{treated.r,treated.g,treated.b,treated.a};
}
void classicPanel(int x,int y,int w,int h,bool sunken=false,
                  Color face=Color{192,192,192,255}) {
    if(w<=0||h<=0)return;
    (void)gUiComponents.beveledSurface(SDL_Rect{x,y,w,h},sunken,
        SDL_Color{face.r,face.g,face.b,face.a});
}

void softCard(int x,int y,int w,int h,Color fill,Color edge=Color{255,255,255,20}) {
    fill=themeSurfaceTint(fill);edge=themeEdgeTint(edge);
    const SDL_Rect bounds{x,y,w,h};
    if(gUiComponents.surface(bounds,
        SDL_Color{fill.r,fill.g,fill.b,fill.a},
        SDL_Color{edge.r,edge.g,edge.b,edge.a},
        gUiComponents.designSystem().layout.cardRadius,true,surfaceOpacity)) return;
    const int opacity=std::max(0,std::min(255,surfaceOpacity));
    fill.a=static_cast<Uint8>((static_cast<unsigned int>(fill.a)*opacity)/255u);
    edge.a=static_cast<Uint8>((static_cast<unsigned int>(edge.a)*opacity)/255u);
    roundRect(x,y+5,w,h,UiCornerRadius,
              Color{0,0,0,static_cast<Uint8>((54u*static_cast<unsigned int>(opacity))/255u)});
    roundRect(x,y,w,h,UiCornerRadius,fill);
    roundRect(x+1,y+1,w-2,h-2,UiCornerRadius-1,edge);
}

void modalCard(int x,int y,int w,int h,Color fill,
               Color edge=Color{255,255,255,24},bool dialog=false) {
    fill=themeSurfaceTint(fill);
    edge=themeEdgeTint(edge);
    const SDL_Rect bounds{x,y,w,h};
    const SDL_Color fillColor{fill.r,fill.g,fill.b,fill.a};
    const SDL_Color edgeColor{edge.r,edge.g,edge.b,edge.a};
    const bool drawn=dialog
        ?gUiComponents.dialogSurface(bounds,fillColor,edgeColor,surfaceOpacity)
        :gUiComponents.modalSurface(bounds,fillColor,edgeColor,surfaceOpacity);
    if(!drawn)softCard(x,y,w,h,fill,edge);
}

void sidePanelCard(int x,int y,int w,int h,Color fill,
                   Color edge=Color{255,255,255,20}) {
    fill=themeSurfaceTint(fill);
    edge=themeEdgeTint(edge);
    const SDL_Rect bounds{x,y,w,h};
    const bool drawn=gUiComponents.sidePanelSurface(bounds,
        SDL_Color{fill.r,fill.g,fill.b,fill.a},
        SDL_Color{edge.r,edge.g,edge.b,edge.a},surfaceOpacity);
    if(!drawn)softCard(x,y,w,h,fill,edge);
}
void uiButton(int x,int y,int w,int h,int radius,
              desknx::ui::ButtonVariant variant,Color fill,Color edge,
              bool active=false,bool focused=false,Color accent=BLUE) {
    fill=themeSurfaceTint(fill);
    edge=themeEdgeTint(edge);
    const SDL_Rect bounds{x,y,w,h};
    (void)gUiComponents.button(bounds,variant,
        desknx::ui::ButtonState{active,focused,false},
        SDL_Color{fill.r,fill.g,fill.b,fill.a},
        SDL_Color{edge.r,edge.g,edge.b,edge.a},radius,
        SDL_Color{accent.r,accent.g,accent.b,accent.a});
}
std::array<Uint8,7> glyph(char input) {
    const char c=static_cast<char>(std::toupper(static_cast<unsigned char>(input)));
    switch(c) {
        case 'A':return {{14,17,17,31,17,17,17}}; case 'B':return {{30,17,17,30,17,17,30}};
        case 'C':return {{14,17,16,16,16,17,14}}; case 'D':return {{30,17,17,17,17,17,30}};
        case 'E':return {{31,16,16,30,16,16,31}}; case 'F':return {{31,16,16,30,16,16,16}};
        case 'G':return {{14,17,16,23,17,17,15}}; case 'H':return {{17,17,17,31,17,17,17}};
        case 'I':return {{31,4,4,4,4,4,31}}; case 'J':return {{7,2,2,2,18,18,12}};
        case 'K':return {{17,18,20,24,20,18,17}}; case 'L':return {{16,16,16,16,16,16,31}};
        case 'M':return {{17,27,21,21,17,17,17}}; case 'N':return {{17,25,21,19,17,17,17}};
        case 'O':return {{14,17,17,17,17,17,14}}; case 'P':return {{30,17,17,30,16,16,16}};
        case 'Q':return {{14,17,17,17,21,18,13}}; case 'R':return {{30,17,17,30,20,18,17}};
        case 'S':return {{15,16,16,14,1,1,30}}; case 'T':return {{31,4,4,4,4,4,4}};
        case 'U':return {{17,17,17,17,17,17,14}}; case 'V':return {{17,17,17,17,17,10,4}};
        case 'W':return {{17,17,17,21,21,21,10}}; case 'X':return {{17,17,10,4,10,17,17}};
        case 'Y':return {{17,17,10,4,4,4,4}}; case 'Z':return {{31,1,2,4,8,16,31}};
        case '0':return {{14,17,19,21,25,17,14}}; case '1':return {{4,12,4,4,4,4,14}};
        case '2':return {{14,17,1,2,4,8,31}}; case '3':return {{30,1,1,14,1,1,30}};
        case '4':return {{2,6,10,18,31,2,2}}; case '5':return {{31,16,16,30,1,1,30}};
        case '6':return {{14,16,16,30,17,17,14}}; case '7':return {{31,1,2,4,8,8,8}};
        case '8':return {{14,17,17,14,17,17,14}}; case '9':return {{14,17,17,15,1,1,14}};
        case ':':return {{0,4,4,0,4,4,0}}; case '.':return {{0,0,0,0,0,12,12}};
        case ',':return {{0,0,0,0,4,4,8}}; case '-':return {{0,0,0,31,0,0,0}};
        case '_':return {{0,0,0,0,0,0,31}}; case '/':return {{1,2,2,4,8,8,16}};
        case '+':return {{0,4,4,31,4,4,0}}; case '%':return {{17,2,4,8,17,0,0}};
        case '!':return {{4,4,4,4,4,0,4}}; case '?':return {{14,17,1,2,4,0,4}};
        case '(':return {{2,4,8,8,8,4,2}}; case ')':return {{8,4,2,2,2,4,8}};
        case '[':return {{14,8,8,8,8,8,14}}; case ']':return {{14,2,2,2,2,2,14}};
        case '#':return {{10,31,10,10,31,10,0}}; case '=':return {{0,31,0,31,0,0,0}};
        case ' ':return {{0,0,0,0,0,0,0}};
        default:return {{31,17,1,2,4,0,4}};
    }
}
// Bitmap fallback pre-processing: keep printable ASCII as-is, map every other
// UTF-8 sequence to a single '?' replacement cell (glyph() draws it as a box).
std::string fallbackAscii(const std::string& input) {
    std::string out;
    for(size_t i=0;i<input.size();) {
        const unsigned char b=static_cast<unsigned char>(input[i]);
        if(b<128) { out.push_back(static_cast<char>(b)); ++i; continue; }
        size_t n=1;
        if((b&0xE0)==0xC0) n=2; else if((b&0xF0)==0xE0) n=3; else if((b&0xF8)==0xF0) n=4;
        if(i+n>input.size()) n=input.size()-i;
        i+=n; out.push_back('?');
    }
    return out;
}
// UI-20: the transliteration helper is removed. When the shared-font path is
// unavailable (pl/TTF init failed) we fall back to the bitmap glyphs, which
// pass ASCII through and draw U+FFFD-style replacement boxes for anything
// else (default glyph in glyph()) instead of silently dropping characters.
int bitmapTextLineWidth(const std::string& value, int scale) {
    std::size_t count = 0;
    for (std::size_t offset = 0; offset < value.size();) {
        const auto decoded = desknx::ui::DecodeUtf8Codepoint(value, offset);
        offset += decoded.length > 0 ? decoded.length : 1;
        if (decoded.codepoint == '\r' || decoded.codepoint == '\n') break;
        count += decoded.codepoint == '\t' ? 4u : 1u;
    }
    if (count == 0) return 0;
    const std::size_t width = count * static_cast<std::size_t>(6 * scale) -
        static_cast<std::size_t>(scale);
    return static_cast<int>(std::min<std::size_t>(width, 1000000u));
}

void drawBitmapText(const std::string& value, int x, int y, int scale,
                    Color tint, int right) {
    color(tint);
    int px = x;
    int py = y;
    for (std::size_t offset = 0; offset < value.size();) {
        const auto decoded = desknx::ui::DecodeUtf8Codepoint(value, offset);
        offset += decoded.length > 0 ? decoded.length : 1;
        const std::uint32_t codepoint = decoded.codepoint;
        if (codepoint == '\r' || codepoint == '\n') {
            if (codepoint == '\r' && offset < value.size()) {
                const auto next = desknx::ui::DecodeUtf8Codepoint(value, offset);
                if (next.valid && next.codepoint == '\n') offset += next.length;
            }
            px = x;
            py += 8 * scale;
            continue;
        }
        if (codepoint == '\t') {
            px += 24 * scale;
            continue;
        }
        if (px + 5 * scale > right) break;
        const auto rows = codepoint < 0x80
            ? glyph(static_cast<char>(codepoint))
            : desknx::ui::RussianBitmapGlyph(codepoint);
        for (int ry = 0; ry < 7; ++ry) {
            for (int rx = 0; rx < 5; ++rx) {
                if ((rows[ry] & (1u << (4 - rx))) == 0) continue;
                SDL_Rect pixel{px + rx * scale, py + ry * scale, scale, scale};
                SDL_RenderFillRect(renderer, &pixel);
            }
        }
        px += 6 * scale;
    }
}

void text(const std::string& value,int x,int y,int scale,Color c,int right=1260) {
    const std::string localized=desknx::i18n::translate(value,languageRussian);
    if(gFontRenderer.draw(localized,x,y,scale,SDL_Color{c.r,c.g,c.b,c.a},right))return;
    drawBitmapText(localized,x,y,scale,c,right);
}

void textCentered(const std::string& value,int centerX,int y,int scale,
                  Color c,int left,int right) {
    const std::string localized=desknx::i18n::translate(value,languageRussian);
    const SDL_Color tint{c.r,c.g,c.b,c.a};
    if(gFontRenderer.drawCentered(localized,centerX,y,scale,tint,left,right))return;
    const int width=bitmapTextLineWidth(localized,scale);
    const int px=std::max(left,std::min(right-width,centerX-width/2));
    drawBitmapText(localized,px,y,scale,c,right);
}

void textRole(const std::string& value,int x,int y,
              desknx::ui::TextRole role,Color tint,int right=1260) {
    text(value,x,y,gUiComponents.typography(role).fontScale,tint,right);
}
void textCenteredRole(const std::string& value,int centerX,int y,
                      desknx::ui::TextRole role,Color tint,int left,int right) {
    textCentered(value,centerX,y,gUiComponents.typography(role).fontScale,tint,left,right);
}
void textBlock(const std::string& value,int x,int y,
               desknx::ui::TextRole role,Color tint,int right=1260) {
    const auto style=gUiComponents.typography(role);
    const std::string localized=desknx::i18n::translate(value,languageRussian);
    const int width=std::max(0,right-x);
    if(width==0||style.maxLines<=0)return;
    const int scale=style.fontScale;
    const auto measure=[scale](const std::string& s){return desknx::ui::MeasureBitmapTextWidth(s,scale);};
    const auto lines=desknx::ui::WrapUtf8Text(localized,width,style.maxLines,measure);
    if(lines.empty())return;
    const SDL_Color tintValue{tint.r,tint.g,tint.b,tint.a};
    bool allCached=true;
    for(const auto& line:lines)
        if(!line.empty()&&!gFontRenderer.hasCachedText(line,scale,tintValue,x,right)){allCached=false;break;}
    const int lineHeight=style.lineHeight>0?style.lineHeight:8*scale;
    if(allCached && !gFontRenderer.forceBitmapFallbackThisFrame()) {
        for(std::size_t i=0;i<lines.size();++i)
            if(!lines[i].empty())
                (void)gFontRenderer.draw(lines[i],x,y+static_cast<int>(i)*lineHeight,scale,tintValue,right);
        return;
    }
    for(const auto& line:lines)
        if(!line.empty())(void)gFontRenderer.requestText(line,scale,tintValue,x,right);
    for(std::size_t i=0;i<lines.size();++i)
        if(!lines[i].empty())drawBitmapText(lines[i],x,y+static_cast<int>(i)*lineHeight,scale,tint,right);
}
std::string clockText(bool date=false) {
    std::time_t t=std::time(nullptr); std::tm* tmv=std::localtime(&t); if(!tmv) return "--:--";
    char b[64]{}; std::strftime(b,sizeof(b),date?"%H:%M  %d-%m-%Y":"%H:%M",tmv); return b;
}
desknx::widgets::Config widgetConfig(const Tile& tile) {
    return desknx::widgets::parse(tile.kind,tile.data);
}
bool hasWidgetKind(Kind kind) {
    for(const auto& workspace:desks)
        for(const auto& tile:workspace.tiles)
            if(tile.kind==kind)return true;
    return false;
}
int configuredWidgetRefresh(Kind kind) {
    int seconds=180;
    bool found=false;
    for(const auto& workspace:desks)for(const auto& tile:workspace.tiles) {
        if(tile.kind!=kind)continue;
        seconds=found?std::min(seconds,widgetConfig(tile).refreshSeconds):
                       widgetConfig(tile).refreshSeconds;
        found=true;
    }
    seconds=found?seconds:desknx::widgets::defaults(kind).refreshSeconds;
    return seconds;
}
std::string typeName(Kind k) {
    switch(k) {
        case Kind::Game:return "GAME";
        case Kind::Nro:return "HOMEBREW";
        case Kind::Clock:return "WIDGET / CLOCK";
        case Kind::Battery:return "WIDGET / BATTERY";
        case Kind::System:return "WIDGET / SYSTEM MONITOR";
        case Kind::Recent:return "WIDGET / RECENT GAMES";
        case Kind::Storage:return "WIDGET / STORAGE";
        case Kind::Calendar:return "WIDGET / CALENDAR";
        case Kind::Favorites:return "WIDGET / FAVORITES";
        case Kind::GameLibrary:return "WIDGET / GAME LIBRARY";
        case Kind::QuickSettings:return "WIDGET / QUICK SETTINGS";
        case Kind::NetworkStatus:return "WIDGET / NETWORK STATUS";
        case Kind::ControllerStatus:return "WIDGET / CONTROLLER STATUS";
        case Kind::Unsupported:return "UNSUPPORTED";
    }
    return "ITEM";
}

std::vector<Candidate> catalogueSnapshot() {
    if(catalogueMutex) SDL_LockMutex(catalogueMutex);
    auto result=catalogue;
    if(catalogueMutex) SDL_UnlockMutex(catalogueMutex);
    return result;
}
const std::vector<Candidate>& visibleCatalogueSnapshot() {
    std::vector<Candidate> all;
    uint64_t revision = 0;
    if(catalogueMutex) {
        SDL_LockMutex(catalogueMutex);
        revision = catalogueRevision;
        if(revision == visibleCacheCatalogueRevision &&
           catalogueViewRevision == visibleCacheViewRevision &&
           recentLaunchRevision == visibleCacheRecentRevision) {
            SDL_UnlockMutex(catalogueMutex);
            return visibleCatalogueCache;
        }
        all = catalogue;
        SDL_UnlockMutex(catalogueMutex);
    } else {
        revision = catalogueRevision;
        if(revision == visibleCacheCatalogueRevision &&
           catalogueViewRevision == visibleCacheViewRevision &&
           recentLaunchRevision == visibleCacheRecentRevision)
            return visibleCatalogueCache;
        all = catalogue;
    }
    for(auto& item:all) {
        if(item.kind!=Kind::Game)continue;
        const auto renamed=gameNameOverrides.find(item.data);
        if(renamed!=gameNameOverrides.end())item.title=renamed->second;
    }
    std::vector<desknx::catalog_view::RecentKey> recent;
    recent.reserve(recentLaunches.size());
    for(const auto& item:recentLaunches) recent.push_back({item.kind,item.data});
    visibleCatalogueCache = desknx::catalog_view::FilterAndSort(
        all,catalogueQuery,catalogueFilter,catalogueSort,recent);
    visibleCacheCatalogueRevision = revision;
    visibleCacheViewRevision = catalogueViewRevision;
    visibleCacheRecentRevision = recentLaunchRevision;
    return visibleCatalogueCache;
}
Result showKeyboard(SwkbdConfig* config, char* output, size_t outputSize);
// Shared cleanup for focus loss and synchronous system-applet interruptions.
void cancelTouchCapturesForFocusLoss();
int widgetEditorRowCount(Kind kind);
void cycleTheme(int direction) {
    themeIndex=(themeIndex+direction+2)%2;
    applyThemePalette();
    scheduleLauncherSettingsSave();
    setStatus(languageRussian?"ТЕМА ОБНОВЛЕНА":"THEME UPDATED",1400);
}

void cycleAccent(int direction) {
    constexpr int count=static_cast<int>(COLORS.size())+1; // AUTO + twelve palette colours.
    int index=accentColorIndex+1;
    index=(index+direction+count)%count;
    accentColorIndex=index-1;
    applyThemePalette();
    scheduleLauncherSettingsSave();
    setStatus(languageRussian?"ЦВЕТ АКЦЕНТА ОБНОВЛЁН":"ACCENT COLOUR UPDATED",1400);
}

void editSteamGridDbApiKey() {
    SwkbdConfig config{};
    const Result createRc=swkbdCreate(&config,0);
    if(R_FAILED(createRc)){setStatus("KEYBOARD UNAVAILABLE",2500);return;}
    swkbdConfigMakePresetDefault(&config);
    swkbdConfigSetHeaderText(&config,languageRussian?
        "Ключ SteamGridDB для обложек":"SteamGridDB artwork API key");
    swkbdConfigSetInitialText(&config,steamGridDbApiKey.c_str());
    char value[96]{};
    std::snprintf(value,sizeof(value),"%s",steamGridDbApiKey.c_str());
    const Result rc=showKeyboard(&config,value,sizeof(value));
    swkbdClose(&config);
    if(R_FAILED(rc))return;
    std::string key=value;
    while(!key.empty()&&std::isspace(static_cast<unsigned char>(key.back())))key.pop_back();
    size_t first=0;while(first<key.size()&&std::isspace(static_cast<unsigned char>(key[first])))++first;
    key.erase(0,first);
    bool valid=key.size()<=64;
    for(unsigned char ch:key)if(!(std::isalnum(ch)||ch=='_'||ch=='-'))valid=false;
    if(!valid){setStatus("INVALID API KEY FORMAT",3000);return;}
    steamGridDbApiKey=key;
    scheduleLauncherSettingsSave(0);
    setStatus(key.empty()?"STEAMGRIDDB KEY CLEARED":"STEAMGRIDDB KEY SAVED",2500);
}

void searchCatalogue() {
    const Uint64 keyboardStarted=SDL_GetTicks64();
    SwkbdConfig config{};
    const Result createRc=swkbdCreate(&config,0);
    desknx::diag::Write("keyboard","search_create","rc=0x%08X elapsed_ms=%llu",
        static_cast<unsigned int>(createRc),static_cast<unsigned long long>(SDL_GetTicks64()-keyboardStarted));
    if(R_FAILED(createRc)){setStatus("SEARCH KEYBOARD UNAVAILABLE",2500);return;}
    swkbdConfigMakePresetDefault(&config);
    swkbdConfigSetHeaderText(&config,languageRussian?"Поиск игр и Homebrew":"Search games and Homebrew");
    swkbdConfigSetInitialText(&config,catalogueQuery.c_str());
    char value[128]{};
    std::snprintf(value,sizeof(value),"%s",catalogueQuery.c_str());
    const Result rc=showKeyboard(&config,value,sizeof(value));
    swkbdClose(&config);
    desknx::diag::Write("keyboard","search_complete","rc=0x%08X total_ms=%llu result_bytes=%zu",
        static_cast<unsigned int>(rc),static_cast<unsigned long long>(SDL_GetTicks64()-keyboardStarted),std::strlen(value));
    if(R_SUCCEEDED(rc)) {
        catalogueQuery=value;
        ++catalogueViewRevision;
        listIndex=0;listOffset=0;
        setStatus(catalogueQuery.empty()?"SEARCH CLEARED":"SEARCH: "+catalogueQuery,2500);
    }
}

using SteamGridArtworkKind = desknx::steamgriddb::ArtworkKind;
using SteamGridCacheKind = desknx::steamgriddb::SteamGridDbCache::ArtworkKind;
std::uint64_t steamGridDbCurrentTitleId=0;
std::string steamGridDbCurrentTitle;
std::string steamGridDbCurrentGameData;

SteamGridArtworkKind steamGridDbKindFromIndex(int index) {
    static const SteamGridArtworkKind kinds[]={SteamGridArtworkKind::Hero,
        SteamGridArtworkKind::Grid,SteamGridArtworkKind::Logo,SteamGridArtworkKind::Icon};
    return kinds[std::max(0,std::min(3,index))];
}
SteamGridCacheKind steamGridDbCacheKind(int index) {
    return static_cast<SteamGridCacheKind>(steamGridDbKindFromIndex(index));
}
const char* steamGridDbKindLabel(int index) {
    static const char* labels[]={"HERO","GRID","LOGO","ICON"};
    return labels[std::max(0,std::min(3,index))];
}
bool steamGridDbGetSelectedGame(Tile& selected,std::uint64_t& titleId) {
    if(listOpen) {
        const auto& available=visibleCatalogueSnapshot();
        if(listIndex<0||static_cast<size_t>(listIndex)>=available.size())return false;
        const Candidate& candidate=available[static_cast<size_t>(listIndex)];
        if(candidate.kind!=Kind::Game||!desknx::model::isTitleId(candidate.data))return false;
        selected=Tile{candidate.kind,candidate.title,candidate.data,0,0,1,1,candidate.color};
    } else {
        if(desks.empty()||deskIndex<0||deskIndex>=static_cast<int>(desks.size()))return false;
        const Workspace& desk=desks[static_cast<size_t>(deskIndex)];
        const int index=itemAt(desk,selectedX,selectedY);
        if(index<0||index>=static_cast<int>(desk.tiles.size()))return false;
        selected=desk.tiles[static_cast<size_t>(index)];
    }
    if(selected.kind!=Kind::Game||!desknx::model::isTitleId(selected.data))return false;
    char* end=nullptr;
    const auto parsed=std::strtoull(selected.data.c_str(),&end,16);
    if(parsed==0||end!=selected.data.c_str()+selected.data.size())return false;
    titleId=static_cast<std::uint64_t>(parsed);
    return true;
}
void steamGridDbDestroyPreview() {
    if(steamGridDbPreviewTexture)SDL_DestroyTexture(steamGridDbPreviewTexture);
    steamGridDbPreviewTexture=nullptr;
    // The preview belongs to the mount generation that created it. Never
    // substitute the current generation here: after SD replacement that could
    // delete a same-named file belonging to the newly mounted card.
    if(steamGridDbPreviewLoadedPath.find("/.preview-")!=std::string::npos&&
       steamGridDbPreviewStorageGeneration!=0)
        (void)gSteamGridDbService.removePreviewFile(
            steamGridDbPreviewLoadedPath,steamGridDbPreviewStorageGeneration,
            removeSteamGridDbPreviewForGeneration,nullptr);
    steamGridDbPreviewLoadedPath.clear();
    steamGridDbPreviewRevision=UINT64_MAX;
    steamGridDbPreviewStorageGeneration=0;
}
void steamGridDbClosePicker() {
    steamGridDbPickerOpen=false;
    steamGridDbOfflineFallback=false;
    steamGridDbTouchTracking=false;
    steamGridDbTouchDragged=false;
    // A confirmed apply must finish after the modal closes. Uncommitted search,
    // asset-list and preview requests are cancelled instead of wasting network
    // time or publishing late state into the next picker session.
    steamGridDbApplyPending=
        gSteamGridDbService.snapshot().status==desknx::steamgriddb::ServiceStatus::Applying;
    if(!steamGridDbApplyPending)gSteamGridDbService.cancelBrowsing();
    if(!steamGridDbApplyPending) {
        steamGridDbDestroyPreview();
    } else {
        // The worker still needs this preview file as its fast first-stage
        // artwork. Drop only the GPU texture while keeping the file alive.
        if(steamGridDbPreviewTexture)SDL_DestroyTexture(steamGridDbPreviewTexture);
        steamGridDbPreviewTexture=nullptr;
        steamGridDbPreviewRevision=UINT64_MAX;
    }
}
void steamGridDbEditApiKey() {
    // Reuse the validated Settings editor so both entry points accept exactly
    // the same API-key format and persist it through one path.
    editSteamGridDbApiKey();
}
void steamGridDbSearch(const std::string& title,bool useSavedMapping=true) {
    Tile tile;
    std::uint64_t id=0;
    if(!steamGridDbGetSelectedGame(tile,id))return;
    steamGridDbCurrentTitleId=id;
    steamGridDbCurrentTitle=title;
    steamGridDbPickerView=SteamGridDbPickerView::Matches;
    steamGridDbOfflineFallback=false;
    steamGridDbMatchIndex=steamGridDbMatchOffset=0;
    steamGridDbAssetOffset=0;
    steamGridDbKindIndex=1;
    if(!gSteamGridDbService.search(id,title,steamGridDbApiKey,
        steamGridDbStorageContext(),useSavedMapping))
        setStatus("STEAMGRIDDB REQUEST COULD NOT START",2500);
}
void steamGridDbEditSearchTitle() {
    Tile tile;
    std::uint64_t id=0;
    if(!steamGridDbGetSelectedGame(tile,id))return;
    SwkbdConfig config{};
    if(R_FAILED(swkbdCreate(&config,0)))return;
    swkbdConfigMakePresetDefault(&config);
    swkbdConfigSetHeaderText(&config,"Search SteamGridDB by game title");
    swkbdConfigSetInitialText(&config,tile.title.c_str());
    char value[128]{};
    std::snprintf(value,sizeof(value),"%s",tile.title.c_str());
    const Result rc=showKeyboard(&config,value,sizeof(value));
    swkbdClose(&config);
    if(R_SUCCEEDED(rc)&&value[0])steamGridDbSearch(value,false);
}
void steamGridDbOpenPicker() {
    const auto artworkState=gSteamGridDbService.snapshot();
    if(steamGridDbApplyPending||
       artworkState.status==desknx::steamgriddb::ServiceStatus::Applying) {
        setStatus(languageRussian
            ?"ПРИМЕНЕНИЕ ОБЛОЖКИ ЕЩЁ НЕ ЗАВЕРШЕНО"
            :"WAIT FOR THE CURRENT ARTWORK APPLY TO FINISH",2600);
        return;
    }
    if(!editing){setStatus("ENTER EDIT MODE TO CHANGE GAME COVERS",2400);return;}
    Tile tile;
    std::uint64_t id=0;
    if(!steamGridDbGetSelectedGame(tile,id)){setStatus("SELECT AN INSTALLED GAME FIRST",2200);return;}
    if(!sdMounted){setStatus("STEAMGRIDDB ARTWORK NEEDS AN SD CARD",2800);return;}
    steamGridDbCurrentTitleId=id;
    steamGridDbCurrentTitle=tile.title;
    steamGridDbCurrentGameData=tile.data;
    steamGridDbPickerOpen=true;
    steamGridDbApplyPending=false;
    steamGridDbPreviewAppliedNotified=false;
    steamGridDbOfflineFallback=false;
    steamGridDbRestorePending=false;
    steamGridDbPickerView=SteamGridDbPickerView::Matches;
    steamGridDbKindIndex=1;
    steamGridDbMatchIndex=steamGridDbMatchOffset=steamGridDbAssetOffset=0;
    steamGridDbDestroyPreview();
    steamGridDbCacheSnapshot={};
    steamGridDbCacheInspectUsesSelectedKind=true;
    if(steamGridDbApiKey.empty()) {
        // With no API key, wait for the worker-owned cache metadata and decoded
        // preview. The input/render thread never stats or opens cache files.
        steamGridDbOfflineFallback=true;
        steamGridDbPickerView=SteamGridDbPickerView::Assets;
        steamGridDbCacheInspectRequested=gSteamGridDbService.inspectCache(
            id,steamGridDbStorageContext(),true);
        setStatus("LOADING CACHED STEAMGRIDDB ARTWORK...",2500);
        if(!steamGridDbCacheInspectRequested) {
            steamGridDbClosePicker();
            steamGridDbEditApiKey();
        }
        return;
    }
    steamGridDbSearch(tile.title);
    // Keep this queued after search() so the search reset cannot clear a
    // cache snapshot that completed just before the state transition.
    steamGridDbCacheInspectRequested=gSteamGridDbService.inspectCache(
        id,steamGridDbStorageContext(),true);
}
void steamGridDbChooseMatch(int index) {
    const auto state=gSteamGridDbService.snapshot();
    if(index<0||index>=static_cast<int>(state.games.size()))return;
    const auto match=state.games[static_cast<size_t>(index)];
    steamGridDbKindIndex=1;
    steamGridDbAssetOffset=0;
    steamGridDbPickerView=SteamGridDbPickerView::Assets;
    steamGridDbDestroyPreview();
    steamGridDbOfflineFallback=false;
    if(!gSteamGridDbService.loadAssets(state.titleId,match.id,state.title,match.name,
        steamGridDbKindFromIndex(steamGridDbKindIndex),steamGridDbApiKey,
        steamGridDbStorageContext()))
        setStatus("STEAMGRIDDB ARTWORK REQUEST FAILED",2500);
}
void steamGridDbChangeKind(int direction) {
    if(steamGridDbOfflineFallback) {
        steamGridDbKindIndex=(steamGridDbKindIndex+direction+4)%4;
        steamGridDbDestroyPreview();
        steamGridDbCacheInspectUsesSelectedKind=false;
        steamGridDbCacheInspectRequested=gSteamGridDbService.inspectCache(
            steamGridDbCurrentTitleId,steamGridDbStorageContext(),false,
            static_cast<desknx::steamgriddb::ArtworkKind>(
                steamGridDbCacheKind(steamGridDbKindIndex)));
        if(!steamGridDbCacheInspectRequested)
            setStatus("COULD NOT LOAD CACHED ARTWORK TYPE",2200);
        return;
    }
    const auto state=gSteamGridDbService.snapshot();
    if(state.titleId==0||state.gameId==0)return;
    steamGridDbKindIndex=(steamGridDbKindIndex+direction+4)%4;
    steamGridDbAssetOffset=0;
    steamGridDbDestroyPreview();
    if(!gSteamGridDbService.loadAssets(state.titleId,state.gameId,state.title,state.gameName,
        steamGridDbKindFromIndex(steamGridDbKindIndex),steamGridDbApiKey,
        steamGridDbStorageContext()))
        setStatus("STEAMGRIDDB ARTWORK REQUEST FAILED",2200);
}
void steamGridDbMoveAsset(int direction) {
    const auto state=gSteamGridDbService.snapshot();
    if(state.assets.empty())return;
    const int count=static_cast<int>(state.assets.size());
    const int next=((state.selectedAsset+direction)%count+count)%count;
    if(gSteamGridDbService.selectAsset(next)) {
        if(next<steamGridDbAssetOffset)steamGridDbAssetOffset=next;
        if(next>=steamGridDbAssetOffset+desknx::ui::SteamGridDbLayout::AssetVisibleRows)
            steamGridDbAssetOffset=next-desknx::ui::SteamGridDbLayout::AssetVisibleRows+1;
    }
}
void steamGridDbRestoreSystem() {
    const auto serviceState=gSteamGridDbService.snapshot();
    if(serviceState.status==desknx::steamgriddb::ServiceStatus::Applying) {
        setStatus("WAIT FOR THE CURRENT ARTWORK SAVE TO FINISH",2600);
        return;
    }
    Tile tile;
    std::uint64_t id=0;
    if(!steamGridDbGetSelectedGame(tile,id))return;
    if(steamGridDbCacheSnapshot.titleId!=id||!serviceState.cacheSnapshotReady) {
        steamGridDbRestorePending=true;
        steamGridDbCacheInspectUsesSelectedKind=true;
        steamGridDbCacheInspectRequested=gSteamGridDbService.inspectCache(
            id,steamGridDbStorageContext(),true);
        if(!steamGridDbCacheInspectRequested)steamGridDbRestorePending=false;
        setStatus("CHECKING CACHED ARTWORK...",1800);
        return;
    }
    if(!steamGridDbCacheSnapshot.hasAnyArtwork()) {
        setStatus("NO CUSTOM COVER TO RESTORE",2400);
        steamGridDbClosePicker();
        return;
    }
    if(gSteamGridDbService.restoreSystemArtwork(id,steamGridDbStorageContext())) {
        setStatus("RESTORING SYSTEM GAME COVER...",3000);
    } else setStatus("SYSTEM COVER RESTORE COULD NOT BE QUEUED",2400);
}
bool steamGridDbPreviewPathMatchesGeneration(const std::string& path,
                                                std::uint64_t generation) {
    if(generation==0)return false;
    const std::string prefix=std::string(
        desknx::steamgriddb::SteamGridDbCache::kCacheRoot)+"/.preview-";
    if(path.compare(0,prefix.size(),prefix)!=0||
       path.find('/',prefix.size())!=std::string::npos||
       path.find("..")!=std::string::npos||
       path.size()<=prefix.size()+4||
       path.compare(path.size()-4,4,".tmp")!=0)return false;
    const std::string marker="-g"+std::to_string(generation)+"-r";
    const auto markerPosition=path.find(marker,prefix.size());
    if(markerPosition==std::string::npos)return false;
    const auto revisionStart=markerPosition+marker.size();
    const auto suffixStart=path.size()-4;
    if(revisionStart>=suffixStart)return false;
    for(std::size_t i=revisionStart;i<suffixStart;++i)
        if(path[i]<'0'||path[i]>'9')return false;
    return true;
}

void steamGridDbUpdatePreview(
    const desknx::steamgriddb::ServiceSnapshot& snapshot) {
    const std::string& path=snapshot.previewPath;
    const std::uint64_t revision=snapshot.previewRevision;
    const std::uint64_t storageGeneration=snapshot.previewStorageGeneration;
    if(path.empty())return;
    const bool transient=path.find("/.preview-")!=std::string::npos;
    // File access and image decoding are completed by the SteamGridDB worker.
    // The render thread only validates the immutable result and creates the GPU texture.
    if(transient&&(!steamGridDbPreviewPathMatchesGeneration(path,storageGeneration)||
                   !storageGenerationIsCurrent(storageGeneration))) {
        if(steamGridDbPreviewLoadedPath==path)steamGridDbDestroyPreview();
        return;
    }
    if(steamGridDbPreviewTexture&&steamGridDbPreviewLoadedPath==path&&
       steamGridDbPreviewRevision==revision)return;
    if(!snapshot.previewSurface) {
        if(steamGridDbPreviewLoadedPath!=path)steamGridDbDestroyPreview();
        return;
    }
    steamGridDbDestroyPreview();
    steamGridDbPreviewTexture=SDL_CreateTextureFromSurface(renderer,
        snapshot.previewSurface.get());
    if(steamGridDbPreviewTexture) {
        steamGridDbPreviewLoadedPath=path;
        steamGridDbPreviewRevision=revision;
        steamGridDbPreviewStorageGeneration=transient?storageGeneration:0;
    }
}
void steamGridDbUpdateCachedPreview(
    const desknx::steamgriddb::ServiceSnapshot& snapshot) {
    if(snapshot.cachePreviewStorageGeneration==0||
       !storageGenerationIsCurrent(snapshot.cachePreviewStorageGeneration)) {
        steamGridDbDestroyPreview();
        return;
    }
    const std::string& path=snapshot.cachePreviewPath;
    if(path.empty()||!snapshot.cachePreviewSurface) {
        steamGridDbDestroyPreview();
        return;
    }
    if(steamGridDbPreviewTexture&&steamGridDbPreviewLoadedPath==path&&
       steamGridDbPreviewRevision==snapshot.cacheSnapshotRevision)return;
    steamGridDbDestroyPreview();
    if(!storageGenerationIsCurrent(snapshot.cachePreviewStorageGeneration))return;
    steamGridDbPreviewTexture=SDL_CreateTextureFromSurface(renderer,
        snapshot.cachePreviewSurface.get());
    if(steamGridDbPreviewTexture) {
        steamGridDbPreviewLoadedPath=path;
        steamGridDbPreviewRevision=snapshot.cacheSnapshotRevision;
        // Cached artwork is persistent data, not a transient preview temp.
        steamGridDbPreviewStorageGeneration=0;
    }
}
void steamGridDbApplyCurrentCached() {
    if(!steamGridDbCurrentTitleId)return;
    const auto kind=steamGridDbCacheKind(steamGridDbKindIndex);
    if(gSteamGridDbService.activateCachedArtwork(
        steamGridDbCurrentTitleId,
        static_cast<desknx::steamgriddb::ArtworkKind>(kind),
        steamGridDbStorageContext())) {
        setStatus("UPDATING CACHED "+std::string(steamGridDbKindLabel(steamGridDbKindIndex))+" ARTWORK...",3000);
    } else setStatus("THIS ARTWORK TYPE IS NOT CACHED OR STORAGE IS BUSY",2200);
}
void readCatalogueState(bool& ready,bool& complete,bool& truncated,
                        bool* nsAvailable=nullptr,std::uint32_t* nsError=nullptr,
                        size_t* gameCount=nullptr,size_t* nroCount=nullptr,
                        bool* snapshotStale=nullptr);

void pumpSteamGridDbCacheCleanup() {
    if(steamGridDbStartupPruned||!sdMounted||!catalogueMutex)return;
    bool ready=false,complete=false,truncated=false;
    readCatalogueState(ready,complete,truncated);
    if(!complete||truncated)return;
    std::vector<std::uint64_t> installed;
    SDL_LockMutex(catalogueMutex);
    for(const auto& entry:catalogue) {
        if(entry.kind!=Kind::Game||!desknx::model::isTitleId(entry.data))continue;
        char* end=nullptr;
        const auto id=std::strtoull(entry.data.c_str(),&end,16);
        if(id&&end==entry.data.c_str()+entry.data.size())
            installed.push_back(static_cast<std::uint64_t>(id));
    }
    SDL_UnlockMutex(catalogueMutex);
    if(gSteamGridDbService.pruneCache(
        desknx::steamgriddb::SteamGridDbCache::kDefaultMaximumBytes,installed,
        steamGridDbStorageContext()))
        steamGridDbStartupPruned=true;
}
void pumpSteamGridDbPicker() {
    const auto state=gSteamGridDbService.snapshot();

    if(state.cacheSnapshotReady&&
       state.cacheSnapshotRevision>steamGridDbCacheSnapshotHandledRevision&&
       state.titleId==steamGridDbCurrentTitleId) {
        steamGridDbCacheSnapshotHandledRevision=state.cacheSnapshotRevision;
        steamGridDbCacheSnapshot=state.cacheTitle;
        steamGridDbCacheInspectRequested=false;

        if(steamGridDbRestorePending) {
            steamGridDbRestorePending=false;
            if(steamGridDbCacheSnapshot.hasAnyArtwork()) {
                if(gSteamGridDbService.restoreSystemArtwork(
                    steamGridDbCurrentTitleId,steamGridDbStorageContext()))
                    setStatus("RESTORING SYSTEM GAME COVER...",3000);
                else
                    setStatus("SYSTEM COVER RESTORE COULD NOT BE QUEUED",2400);
            } else {
                setStatus("NO CUSTOM COVER TO RESTORE",2400);
            }
        }

        if(steamGridDbPickerOpen&&steamGridDbOfflineFallback) {
            if(!steamGridDbCacheSnapshot.hasAnyArtwork()) {
                steamGridDbClosePicker();
                steamGridDbEditApiKey();
                return;
            }
            if(steamGridDbCacheInspectUsesSelectedKind)
                steamGridDbKindIndex=static_cast<int>(steamGridDbCacheSnapshot.selectedKind);
            steamGridDbUpdateCachedPreview(state);
            if(state.cachePreviewPath.empty())
                setStatus("NO CACHED ARTWORK FOR THIS TYPE",2200);
        }
    }

    if(state.cacheMutationRevision>steamGridDbCacheMutationHandledRevision) {
        steamGridDbCacheMutationHandledRevision=state.cacheMutationRevision;
        Tile tile;
        std::uint64_t id=0;
        if(state.cacheMutationSucceeded) {
            if(steamGridDbGetSelectedGame(tile,id))
                gIconCache.invalidate(Kind::Game,tile.data);
            setStatus(state.message=="System artwork restored"
                ?"SYSTEM GAME COVER RESTORED":"CACHED ARTWORK SELECTED",3000);
        } else {
            setStatus("STEAMGRIDDB CACHE OPERATION FAILED",2800);
        }
        if(steamGridDbPickerOpen)steamGridDbClosePicker();
    }

    if(!steamGridDbPickerOpen&&!steamGridDbApplyPending)return;

    if(steamGridDbPickerOpen) {
        if(state.status==desknx::steamgriddb::ServiceStatus::MatchesReady&&
           steamGridDbPickerView==SteamGridDbPickerView::Matches) {
            if(!state.games.empty()) {
                const float first=state.games[0].matchScore;
                const float second=state.games.size()>1?state.games[1].matchScore:0.0f;
                if(first>=0.92f&&(state.games.size()==1||first-second>=0.08f))
                    steamGridDbChooseMatch(0);
                else if(first>=0.86f&&state.games.size()==1)
                    steamGridDbChooseMatch(0);
            }
        } else if(state.status==desknx::steamgriddb::ServiceStatus::LoadingAssets&&
                  state.gameId!=0&&steamGridDbPickerView==SteamGridDbPickerView::Matches) {
            steamGridDbPickerView=SteamGridDbPickerView::Assets;
        } else if(state.status==desknx::steamgriddb::ServiceStatus::Browsing&&
                  steamGridDbPickerView==SteamGridDbPickerView::Matches) {
            steamGridDbPickerView=SteamGridDbPickerView::Assets;
        } else if(state.status==desknx::steamgriddb::ServiceStatus::Error&&
                  !steamGridDbOfflineFallback) {
            if(!state.cacheSnapshotReady&&!state.cacheSnapshotPending&&
               !steamGridDbCacheInspectRequested) {
                steamGridDbCacheInspectUsesSelectedKind=true;
                steamGridDbCacheInspectRequested=gSteamGridDbService.inspectCache(
                    state.titleId,steamGridDbStorageContext(),true);
            } else if(state.cacheSnapshotReady&&
                      steamGridDbCacheSnapshot.titleId==state.titleId&&
                      steamGridDbCacheSnapshot.hasAnyArtwork()) {
                steamGridDbOfflineFallback=true;
                steamGridDbPickerView=SteamGridDbPickerView::Assets;
                steamGridDbKindIndex=static_cast<int>(steamGridDbCacheSnapshot.selectedKind);
                setStatus("OFFLINE - USING CACHED STEAMGRIDDB ARTWORK",3500);
                steamGridDbUpdateCachedPreview(state);
            }
        }

        if(steamGridDbOfflineFallback) {
            if(state.cacheSnapshotReady&&state.cacheSnapshotRevision==
               steamGridDbCacheSnapshotHandledRevision)
                steamGridDbUpdateCachedPreview(state);
        } else if(state.status==desknx::steamgriddb::ServiceStatus::PreviewLoading) {
            steamGridDbDestroyPreview();
        } else if(state.previewRevision>0&&!state.previewPath.empty()) {
            steamGridDbUpdatePreview(state);
        }
    }

    if(steamGridDbApplyPending&&state.status==desknx::steamgriddb::ServiceStatus::Applying&&
       state.previewApplied&&!steamGridDbPreviewAppliedNotified) {
        steamGridDbPreviewAppliedNotified=true;
        // Flush the cache-owned thumbnail to SD before asking IconCache's
        // worker to reopen it. This keeps the visible tile in sync with the
        // image that the picker just confirmed.
        scheduleAuxiliaryCommit(AuxiliarySaveSlot::SteamGridPreview,
            "steamgriddb-preview",steamGridDbCurrentGameData);
        desknx::diag::Write("steamgriddb","preview_commit_queued",
            "title=%016llX",static_cast<unsigned long long>(steamGridDbCurrentTitleId));
        setStatus(languageRussian?"МИНИАТЮРА ПРИМЕНЕНА — ЗАГРУЖАЕТСЯ ОРИГИНАЛ":
            "PREVIEW APPLIED — FULL ARTWORK IS DOWNLOADING",4200);
        if(steamGridDbPickerOpen)steamGridDbClosePicker();
    }

    if(steamGridDbApplyPending&&state.status==desknx::steamgriddb::ServiceStatus::Error) {
        steamGridDbApplyPending=false;
        setStatus(languageRussian?"НЕ УДАЛОСЬ ПРИМЕНИТЬ ОБЛОЖКУ":
            "STEAMGRIDDB DOWNLOAD FAILED",3500);
        steamGridDbDestroyPreview();
    }

    if(state.status==desknx::steamgriddb::ServiceStatus::Applied&&steamGridDbApplyPending) {
        // SteamGridDbCache writes with stdio on its worker. Explicitly commit
        // the mounted FAT volume before the icon worker reopens the active file.
        scheduleAuxiliaryCommit(AuxiliarySaveSlot::SteamGridArtwork,
            "steamgriddb-artwork",steamGridDbCurrentGameData);
        const std::string activePath=
            steamGridDbCacheSnapshot.titleId==steamGridDbCurrentTitleId
                ?steamGridDbCacheSnapshot.selectedPath:std::string{};
        desknx::diag::Write("steamgriddb","artwork_commit_queued",
            "active_path=%s title=%016llX",activePath.c_str(),
            static_cast<unsigned long long>(steamGridDbCurrentTitleId));

        bool ready=false,complete=false,truncated=false;
        readCatalogueState(ready,complete,truncated);
        if(complete&&!truncated) {
            std::vector<std::uint64_t> installed;
            if(catalogueMutex)SDL_LockMutex(catalogueMutex);
            for(const auto& entry:catalogue) {
                if(entry.kind!=Kind::Game||!desknx::model::isTitleId(entry.data))continue;
                char* end=nullptr;
                const auto parsed=std::strtoull(entry.data.c_str(),&end,16);
                if(parsed&&end==entry.data.c_str()+entry.data.size())
                    installed.push_back(static_cast<std::uint64_t>(parsed));
            }
            if(catalogueMutex)SDL_UnlockMutex(catalogueMutex);
            (void)gSteamGridDbService.pruneCache(
                desknx::steamgriddb::SteamGridDbCache::kDefaultMaximumBytes,installed,
                steamGridDbStorageContext());
        }
        steamGridDbApplyPending=false;
        setStatus(state.fullResolutionApplied
            ?(languageRussian?"ОБЛОЖКА ПРИМЕНЕНА":"ARTWORK APPLIED")
            :(languageRussian?"МИНИАТЮРА СОХРАНЕНА — ОРИГИНАЛ НЕ ЗАГРУЗИЛСЯ":
                "PREVIEW SAVED — FULL-RES DOWNLOAD FAILED"),4000);
        if(steamGridDbPickerOpen)steamGridDbClosePicker();
        else steamGridDbDestroyPreview();
        steamGridDbPreviewAppliedNotified=false;
    }
}

void cycleCatalogueFilter(int direction) {
    constexpr int count=4;
    int current=static_cast<int>(catalogueFilter);
    current=(current+direction+count)%count;
    catalogueFilter=static_cast<desknx::catalog_view::FilterMode>(current);
    ++catalogueViewRevision;
    listIndex=0;listOffset=0;
    setStatus(std::string("FILTER: ")+desknx::catalog_view::FilterName(catalogueFilter),1800);
}
void cycleCatalogueSort() {
    constexpr int count=3;
    int current=(static_cast<int>(catalogueSort)+1)%count;
    catalogueSort=static_cast<desknx::catalog_view::SortMode>(current);
    ++catalogueViewRevision;
    listIndex=0;listOffset=0;
    setStatus(std::string("SORT: ")+desknx::catalog_view::SortName(catalogueSort),1800);
}
bool publishCatalogue(const desknx::catalog::ScanResult& result,
                      const std::uint64_t* expectedGeneration=nullptr) {
    if(!catalogueMutex)return false;
    // Prepare the potentially large vector copy before taking either lock. The
    // publication critical section then performs only a constant-time swap.
    std::vector<Candidate> nextCatalogue=result.items;
    // Lock order is storageCommitMutex -> catalogueMutex. Keep this order for
    // any future code needing both locks; never acquire storage while holding
    // catalogueMutex. The mount mutex stays held through the snapshot swap.
    const bool generationGuarded=expectedGeneration!=nullptr;
    bool storageLocked=false;
    if(generationGuarded) {
        if(!storageCommitMutex || SDL_LockMutex(storageCommitMutex)!=0)return false;
        storageLocked=true;
        if(!gStorageControlPlane.matchesGeneration(*expectedGeneration)) {
            SDL_UnlockMutex(storageCommitMutex);
            return false;
        }
    }
    if(SDL_LockMutex(catalogueMutex)!=0) {
        if(storageLocked)SDL_UnlockMutex(storageCommitMutex);
        return false;
    }
    catalogue.swap(nextCatalogue);
    ++catalogueRevision;
    catalogueTruncated=result.truncated;
    catalogueReady=!catalogue.empty()||result.complete;
    catalogueScanComplete=result.complete;
    catalogueSnapshotStale=false;
    catalogueNsAvailable=result.nsAvailable;
    catalogueNsError=result.nsErrorCode;
    catalogueGameCount=result.gameCount;
    catalogueNroCount=result.nroCount;
    SDL_UnlockMutex(catalogueMutex);
    if(storageLocked)SDL_UnlockMutex(storageCommitMutex);
    return true;
}
void readCatalogueState(bool& ready,bool& complete,bool& truncated,
                        bool* nsAvailable,std::uint32_t* nsError,
                        size_t* gameCount,size_t* nroCount,bool* snapshotStale) {
    if(catalogueMutex) SDL_LockMutex(catalogueMutex);
    ready=catalogueReady;
    complete=catalogueScanComplete;
    truncated=catalogueTruncated;
    if(nsAvailable)*nsAvailable=catalogueNsAvailable;
    if(nsError)*nsError=catalogueNsError;
    if(gameCount)*gameCount=catalogueGameCount;
    if(nroCount)*nroCount=catalogueNroCount;
    if(snapshotStale)*snapshotStale=catalogueSnapshotStale;
    if(catalogueMutex) SDL_UnlockMutex(catalogueMutex);
}
void finishStaleCatalogueScan() {
    if(catalogueMutex)SDL_LockMutex(catalogueMutex);
    catalogueScanComplete=true;
    catalogueSnapshotStale=true;
    if(catalogueMutex)SDL_UnlockMutex(catalogueMutex);
}
void catalogueProgress(const desknx::catalog::ScanResult& snapshot, void* context) {
    if(SDL_AtomicGet(&catalogueStop)!=0)return;
    const auto* request=static_cast<const CatalogueScanRequest*>(context);
    if(request)(void)publishCatalogue(snapshot,&request->storageGeneration);
    else (void)publishCatalogue(snapshot);
}
bool catalogueScanCancelRequested(void* context) {
    const auto* request=static_cast<const CatalogueScanRequest*>(context);
    return SDL_AtomicGet(&catalogueStop)!=0 ||
        (request && !storageGenerationMatches(request->storageGeneration));
}
int catalogueThreadMain(void* context) {
    SDL_SetThreadPriority(SDL_THREAD_PRIORITY_LOW);
    if(SDL_AtomicGet(&catalogueStop)!=0)return 0;
    const auto* request=static_cast<const CatalogueScanRequest*>(context);
    const bool forceRefresh=request&&request->forceRefresh;
    if(request&&request->reinitializeNs) {
        std::uint32_t serviceError=0;
        const bool ready=desknx::catalog::RefreshNsService(serviceError);
        desknx::diag::Write("catalogue","ns_service_refresh",
            "ready=%d rc=0x%08X",ready?1:0,
            static_cast<unsigned int>(serviceError));
    }
    desknx::diag::Write("catalogue", "thread_begin",
        "background scan started force_refresh=%d", forceRefresh ? 1 : 0);
    const auto result = desknx::catalog::Scan(catalogueProgress,
        const_cast<CatalogueScanRequest*>(request),forceRefresh,
        catalogueScanCancelRequested,const_cast<CatalogueScanRequest*>(request),
        commitCatalogueCacheFileForGeneration,
        const_cast<CatalogueScanRequest*>(request),
        request?request->storageGeneration:0);
    const bool generationCurrent=SDL_AtomicGet(&catalogueStop)==0 &&
        !result.cancelled && (request
            ?publishCatalogue(result,&request->storageGeneration)
            :publishCatalogue(result));
    if(!generationCurrent) {
        finishStaleCatalogueScan();
        desknx::diag::Write("catalogue","stale_scan_discarded",
            "captured_generation=%llu current_generation=%llu retained_previous_snapshot=1",
            static_cast<unsigned long long>(request?request->storageGeneration:0),
            static_cast<unsigned long long>(storageMountGenerationSnapshot.load(std::memory_order_acquire)));
    }
    desknx::diag::Write("catalogue", "thread_end",
        "complete=%d games=%zu nros=%zu items=%zu ns_available=%d ns_error=0x%08X truncated=%d",
        result.complete ? 1 : 0, result.gameCount, result.nroCount, result.items.size(),
        result.nsAvailable ? 1 : 0, static_cast<unsigned int>(result.nsErrorCode),
        result.truncated ? 1 : 0);
    return 0;
}
uint64_t cachedNroFileSize(const std::string& path) {
    const auto cached=nroSizeCache.find(path);
    if(cached!=nroSizeCache.end())return cached->second;
    struct stat st{};
    uint64_t bytes=0;
    if(stat(path.c_str(),&st)==0&&S_ISREG(st.st_mode)&&st.st_size>=0)
        bytes=static_cast<uint64_t>(st.st_size);
    if(nroSizeCache.size()>=1024)nroSizeCache.clear();
    nroSizeCache.emplace(path,bytes);
    return bytes;
}

void restartCatalogueScan() {
    bool complete = false;
    if(catalogueMutex) SDL_LockMutex(catalogueMutex);
    complete = catalogueScanComplete;
    if(catalogueMutex) SDL_UnlockMutex(catalogueMutex);
    if(!complete) {
        setStatus("LIBRARY SCAN IS ALREADY RUNNING",2500);
        return;
    }
    if(catalogueThread) {
        SDL_WaitThread(catalogueThread,nullptr);
        catalogueThread=nullptr;
    }
    // Keep the last good catalogue on screen. NS reinitialization and
    // enumeration happen inside the catalogue worker, not the render thread.
    if(catalogueMutex) SDL_LockMutex(catalogueMutex);
    catalogueScanComplete=false;
    if(catalogueMutex) SDL_UnlockMutex(catalogueMutex);
    catalogueWarningShown=false;
    nroSizeCache.clear();
    tileTitleWrapCache.clear();
    listIndex=0;
    listOffset=0;
    if(!captureStorageGenerationEpoch(catalogueRefreshRequest.storageGeneration))
        catalogueRefreshRequest.storageGeneration=
            storageMountGenerationSnapshot.load(std::memory_order_acquire);
    catalogueThread=SDL_CreateThread(catalogueThreadMain,
        "DeskNX catalogue refresh",&catalogueRefreshRequest);
    if(!catalogueThread) {
        if(catalogueMutex) SDL_LockMutex(catalogueMutex);
        catalogueScanComplete=true;
        if(catalogueMutex) SDL_UnlockMutex(catalogueMutex);
        setStatus("BACKGROUND RESCAN UNAVAILABLE; OLD LIBRARY KEPT",4000);
    } else {
        setStatus("RESCANNING LIBRARY IN BACKGROUND",3500);
    }
}
#ifdef DESKNX_SYSTEM_APPLET
template<typename Sender>
Result sendIpc(Sender sender) {
    if(ipcMutex) SDL_LockMutex(ipcMutex);
    const Result rc=sender();
    if(ipcMutex) SDL_UnlockMutex(ipcMutex);
    return rc;
}
Result showKeyboard(SwkbdConfig* config, char* output, size_t outputSize) {
    // The independent heartbeat thread remains active while swkbdShow owns the
    // foreground. A synchronous BUSY IPC round-trip delayed keyboard startup.
    const Uint64 started=SDL_GetTicks64();
    const Result dialogRc=swkbdShow(config,output,outputSize);
    // swkbd takes the foreground synchronously. Do not rely on SDL always
    // delivering FOCUS_LOST before the next controller/touch frame.
    cancelTouchCapturesForFocusLoss();
    desknx::diag::Write("keyboard","dialog_return","rc=0x%08X elapsed_ms=%llu",
        static_cast<unsigned int>(dialogRc),static_cast<unsigned long long>(SDL_GetTicks64()-started));
    return dialogRc;
}
int heartbeatThreadMain(void*) {
    while(SDL_AtomicGet(&heartbeatRunning)) {
        SDL_Delay(1000);
        if(!SDL_AtomicGet(&heartbeatRunning)) break;
        if(R_FAILED(sendIpc([]{return desknx::ipc::SendHeartbeat();})))
            SDL_AtomicSet(&heartbeatError,1);
    }
    return 0;
}
// IPC-06: read the initial state block the backend pushed at launch. A v1
// backend sends no block (or a legacy-sized one) - that is not an error; the
// menu simply keeps "backend decides" semantics for the user and title.
void consumeInitialState() {
    AppletStorage storage{};
    const Result rc=appletPopInData(&storage);
    if(R_FAILED(rc)) return; // nothing queued yet
    desknx::ipc::InitialState state{};
    s64 storage_size=0;
    const Result sizeRc=appletStorageGetSize(&storage,&storage_size);
    if(R_FAILED(sizeRc)||storage_size<static_cast<s64>(sizeof(state))) {
        appletStorageClose(&storage);
        return;
    }
    const Result readRc=appletStorageRead(&storage,0,&state,sizeof(state));
    appletStorageClose(&storage);
    if(R_FAILED(readRc)) return;
    if(state.magic!=desknx::ipc::Magic||state.header_size!=desknx::ipc::InitialStateSize)
        return; // not our block (e.g. v1 backend): ignore, stay compatible
    g_initialState=state;
    if(accountUidIsValid(&state.selected_user)) {
        g_backendUser=state.selected_user; g_backendHasUser=true;
        uiSelectedUser=state.selected_user;
        uiHasSelectedUser=true;
        for(const auto& user:consoleUsers) {
            if(sameAccountUid(user.uid,uiSelectedUser)) {
                selectedUserLabel=user.nickname;
                break;
            }
        }
    }
    if(state.app_state>=2&&state.app_title_id!=0) g_backendAppTitle=state.app_title_id;
    else g_backendAppTitle=0;
    g_backendAppSuspended=state.app_state==3&&state.app_title_id!=0;
    if(state.degraded) setStatus("DEGRADED MODE: SD UNAVAILABLE",6000); // REC-04
    if(state.last_launch_rc!=0) {
        char detail[96]{};
        std::snprintf(detail,sizeof(detail),"LAST LAUNCH FAILED: 0X%08X TITLE 0X%016llX",
                      static_cast<unsigned int>(state.last_launch_rc),
                      static_cast<unsigned long long>(state.last_launch_title));
        setStatus(detail,7000);
    }
}
// §4.4 live events. Same header framing as commands but carrying Event ids;
// unknown events are ignored so future backends stay forward-compatible.
void pollBackendEvents() {
    AppletStorage storage{};
    const Result rc=appletPopInData(&storage);
    if(R_FAILED(rc)) return;
    desknx::ipc::Header hdr{};
    s64 storage_size=0;
    const Result sizeRc=appletStorageGetSize(&storage,&storage_size);
    if(R_FAILED(sizeRc)||storage_size<static_cast<s64>(sizeof(hdr))) {
        appletStorageClose(&storage); return;
    }
    const Result readRc=appletStorageRead(&storage,0,&hdr,sizeof(hdr));
    if(R_FAILED(readRc)||hdr.magic!=desknx::ipc::Magic||
       !desknx::ipc::rules::IsSupportedVersion(hdr.version)||
       hdr.header_size!=sizeof(hdr)||
       !desknx::ipc::rules::IsValidPayloadSize(hdr.payload_size)||
       static_cast<u64>(storage_size)<static_cast<u64>(sizeof(hdr))+hdr.payload_size) {
        appletStorageClose(&storage); return;
    }
    const u32 command=hdr.command; // actually an Event id in this direction
    if(command==static_cast<u32>(desknx::ipc::Event::AppExited)&&
       hdr.payload_size==sizeof(desknx::ipc::AppExitedEvent)) {
        desknx::ipc::AppExitedEvent payload{};
        if(R_SUCCEEDED(appletStorageRead(&storage,sizeof(hdr),&payload,sizeof(payload)))) {
            if(payload.title_id==g_backendAppTitle) {
                g_backendAppTitle=0;
                g_backendAppSuspended=false;
            }
            setStatus(payload.reason?"GAME CLOSED BY SYSTEM":"GAME EXITED",4000);
        }
    } else if(command==static_cast<u32>(desknx::ipc::Event::AppLaunchFailed)&&
              hdr.payload_size==sizeof(desknx::ipc::AppLaunchFailedEvent)) {
        desknx::ipc::AppLaunchFailedEvent payload{};
        if(R_SUCCEEDED(appletStorageRead(&storage,sizeof(hdr),&payload,sizeof(payload)))) {
            char detail[96]{};
            std::snprintf(detail,sizeof(detail),"LAUNCH FAILED: 0X%08X",
                          static_cast<unsigned int>(payload.rc));
            setStatus(detail,6000); // LNC-07: code shown, human text by table later
        }
    } else if(command==static_cast<u32>(desknx::ipc::Event::SdRemoved)) {
        setStatus("SD CARD REMOVED - HOME BREW UNAVAILABLE",8000); // REC-05
    } else if(command==static_cast<u32>(desknx::ipc::Event::LowBattery)) {
        setStatus("LOW BATTERY - SYSTEM WILL SLEEP SOON",8000);
    }
    appletStorageClose(&storage);
}
void startHeartbeatThread() {
    SDL_AtomicSet(&heartbeatError,0); SDL_AtomicSet(&heartbeatRunning,1);
    heartbeatThread=SDL_CreateThread(heartbeatThreadMain,"DeskNX heartbeat",nullptr);
    if(!heartbeatThread){SDL_AtomicSet(&heartbeatRunning,0);setStatus("HEARTBEAT THREAD FAILED",4000);}
}
void stopHeartbeatThread() {
    SDL_AtomicSet(&heartbeatRunning,0);
    if(heartbeatThread){SDL_WaitThread(heartbeatThread,nullptr);heartbeatThread=nullptr;}
}
#else
Result showKeyboard(SwkbdConfig* config, char* output, size_t outputSize) {
    const Uint64 started=SDL_GetTicks64();
    const Result rc=swkbdShow(config,output,outputSize);
    cancelTouchCapturesForFocusLoss();
    desknx::diag::Write("keyboard","dialog_return","rc=0x%08X elapsed_ms=%llu",
        static_cast<unsigned int>(rc),static_cast<unsigned long long>(SDL_GetTicks64()-started));
    return rc;
}
#endif

bool isSafeNroPath(const std::string& path) {
    constexpr char prefix[] = "sdmc:/switch/";
    if (path.compare(0, sizeof(prefix) - 1, prefix) != 0 ||
        path.find("..") != std::string::npos || path.find('\0') != std::string::npos ||
        path.size() < (sizeof(prefix) - 1) + 5)
        return false;
    std::string extension = path.substr(path.size() - 4);
    for (char& c : extension)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    if (extension != ".nro") return false;
    struct stat st{};
    return stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

bool validateHistoryNroPathForPersistence(const std::string& path,void*) {
    return isSafeNroPath(path);
}

bool validateHistorySnapshot(const std::string& contents,void* context) {
    auto* parsed=static_cast<std::vector<HistoryEntry>*>(context);
    return parsed&&desknx::launch_history::parse(
        contents,*parsed,validateHistoryNroPathForPersistence,nullptr);
}

void loadHistory() {
    if(!sdMounted)return;
    std::vector<HistoryEntry> loaded;
    std::string serialized;
    const auto source=desknx::persist::readValidatedWithBackup(
        HISTORY_FILE,HISTORY_BAK_FILE,desknx::launch_history::MaxFileBytes,
        validateHistorySnapshot,&loaded,serialized);
    if(source==desknx::persist::FileSource::None) {
        desknx::diag::Write("history","load_empty","primary=%s backup=%s",
            HISTORY_FILE,HISTORY_BAK_FILE);
        return;
    }
    const auto historySchema=desknx::migration::inspect(
        serialized,desknx::migration::LaunchHistorySchema);
    desknx::diag::Write("migration","schema_inspected",
        "domain=launch_history source_version=%u target_version=%u status=%u",
        historySchema.sourceVersion,historySchema.targetVersion,
        static_cast<unsigned int>(historySchema.status));
    recentLaunches=std::move(loaded);
    if(source==desknx::persist::FileSource::Backup) {
        desknx::diag::Write("history","backup_restored","path=%s entries=%zu",
            HISTORY_BAK_FILE,recentLaunches.size());
        setStatus("RECENT HISTORY RESTORED FROM BACKUP",4000);
    } else {
        desknx::diag::Write("history","loaded","path=%s entries=%zu",
            HISTORY_FILE,recentLaunches.size());
    }
    if(!recentLaunches.empty())lastLaunched=recentLaunches.front().title;
}

void saveHistory() {
    if(!sdMounted)return;
    AuxiliaryFileSaveJob job;
    job.contents=desknx::launch_history::serialize(recentLaunches);
    if(job.contents.empty()) {
        desknx::diag::Write("history","serialize_failed","entries=%zu",recentLaunches.size());
        return;
    }
    job.temporaryPath=HISTORY_TMP;
    job.targetPath=HISTORY_FILE;
    job.backupPath=HISTORY_BAK_FILE;
    job.tempCommitOperation="history-temp";
    job.publishCommitOperation="history-publish";
    job.failureMessage="RECENT HISTORY SAVE FAILED";
    scheduleAuxiliaryFileSave(AuxiliarySaveSlot::History,std::move(job),0);
}

void recordRecentLaunch(const Tile& tile) {
    if(tile.kind!=Kind::Game&&tile.kind!=Kind::Nro)return;
    recentLaunches.erase(std::remove_if(recentLaunches.begin(),recentLaunches.end(),
        [&](const HistoryEntry& e){return e.kind==tile.kind&&e.data==tile.data;}),recentLaunches.end());
    recentLaunches.insert(recentLaunches.begin(),{tile.kind,tile.title,tile.data});
    ++recentLaunchRevision;
    if(recentLaunches.size()>10)recentLaunches.resize(10);
    lastLaunched=tile.title;saveHistory();
}

std::string calendarDateKey(std::time_t stamp) {
    std::tm date{};
    const std::tm* local=std::localtime(&stamp);
    if(!local)return {};
    date=*local;
    char value[16]{};
    std::snprintf(value,sizeof(value),"%04d-%02d-%02d",
        date.tm_year+1900,date.tm_mon+1,date.tm_mday);
    return value;
}
bool validCalendarDateKey(const std::string& key) {
    if(key.size()!=10||key[4]!='-'||key[7]!='-')return false;
    for(std::size_t i=0;i<key.size();++i)
        if(i!=4&&i!=7&&(key[i]<'0'||key[i]>'9'))return false;
    return true;
}
void loadCalendarNotes() {
    if(!sdMounted)return;
    const char* paths[]={CALENDAR_NOTES_FILE,CALENDAR_NOTES_BAK};
    for(const char* path:paths) {
        struct stat st{};
        if(stat(path,&st)!=0||!S_ISREG(st.st_mode)||st.st_size<=0||
           static_cast<std::uint64_t>(st.st_size)>512u*1024u)continue;
        std::ifstream input(path,std::ios::binary);
        std::string header,line;
        if(!input||!std::getline(input,header)||header!="DESKNXC1")continue;
        std::map<std::string,std::string> parsed;
        while(std::getline(input,line)&&parsed.size()<512) {
            const std::size_t split=line.find('\t');
            if(split!=10||line.size()-split-1>512)continue;
            const std::string key=line.substr(0,split);
            if(validCalendarDateKey(key))parsed[key]=line.substr(split+1);
        }
        if(input.bad())continue;
        calendarNotes=std::move(parsed);
        if(path!=CALENDAR_NOTES_FILE)
            setStatus("CALENDAR NOTES RESTORED FROM BACKUP",3000);
        return;
    }
}
bool saveCalendarNotes() {
    if(!sdMounted)return false;
    std::ostringstream snapshot;
    snapshot<<"DESKNXC1\n";
    for(const auto& entry:calendarNotes) {
        if(validCalendarDateKey(entry.first)&&entry.second.size()<=512)
            snapshot<<entry.first<<'\t'<<safeField(entry.second)<<'\n';
    }

    AuxiliaryFileSaveJob job;
    job.contents=snapshot.str();
    job.temporaryPath=CALENDAR_NOTES_TMP;
    job.targetPath=CALENDAR_NOTES_FILE;
    job.backupPath=CALENDAR_NOTES_BAK;
    job.tempCommitOperation="calendar-notes-temp";
    job.publishCommitOperation="calendar-notes-publish";
    job.failureMessage="CALENDAR NOTES SAVE FAILED";
    scheduleAuxiliaryFileSave(AuxiliarySaveSlot::CalendarNotes,std::move(job));
    return true;
}

std::string currentCalendarNote() {
    const std::string key=calendarDateKey(std::time(nullptr));
    const auto found=calendarNotes.find(key);
    return found==calendarNotes.end()?std::string{}:found->second;
}
void editCalendarNote() {
    if(!sdMounted) {
        setStatus("CALENDAR NOTES NEED AN SD CARD",3000);
        return;
    }
    const std::string key=calendarDateKey(std::time(nullptr));
    const auto found=calendarNotes.find(key);
    const std::string current=found==calendarNotes.end()?std::string{}:found->second;
    SwkbdConfig config{};
    const Result createRc=swkbdCreate(&config,0);
    if(R_FAILED(createRc)){setStatus("KEYBOARD UNAVAILABLE",2500);return;}
    swkbdConfigMakePresetDefault(&config);
    swkbdConfigSetHeaderText(&config,languageRussian?
        "Заметка на сегодня":"Note for today");
    swkbdConfigSetInitialText(&config,current.c_str());
    char value[513]{};
    std::snprintf(value,sizeof(value),"%s",current.c_str());
    const Result rc=showKeyboard(&config,value,sizeof(value));
    swkbdClose(&config);
    if(R_FAILED(rc))return;
    const std::size_t length=std::min<std::size_t>(
        std::strlen(value),sizeof(value)-1);
    std::string note(value,length);
    const std::size_t first=note.find_first_not_of(" \t\r\n");
    if(first==std::string::npos)note.clear();
    else {
        const std::size_t last=note.find_last_not_of(" \t\r\n");
        note=note.substr(first,last-first+1);
    }
    if(note.empty())calendarNotes.erase(key);
    else calendarNotes[key]=std::move(note);
    if(saveCalendarNotes())setStatus(languageRussian?"ЗАМЕТКА ДОБАВЛЕНА В ОЧЕРЕДЬ СОХРАНЕНИЯ":"DAY NOTE SAVE QUEUED",2500);
}

bool readFavoritesFile(const char* path,std::vector<std::string>& output) {
    struct stat st{};
    constexpr std::uint64_t MaxFavoritesBytes=32u*1024u;
    if(!path||stat(path,&st)!=0||!S_ISREG(st.st_mode)||
       st.st_size<=0||static_cast<std::uint64_t>(st.st_size)>MaxFavoritesBytes)return false;
    std::ifstream input(path,std::ios::binary);
    std::string line;
    if(!input||!std::getline(input,line)||line!="DESKNXF1")return false;
    std::vector<std::string> parsed;
    while(std::getline(input,line)&&parsed.size()<256) {
        if(line.size()!=16||!desknx::model::isTitleId(line))continue;
        if(std::find(parsed.begin(),parsed.end(),line)==parsed.end())
            parsed.push_back(line);
    }
    if(input.bad())return false;
    output=std::move(parsed);
    return true;
}
void loadFavorites() {
    if(!sdMounted)return;
    std::vector<std::string> loaded;
    if(readFavoritesFile(FAVORITES_FILE,loaded)) {
        favoriteTitleIds=std::move(loaded);
        ++favoritesRevision;
    } else if(readFavoritesFile(FAVORITES_BAK,loaded)) {
        favoriteTitleIds=std::move(loaded);
        ++favoritesRevision;
        setStatus("FAVORITES RESTORED FROM BACKUP",3500);
    }
}
bool saveFavorites() {
    if(!sdMounted)return false;
    std::ostringstream snapshot;
    snapshot<<"DESKNXF1\n";
    for(const auto& id:favoriteTitleIds)
        if(desknx::model::isTitleId(id))snapshot<<id<<"\n";

    AuxiliaryFileSaveJob job;
    job.contents=snapshot.str();
    job.temporaryPath=FAVORITES_TMP;
    job.targetPath=FAVORITES_FILE;
    job.backupPath=FAVORITES_BAK;
    job.tempCommitOperation="favorites-temp";
    job.publishCommitOperation="favorites-publish";
    job.failureMessage="FAVORITES SAVE FAILED";
    scheduleAuxiliaryFileSave(AuxiliarySaveSlot::Favorites,std::move(job));
    return true;
}

bool isFavoriteTitleId(const std::string& titleId) {
    return std::find(favoriteTitleIds.begin(),favoriteTitleIds.end(),titleId)!=
        favoriteTitleIds.end();
}
bool toggleFavorite(const Tile& tile) {
    if(tile.kind!=Kind::Game||!desknx::model::isTitleId(tile.data)) {
        setStatus("FAVORITES SUPPORT INSTALLED GAMES",2200);
        return false;
    }
    const auto found=std::find(favoriteTitleIds.begin(),favoriteTitleIds.end(),tile.data);
    if(found!=favoriteTitleIds.end()) {
        const std::size_t oldIndex=static_cast<std::size_t>(
            std::distance(favoriteTitleIds.begin(),found));
        favoriteTitleIds.erase(found);
        if(saveFavorites()) {
            ++favoritesRevision;
            setStatus((languageRussian?"УДАЛЕНО ИЗ ИЗБРАННОГО: ":
                "REMOVED FROM FAVORITES: ")+tile.title);
        } else {
            favoriteTitleIds.insert(favoriteTitleIds.begin()+
                static_cast<std::ptrdiff_t>(std::min(oldIndex,favoriteTitleIds.size())),tile.data);
            return false;
        }
        return true;
    }
    if(favoriteTitleIds.size()>=256) {
        setStatus("FAVORITES LIMIT REACHED",2500);
        return false;
    }
    favoriteTitleIds.insert(favoriteTitleIds.begin(),tile.data);
    if(saveFavorites()) {
        ++favoritesRevision;
        setStatus((languageRussian?"ДОБАВЛЕНО В ИЗБРАННОЕ: ":
            "ADDED TO FAVORITES: ")+tile.title);
        return true;
    }
    favoriteTitleIds.erase(std::remove(favoriteTitleIds.begin(),
        favoriteTitleIds.end(),tile.data),favoriteTitleIds.end());
    return false;
}
std::vector<Tile> favoriteTiles() {
    const auto all=catalogueSnapshot();
    std::vector<Tile> result;
    result.reserve(favoriteTitleIds.size());
    for(const auto& id:favoriteTitleIds) {
        const auto it=std::find_if(all.begin(),all.end(),[&](const Candidate& entry) {
            return entry.kind==Kind::Game&&entry.data==id;
        });
        if(it!=all.end())result.push_back(Tile{Kind::Game,it->title,it->data,0,0,1,1,it->color});
    }
    return result;
}
void openFavorites() {
    favoritesView=favoriteTiles();
    favoritesIndex=0;
    favoritesOffset=0;
    favoritesOpen=true;
}

std::vector<Tile> gameLibraryTiles(std::size_t limit,bool recentFirst=true) {
    const auto all=catalogueSnapshot();
    std::vector<Tile> result;
    result.reserve(std::min<std::size_t>(limit,all.size()));
    auto appendById=[&](const std::string& id) {
        if(result.size()>=limit)return;
        if(std::any_of(result.begin(),result.end(),[&](const Tile& tile){return tile.data==id;}))return;
        const auto found=std::find_if(all.begin(),all.end(),[&](const Candidate& item) {
            return item.kind==Kind::Game&&item.data==id;
        });
        if(found!=all.end())
            result.push_back(Tile{Kind::Game,found->title,found->data,0,0,1,1,found->color});
    };
    // Recent launches and favourites can be surfaced first; users may switch
    // to a strictly alphabetical catalogue from the widget editor.
    if(recentFirst) {
        for(const auto& entry:recentLaunches)if(entry.kind==Kind::Game)appendById(entry.data);
        for(const auto& id:favoriteTitleIds)appendById(id);
    }
    std::vector<Candidate> games;
    for(const auto& item:all)if(item.kind==Kind::Game)games.push_back(item);
    std::sort(games.begin(),games.end(),[](const Candidate& a,const Candidate& b) {
        return a.title<b.title;
    });
    for(const auto& item:games)appendById(item.data);
    if(!recentFirst)
        for(const auto& id:favoriteTitleIds)appendById(id);
    if(result.size()>limit)result.resize(limit);
    return result;
}

std::uint64_t currentWidgetCatalogueRevision() {
    if(!catalogueMutex)return catalogueRevision;
    SDL_LockMutex(catalogueMutex);
    const std::uint64_t revision=catalogueRevision;
    SDL_UnlockMutex(catalogueMutex);
    return revision;
}

void prepareWidgetCollectionSnapshots() {
    const std::uint64_t catalogueRev=currentWidgetCatalogueRevision();
    if(catalogueRev==widgetCollectionCatalogueRevision &&
       favoritesRevision==widgetCollectionFavoritesRevision &&
       recentLaunchRevision==widgetCollectionRecentRevision)return;

    const auto all=catalogueSnapshot();
    std::unordered_map<std::string,const Candidate*> gamesById;
    gamesById.reserve(all.size());
    std::vector<const Candidate*> sortedGames;
    sortedGames.reserve(all.size());
    for(const auto& item:all) {
        if(item.kind!=Kind::Game||!desknx::model::isTitleId(item.data))continue;
        gamesById.emplace(item.data,&item);
        sortedGames.push_back(&item);
    }
    std::sort(sortedGames.begin(),sortedGames.end(),
        [](const Candidate* a,const Candidate* b) {
            if(a->title!=b->title)return a->title<b->title;
            return a->data<b->data;
        });

    constexpr std::size_t WidgetLimit=6;
    auto appendById=[&](std::vector<Tile>& target,const std::string& id) {
        if(target.size()>=WidgetLimit)return;
        if(std::any_of(target.begin(),target.end(),
            [&](const Tile& existing){return existing.data==id;}))return;
        const auto found=gamesById.find(id);
        if(found==gamesById.end())return;
        const Candidate& game=*found->second;
        target.push_back(Tile{Kind::Game,game.title,game.data,0,0,1,1,game.color});
    };

    std::vector<Tile> favoriteSnapshot;
    favoriteSnapshot.reserve(WidgetLimit);
    for(const auto& id:favoriteTitleIds)appendById(favoriteSnapshot,id);

    std::vector<Tile> alphabeticalSnapshot;
    alphabeticalSnapshot.reserve(WidgetLimit);
    for(const Candidate* game:sortedGames) {
        if(alphabeticalSnapshot.size()>=WidgetLimit)break;
        alphabeticalSnapshot.push_back(
            Tile{Kind::Game,game->title,game->data,0,0,1,1,game->color});
    }

    std::vector<Tile> recentSnapshot;
    recentSnapshot.reserve(WidgetLimit);
    for(const auto& entry:recentLaunches)
        if(entry.kind==Kind::Game)appendById(recentSnapshot,entry.data);
    for(const auto& id:favoriteTitleIds)appendById(recentSnapshot,id);
    for(const Candidate* game:sortedGames) {
        if(recentSnapshot.size()>=WidgetLimit)break;
        appendById(recentSnapshot,game->data);
    }

    widgetFavoritesCache.swap(favoriteSnapshot);
    widgetGameLibraryRecentCache.swap(recentSnapshot);
    widgetGameLibraryAlphabeticalCache.swap(alphabeticalSnapshot);
    widgetCollectionCatalogueRevision=catalogueRev;
    widgetCollectionFavoritesRevision=favoritesRevision;
    widgetCollectionRecentRevision=recentLaunchRevision;
}

std::vector<HistoryEntry> recentEntriesForModal() {
    if(!recentGamesOnly)return recentLaunches;
    std::vector<HistoryEntry> games;
    for(const auto& entry:recentLaunches)if(entry.kind==Kind::Game)games.push_back(entry);
    return games;
}
void openRecentGames() {
    recentGamesOnly=true;
    recentIndex=0;
    recentOffset=0;
    recentOpen=true;
}
void openRecentAll() {
    recentGamesOnly=false;
    recentIndex=0;
    recentOffset=0;
    recentOpen=true;
}
bool backupBrokenLayout() {
    struct stat st{};
    if (stat(CFG_FILE, &st) != 0) return errno == ENOENT;
    if (!S_ISREG(st.st_mode)) {
        setStatus("LAYOUT PATH IS NOT A REGULAR FILE", 4500);
        return false;
    }
    std::time_t now = std::time(nullptr);
    std::tm* tmv = std::localtime(&now);
    char stamp[32]{};
    if (tmv) std::strftime(stamp, sizeof(stamp), "%Y%m%dT%H%M%S", tmv);
    else std::snprintf(stamp, sizeof(stamp), "%u", static_cast<unsigned int>(SDL_GetTicks()));

    char dest[192]{};
    for (int i = 0; i < 100; ++i) {
        if (i == 0)
            std::snprintf(dest, sizeof(dest), "%s-%s.tsv", CFG_BACKUP_BASE, stamp);
        else
            std::snprintf(dest, sizeof(dest), "%s-%s-%d.tsv", CFG_BACKUP_BASE, stamp, i);
        struct stat existing{};
        if (stat(dest, &existing) == 0) continue;
        if (std::rename(CFG_FILE, dest) == 0) {
            if(!commitSdCard("corrupt-layout-preserve")) {
                setStatus("LAYOUT BACKUP CREATED BUT COMMIT FAILED",5000);
                return false;
            }
            setStatus("INVALID LAYOUT PRESERVED", 4500);
            return true;
        }
        break;
    }
    setStatus("LAYOUT INVALID; BACKUP FAILED", 4500);
    return false;
}

bool saveActiveWorkspaceState() {
    if(!sdMounted || desks.empty() || deskIndex<0 ||
       deskIndex>=static_cast<int>(desks.size())) return false;
    const std::string state=
        desknx::layout::serializeActiveWorkspaceState(desks,deskIndex);
    if(state.empty()) return false;
    if(activeWorkspaceMarkerKnown&&persistedActiveWorkspaceMarker==state) {
        struct stat markerStat{};
        if(stat(ACTIVE_WORKSPACE_FILE,&markerStat)==0&&
           S_ISREG(markerStat.st_mode)&&
           markerStat.st_size==static_cast<off_t>(state.size())) {
            activeWorkspaceMarkerPending=false;
            activeWorkspaceMarkerDue=0;
            return true;
        }
    }
    // Active desk is a small navigation hint: publish atomically, then perform
    // one SD commit. The previous marker remains in .bak until a later save.
    const auto status=desknx::workspace_storage::writeActiveWorkspace(
        desknx::workspace_storage::Paths{},desks,deskIndex,
        commitSdCardForPersistence,nullptr,"active-workspace-temp",
        "active-workspace-publish",false,true);
    if(status!=desknx::persist::WriteStatus::Success)return false;
    persistedActiveWorkspaceMarker=state;
    activeWorkspaceMarkerKnown=true;
    activeWorkspaceMarkerPending=false;
    activeWorkspaceMarkerDue=0;
    return true;
}

void scheduleActiveWorkspaceSave() {
    if(!sdMounted || desks.empty() || deskIndex<0 ||
       deskIndex>=static_cast<int>(desks.size())) return;
    activeWorkspaceMarkerPending=true;
    activeWorkspaceMarkerDue=SDL_GetTicks()+550;
}

bool flushActiveWorkspaceSave() {
    if(!activeWorkspaceMarkerPending) return true;
    if(enqueueLayoutSave(true)) {
        // This function is called only after the active-workspace quiet deadline
        // has elapsed. Do not apply the scheduler's 550 ms debounce a second time.
        layoutSaveScheduler.forceDue(SDL_GetTicks());
        activeWorkspaceMarkerPending=false;
        activeWorkspaceMarkerDue=0;
        return true;
    }
    // Queue creation failure must not block navigation. Retry after a quiet
    // interval; launch and shutdown still force a synchronous, checked save.
    activeWorkspaceMarkerDue=SDL_GetTicks()+2500;
    desknx::diag::Write("layout","active_workspace_debounce_retry",
                        "index=%d",deskIndex);
    return false;
}

bool loadActiveWorkspaceState() {
    if(!sdMounted || desks.empty()) return false;
    int restoredIndex=deskIndex;
    const auto source=desknx::workspace_storage::readActiveWorkspace(
        desknx::workspace_storage::Paths{},desks,restoredIndex);
    if(source==desknx::persist::FileSource::None)return false;

    deskIndex=restoredIndex;
    if(source==desknx::persist::FileSource::Primary) {
        persistedActiveWorkspaceMarker=
            desknx::layout::serializeActiveWorkspaceState(desks,deskIndex);
        activeWorkspaceMarkerKnown=!persistedActiveWorkspaceMarker.empty();
    } else {
        persistedActiveWorkspaceMarker.clear();
        activeWorkspaceMarkerKnown=false;
    }
    activeWorkspaceMarkerPending=false;
    activeWorkspaceMarkerDue=0;
    selectedX=selectedY=0;
    if(source==desknx::persist::FileSource::Backup) {
        desknx::diag::Write("layout","active_workspace_backup_restored",
            "index=%d name=%s",deskIndex,desks[static_cast<size_t>(deskIndex)].name.c_str());
        setStatus("ACTIVE DESKTOP RESTORED FROM BACKUP",4000);
    } else {
        desknx::diag::Write("layout","active_workspace_restored",
            "index=%d name=%s",deskIndex,desks[static_cast<size_t>(deskIndex)].name.c_str());
    }
    return true;
}
bool saveLayout() {
    const Uint64 saveStarted=SDL_GetTicks64();
    drainAsyncLayoutSaver();
    if(!sdMounted) {
        setStatus("SAVE FAILED: SD CARD NOT MOUNTED",3500);
        return false;
    }
    if (layoutSaveBlocked) {
        setStatus("SAVE BLOCKED: PRESERVE LAYOUT BACKUP", 4500);
        return false;
    }
    const std::string serialized=desknx::layout::serialize(desks,deskIndex);
    const std::string shape=desknx::layout::serialize(desks,0);
    if(serialized.empty()||shape.empty()) {
        setStatus("LAYOUT INVALID; SAVE REFUSED",3500);
        return false;
    }
    const uint64_t shapeHash=desknx::model::stableHash(shape);
    struct stat primaryStat{};
    const bool primaryExists=stat(CFG_FILE,&primaryStat)==0&&S_ISREG(primaryStat.st_mode);
    const bool mustRewritePrimary=layoutPrimaryNeedsRewrite||!primaryExists||
        !persistedLayoutShapeKnown||persistedLayoutShapeHash!=shapeHash||
        layoutNeedsMigration;

    // The active desk has its own validated, atomic marker. When only deskIndex
    // changed, do not rewrite every tile or rotate the full-layout backup.
    if(!mustRewritePrimary && saveActiveWorkspaceState()) {
        layoutSaveScheduler.clear();
        layoutLoaded=true;
        size_t tileCount=0;for(const auto& workspace:desks)tileCount+=workspace.tiles.size();
        desknx::diag::Write("layout","saved",
            "mode=active_marker workspaces=%zu tiles=%zu active=%d elapsed_ms=%llu",
            desks.size(),tileCount,deskIndex,
            static_cast<unsigned long long>(SDL_GetTicks64()-saveStarted));
        return true;
    }

    mkdir("sdmc:/switch",0777);mkdir(CFG_DIR,0777);
    const std::string activeState=
        desknx::layout::serializeActiveWorkspaceState(
            deskIndex,desks.size(),shapeHash,
            desks[static_cast<size_t>(deskIndex)].name);
    const auto writeResult=desknx::workspace_storage::writeSnapshotBytes(
        desknx::workspace_storage::Paths{},serialized,activeState,
        commitSdCardForPersistence,nullptr,"layout-temp","layout-publish");
    const auto writeStatus=writeResult.status;
    if(!writeResult.success()) {
        if(writeStatus==desknx::persist::WriteStatus::RollbackFailed||
           writeStatus==desknx::persist::WriteStatus::PublishCommitFailed) {
            layoutSaveBlocked=true;
            setStatus("LAYOUT COMMIT FAILED; KEEP layout.bak",5000);
        } else if(writeStatus==desknx::persist::WriteStatus::TempCommitFailed) {
            setStatus("LAYOUT SD COMMIT FAILED; OLD FILE KEPT",4000);
        } else if(writeStatus==desknx::persist::WriteStatus::ReplaceFailed) {
            setStatus("SAVE FAILED: RENAME ERROR",3500);
        } else {
            setStatus("SAVE FAILED: WRITE ERROR",3500);
        }
        return false;
    }
    persistedLayoutShapeHash=shapeHash;
    persistedLayoutShapeKnown=true;
    layoutPrimaryNeedsRewrite=false;
    layoutNeedsMigration=false;
    persistedActiveWorkspaceMarker=activeState;
    activeWorkspaceMarkerKnown=!persistedActiveWorkspaceMarker.empty();
    activeWorkspaceMarkerPending=false;
    activeWorkspaceMarkerDue=0;
    layoutLoaded=true;
    size_t tileCount=0;for(const auto& workspace:desks)tileCount+=workspace.tiles.size();
    desknx::diag::Write("layout","saved",
        "mode=full workspaces=%zu tiles=%zu active=%d bytes=%zu elapsed_ms=%llu",
        desks.size(),tileCount,deskIndex,serialized.size(),
        static_cast<unsigned long long>(SDL_GetTicks64()-saveStarted));
    layoutSaveScheduler.clear();
    setStatus("LAYOUT SAVED",1600);
    return true;
}

namespace {
bool writeActiveWorkspaceSnapshot(const LayoutSaveJob& job) {
    if(job.activeWorkspaceState.empty())return false;
    if(job.previousMarkerKnown&&
       job.previousActiveMarker==job.activeWorkspaceState) {
        struct stat markerStat{};
        if(stat(ACTIVE_WORKSPACE_FILE,&markerStat)==0&&
           S_ISREG(markerStat.st_mode)&&
           markerStat.st_size==static_cast<off_t>(job.activeWorkspaceState.size()))
            return true;
    }
    mkdir("sdmc:/switch",0777);
    mkdir(CFG_DIR,0777);
    const auto status=desknx::workspace_storage::writeActiveWorkspaceBytes(
        desknx::workspace_storage::Paths{},job.activeWorkspaceState,
        commitSdCardForGeneration,
        const_cast<std::uint64_t*>(&job.storageGeneration),
        "active-workspace-temp","active-workspace-async-publish",false,true);
    return status==desknx::persist::WriteStatus::Success;
}

int layoutSaveThreadMain(void* context) {
    SDL_SetThreadPriority(SDL_THREAD_PRIORITY_LOW);
    auto* job=static_cast<LayoutSaveJob*>(context);
    LayoutSaveOutcome outcome{};
    outcome.markerOnly=job?job->markerOnly:false;

    if(!job) {
        std::snprintf(outcome.message,sizeof(outcome.message),"LAYOUT SAVE JOB MISSING");
        layoutSaveOutcome=outcome;
        SDL_AtomicSet(&layoutSaveDone,1);
        return 0;
    }

    if(!storageGenerationIsCurrent(job->storageGeneration)) {
        std::snprintf(outcome.message,sizeof(outcome.message),
                      "SD CARD CHANGED; LAYOUT SAVE CANCELLED");
        layoutSaveOutcome=outcome;
        SDL_AtomicSet(&layoutSaveDone,1);
        return 0;
    }

    bool primaryOk=false;
    if(job->markerOnly) {
        // A desk switch cannot change the layout's shape. The prevalidated marker
        // is already complete, so this path does no model walk or serialization.
        primaryOk=!job->activeWorkspaceState.empty();
        job->shapeHash=job->persistedShapeHash;
        outcome.shapeHash=job->shapeHash;
    } else {
        // Full saves serialize the immutable copy exactly twice: one canonical
        // shape for hashing and one layout containing the active index. Reuse
        // that hash to build the marker instead of serializing the model again.
        job->serializedLayout=desknx::layout::serialize(
            job->workspaceSnapshot,job->activeWorkspace);
        const std::string shape=desknx::layout::serialize(
            job->workspaceSnapshot,0);
        if(!shape.empty())
            job->shapeHash=desknx::model::stableHash(shape);
        if(!job->workspaceSnapshot.empty() &&
           job->activeWorkspace>=0 &&
           job->activeWorkspace<static_cast<int>(job->workspaceSnapshot.size())) {
            job->activeWorkspaceState=
                desknx::layout::serializeActiveWorkspaceState(
                    job->activeWorkspace,job->workspaceSnapshot.size(),
                    job->shapeHash,
                    job->workspaceSnapshot[static_cast<std::size_t>(
                        job->activeWorkspace)].name);
        }
        primaryOk=!job->serializedLayout.empty()&&!shape.empty()&&
                  !job->activeWorkspaceState.empty();
        if(primaryOk) {
            outcome.shapeHash=job->shapeHash;
            struct stat primaryStat{};
            const bool primaryExists=stat(CFG_FILE,&primaryStat)==0&&
                S_ISREG(primaryStat.st_mode);
            job->rewritePrimary=
                job->primaryNeedsRewrite||!primaryExists||
                !job->persistedShapeKnown||
                job->persistedShapeHash!=job->shapeHash||
                job->needsMigration;
        }
    }
    if(!primaryOk) {
        std::snprintf(outcome.message,sizeof(outcome.message),
                      "LAYOUT INVALID; SAVE REFUSED");
    }

    if(primaryOk&&job->rewritePrimary) {
        mkdir("sdmc:/switch",0777);
        mkdir(CFG_DIR,0777);
        const auto writeResult=desknx::workspace_storage::writeSnapshotBytes(
            desknx::workspace_storage::Paths{},job->serializedLayout,
            job->activeWorkspaceState,commitSdCardForGeneration,
            &job->storageGeneration,
            "layout-async-temp","layout-async-publish");
        outcome.primaryWritten=writeResult.layoutPublished;
        outcome.markerWritten=writeResult.activeMarkerPublished;
        if(!writeResult.success()) {
            primaryOk=false;
            const auto writeStatus=writeResult.status;
            outcome.blocked=
                writeStatus==desknx::persist::WriteStatus::RollbackFailed||
                writeStatus==desknx::persist::WriteStatus::PublishCommitFailed;
            switch(writeStatus) {
                case desknx::persist::WriteStatus::OpenFailed:
                    std::snprintf(outcome.message,sizeof(outcome.message),
                                  "SAVE FAILED: SD CARD NOT WRITABLE");
                    break;
                case desknx::persist::WriteStatus::WriteFailed:
                    std::snprintf(outcome.message,sizeof(outcome.message),
                                  "SAVE FAILED: WRITE ERROR");
                    break;
                case desknx::persist::WriteStatus::TempCommitFailed:
                    std::snprintf(outcome.message,sizeof(outcome.message),
                                  "LAYOUT SD COMMIT FAILED; OLD FILE KEPT");
                    break;
                case desknx::persist::WriteStatus::ReplaceFailed:
                    std::snprintf(outcome.message,sizeof(outcome.message),
                                  "SAVE FAILED: RENAME ERROR");
                    break;
                case desknx::persist::WriteStatus::RollbackFailed:
                case desknx::persist::WriteStatus::PublishCommitFailed:
                    std::snprintf(outcome.message,sizeof(outcome.message),
                                  "LAYOUT COMMIT FAILED; KEEP layout.bak");
                    break;
                default:
                    std::snprintf(outcome.message,sizeof(outcome.message),
                                  "LAYOUT SAVE FAILED");
                    break;
            }
        }
    }
    if(primaryOk) {
        // Full saves publish the layout and active marker as one validated
        // generation. Marker-only jobs still use the lightweight single-file path.
        if(!job->rewritePrimary)
            outcome.markerWritten=writeActiveWorkspaceSnapshot(*job);
        outcome.success=outcome.primaryWritten||outcome.markerWritten;
        if(outcome.success) {
            std::snprintf(outcome.message,sizeof(outcome.message),
                outcome.markerWritten ? "LAYOUT SAVED" :
                (outcome.primaryWritten ? "LAYOUT SAVED; WORKSPACE MARKER RETRY" :
                                           "WORKSPACE SAVE COMPLETE"));
        } else if(outcome.message[0]=='\0') {
            std::snprintf(outcome.message,sizeof(outcome.message),
                          "WORKSPACE SAVE FAILED");
        }
    }

    layoutSaveOutcome=outcome;
    SDL_AtomicSet(&layoutSaveDone,1);
    return 0;
}
} // namespace

bool startLayoutSaveSnapshot(bool markerOnly) {
    if(!sdMounted||layoutSaveBlocked||desks.empty()||deskIndex<0||
       deskIndex>=static_cast<int>(desks.size()))return false;
    if(layoutSaveThread||activeLayoutSaveJob)return false;

    auto job=std::make_unique<LayoutSaveJob>();
    if(!captureStorageGeneration(job->storageGeneration))return false;
    job->activeWorkspace=deskIndex;
    job->previousActiveMarker=persistedActiveWorkspaceMarker;
    job->previousMarkerKnown=activeWorkspaceMarkerKnown;
    job->persistedShapeHash=persistedLayoutShapeHash;
    job->persistedShapeKnown=persistedLayoutShapeKnown;
    job->primaryNeedsRewrite=layoutPrimaryNeedsRewrite;
    job->needsMigration=layoutNeedsMigration;
    job->markerOnly=markerOnly;
    if(markerOnly&&persistedLayoutShapeKnown) {
        const Workspace& active=desks[static_cast<std::size_t>(deskIndex)];
        // Only small metadata is copied for an ordinary workspace switch.
        job->shapeHash=persistedLayoutShapeHash;
        job->activeWorkspaceState=
            desknx::layout::serializeActiveWorkspaceState(
                deskIndex,desks.size(),persistedLayoutShapeHash,active.name);
        if(job->activeWorkspaceState.empty())return false;
    } else {
        // A marker cannot safely refer to an unknown persisted shape. Promote
        // this rare startup/recovery case to a normal checked full save.
        job->workspaceSnapshot=desks;
        job->markerOnly=false;
    }

    activeLayoutSaveJob=std::move(job);
    layoutSaveOutcome=LayoutSaveOutcome{};
    SDL_AtomicSet(&layoutSaveDone,0);
    layoutSaveThread=SDL_CreateThread(layoutSaveThreadMain,
        "DeskNX layout persistence",activeLayoutSaveJob.get());
    if(!layoutSaveThread) {
        activeLayoutSaveJob.reset();
        desknx::diag::Write("layout","async_save_thread_failed",
                            "fallback=retry_after_debounce");
        return false;
    }
    desknx::diag::Write("layout","async_save_started",
        "marker_only=%d workspaces=%zu",
        markerOnly?1:0,desks.size());
    return true;
}

bool enqueueLayoutSave(bool markerOnly) {
    if(!sdMounted) {
        setStatus("SAVE FAILED: SD CARD NOT MOUNTED",3000);
        return false;
    }
    if(layoutSaveBlocked) {
        setStatus("SAVE BLOCKED: PRESERVE LAYOUT BACKUP",3500);
        return false;
    }
    if(desks.empty()||deskIndex<0||deskIndex>=static_cast<int>(desks.size()))
        return false;

    // Every edit updates only a deadline and dirty-kind flag. Bursts of D-pad,
    // resize, drag and widget changes collapse into one immutable snapshot.
    layoutSaveScheduler.request(SDL_GetTicks(),markerOnly?550u:450u,markerOnly);
    return true;
}

void pumpAsyncLayoutSaver(bool waitForCompletion) {
    if(waitForCompletion)
        layoutSaveScheduler.forceDue(SDL_GetTicks());

    for(;;) {
        if(layoutSaveThread) {
            if(!waitForCompletion&&!SDL_AtomicGet(&layoutSaveDone))
                return;
            SDL_WaitThread(layoutSaveThread,nullptr);
            layoutSaveThread=nullptr;

            const LayoutSaveOutcome outcome=layoutSaveOutcome;
            const bool hadJob=static_cast<bool>(activeLayoutSaveJob);
            const bool markerOnly=hadJob&&activeLayoutSaveJob->markerOnly;
            const bool rewritePrimary=hadJob&&activeLayoutSaveJob->rewritePrimary;
            const std::string completedMarker=
                hadJob?activeLayoutSaveJob->activeWorkspaceState:std::string{};
            if(outcome.success) {
                if(outcome.primaryWritten) {
                    persistedLayoutShapeHash=outcome.shapeHash;
                    persistedLayoutShapeKnown=true;
                    layoutPrimaryNeedsRewrite=false;
                    layoutNeedsMigration=false;
                    layoutLoaded=true;
                }
                if(outcome.markerWritten) {
                    persistedActiveWorkspaceMarker=completedMarker;
                    activeWorkspaceMarkerKnown=true;
                } else {
                    activeWorkspaceMarkerPending=true;
                    activeWorkspaceMarkerDue=SDL_GetTicks()+2500;
                }
                if(outcome.markerWritten&&activeWorkspaceMarkerPending&&
                   !desks.empty()&&deskIndex>=0&&
                   deskIndex<static_cast<int>(desks.size())&&
                   desknx::layout::serializeActiveWorkspaceState(
                       deskIndex,desks.size(),persistedLayoutShapeHash,
                       desks[static_cast<std::size_t>(deskIndex)].name)==
                           completedMarker) {
                    activeWorkspaceMarkerPending=false;
                    activeWorkspaceMarkerDue=0;
                }
                if(outcome.message[0])setStatus(outcome.message,1800);
            } else {
                if(outcome.blocked)layoutSaveBlocked=true;
                if(!outcome.blocked&&
                   (markerOnly||rewritePrimary||
                    (outcome.primaryWritten&&!outcome.markerWritten))) {
                    activeWorkspaceMarkerPending=true;
                    activeWorkspaceMarkerDue=SDL_GetTicks()+2500;
                    layoutSaveScheduler.request(SDL_GetTicks(),2500u,
                                                markerOnly&&!rewritePrimary);
                }
                setStatus(outcome.message[0]?outcome.message:
                          "BACKGROUND SAVE FAILED",4000);
                desknx::diag::Write("layout","async_save_failed",
                    "marker_only=%d blocked=%d",
                    markerOnly?1:0,outcome.blocked?1:0);
            }
            desknx::diag::Write("layout","async_save_finished",
                "success=%d primary=%d marker=%d blocked=%d marker_only=%d",
                outcome.success?1:0,outcome.primaryWritten?1:0,
                outcome.markerWritten?1:0,outcome.blocked?1:0,
                markerOnly?1:0);
            activeLayoutSaveJob.reset();
        }

        if(!layoutSaveScheduler.pending())
            return;
        const Uint32 now=SDL_GetTicks();
        if(!waitForCompletion&&!layoutSaveScheduler.ready(now))
            return;

        const auto kind=layoutSaveScheduler.take();
        const bool markerOnly=kind==
            desknx::persistence::LayoutSaveKind::MarkerOnly;
        if(!startLayoutSaveSnapshot(markerOnly)) {
            layoutSaveScheduler.request(SDL_GetTicks(),2500u,markerOnly);
            setStatus("BACKGROUND SAVE RETRY QUEUED",1800);
            return;
        }
        if(!waitForCompletion)
            return;
        // In drain mode, wait for the worker, reap it, then also flush any
        // newer coalesced request that arrived before the drain began.
    }
}

void drainAsyncLayoutSaver() {
    layoutSaveScheduler.forceDue(SDL_GetTicks());
    while(layoutSaveThread||activeLayoutSaveJob||layoutSaveScheduler.pending()) {
        pumpAsyncLayoutSaver(true);
        if(!layoutSaveThread&&!activeLayoutSaveJob&&
           layoutSaveScheduler.pending()&&
           !layoutSaveScheduler.ready(SDL_GetTicks()))
            break; // worker creation failed; caller may use checked sync fallback
    }
}

bool loadLayoutFrom(const char* path) {
    const Uint64 started=SDL_GetTicks64();
    desknx::layout::LoadResult loaded{};
    std::string rawLayout;
    if(!desknx::workspace_storage::readLayoutFile(path,loaded,&rawLayout)) {
        desknx::diag::Write("layout","load_failed","path=%s reason=stat_read_or_parse",
            path?path:"null");
        return false;
    }
    const auto layoutSchema=desknx::migration::inspect(
        rawLayout,desknx::migration::WorkspaceSchema);
    std::string layoutMigrationPreview;
    const auto layoutMigrationPlan=desknx::migration::run(
        rawLayout,desknx::migration::WorkspaceSchema,
        desknx::migration::WorkspaceSteps,desknx::migration::WorkspaceStepCount,
        false,layoutMigrationPreview,desknx::migration::validateWorkspaceV4);
    desknx::diag::Write("migration","schema_inspected",
        "domain=workspace source_version=%u target_version=%u status=%u plan=%u",
        layoutSchema.sourceVersion,layoutSchema.targetVersion,
        static_cast<unsigned int>(layoutSchema.status),
        static_cast<unsigned int>(layoutMigrationPlan.status));
    if(layoutSchema.status==desknx::migration::InspectionStatus::NeedsMigration) {
        const std::string canonical=desknx::layout::serialize(
            loaded.workspaces,loaded.activeWorkspace);
        if(layoutMigrationPlan.status!=desknx::migration::RunStatus::AppliedInMemory ||
           canonical.empty() || canonical!=layoutMigrationPreview) {
            layoutSaveBlocked=true;
            desknx::diag::Write("migration","workspace_migration_blocked",
                "source_version=%u reason=canonical_output_mismatch",
                layoutSchema.sourceVersion);
        } else {
            desknx::diag::Write("migration","workspace_migration_validated",
                "source_version=%u target_version=%u bytes=%zu",
                layoutSchema.sourceVersion,layoutSchema.targetVersion,
                layoutMigrationPreview.size());
        }
    }
    struct stat layoutStat{};
    const size_t bytes=(path&&stat(path,&layoutStat)==0&&layoutStat.st_size>0)
        ?static_cast<size_t>(layoutStat.st_size):0u;
    desks=std::move(loaded.workspaces);
    deskIndex=loaded.activeWorkspace;
    layoutNeedsMigration=loaded.needsMigration;
    layoutRecoveredTiles=loaded.recoveredTiles;
    layoutDroppedTiles=loaded.droppedTiles;
    const std::string shape=desknx::layout::serialize(desks,0);
    persistedLayoutShapeKnown=!shape.empty();
    persistedLayoutShapeHash=persistedLayoutShapeKnown?
        desknx::model::stableHash(shape):0;
    // A backup restore or legacy format must be published back to layout.tsv,
    // even when the restored workspace contents themselves have not changed.
    layoutPrimaryNeedsRewrite=desknx::layout::shouldRewritePrimaryAfterLoad(
        std::string(path)==CFG_FILE,loaded);
    selectedX=selectedY=0;
    size_t tileCount=0;
    for(const auto& workspace:desks)tileCount+=workspace.tiles.size();
    desknx::diag::Write("layout","loaded",
        "path=%s bytes=%zu workspaces=%zu tiles=%zu active=%d migration=%d recovered=%zu dropped=%zu elapsed_ms=%llu",
        path,bytes,desks.size(),tileCount,deskIndex,
        layoutNeedsMigration?1:0,layoutRecoveredTiles,layoutDroppedTiles,
        static_cast<unsigned long long>(SDL_GetTicks64()-started));
    return true;
}
bool loadLayout() { return loadLayoutFrom(CFG_FILE); }
void defaultLayout() {
    const auto available=catalogueSnapshot();
    desks={{"Games",{}},{"Homebrew",{}},{"Widgets",{}}};int gi=0,hi=0;
    for(const auto& c:available) {
        if(c.kind==Kind::Game&&gi<12) {desks[0].tiles.push_back(Tile{c.kind,c.title,c.data,gi%COLS,gi/COLS,1,1,c.color});++gi;}
        if(c.kind==Kind::Nro&&hi<12) {desks[1].tiles.push_back(Tile{c.kind,c.title,c.data,hi%COLS,hi/COLS,1,1,c.color});++hi;}
    }
    desks[2].tiles={
        Tile{Kind::Clock,"Clock","",0,0,2,1,1},
        Tile{Kind::Battery,"Battery","",2,0,2,1,2},
        Tile{Kind::NetworkStatus,"Network status","",4,0,2,1,0},
        Tile{Kind::Recent,"Recent games","",0,1,2,1,6},
        Tile{Kind::Favorites,"Favorites","",2,1,2,1,8},
        Tile{Kind::GameLibrary,"Game library","",4,1,2,1,9},
        Tile{Kind::Storage,"SD storage","",0,2,2,1,3},
        Tile{Kind::System,"System monitor","",2,2,2,1,5},
        Tile{Kind::Calendar,"Calendar","",4,2,2,1,4}
    };
}
void refreshAtmosphereVersion() {
    if(atmosphereVersionAvailable)return;
    const Uint32 now=SDL_GetTicks();
    if(atmosphereVersionChecked&&
       static_cast<Sint32>(now-nextAtmosphereVersionRetryTick)<0)return;
    // Keep retries bounded and off the draw path. A transient SPL init failure
    // (for example during wake) must not permanently hide the version.
    atmosphereVersionChecked=true;
    nextAtmosphereVersionRetryTick=now+30000;

    const Result initRc=splInitialize();
    if(R_FAILED(initRc)) {
        desknx::diag::Write("system_info","atmosphere_unavailable",
            "spl_init_rc=0x%08X",static_cast<unsigned int>(initRc));
        return;
    }

    u64 packed=0;
    const Result versionRc=splGetConfig(static_cast<SplConfigItem>(65000),&packed);
    splExit();
    if(R_FAILED(versionRc)) {
        desknx::diag::Write("system_info","atmosphere_unavailable",
            "spl_config_rc=0x%08X",static_cast<unsigned int>(versionRc));
        return;
    }

    const auto decoded=desknx::widget_sensors::decodeAtmosphereConfig(packed);
    if(!decoded.available)return;
    char version[32]{};
    std::snprintf(version,sizeof(version),"%u.%u.%u",
        decoded.major,decoded.minor,decoded.patch);
    atmosphereVersion=version;
    atmosphereVersionAvailable=true;
    desknx::diag::Write("system_info","atmosphere_version",
        "version=%s raw=0x%016llX",atmosphereVersion.c_str(),
        static_cast<unsigned long long>(packed));
}

void refreshBattery() {
    gSystemTelemetry.requestDemand(SystemTelemetry::BatteryDemand);
}

int storageStatsThreadMain(void*) {
    Uint64 nextUpdate=0;
    while(!SDL_AtomicGet(&storageStatsStop)) {
        const Uint64 now=SDL_GetTicks64();
        if(now>=nextUpdate) {
            bool mounted=false;
            Uint64 mountBefore=0;
            if(storageCommitMutex && SDL_LockMutex(storageCommitMutex)==0) {
                mounted=sdMounted.load(std::memory_order_acquire) &&
                    gStorageControlPlane.mounted();
                mountBefore=gStorageControlPlane.mountGeneration();
                SDL_UnlockMutex(storageCommitMutex);
            }

            std::uint64_t total=0,free=0;
            bool probeSucceeded=false;
            unsigned failedProbes=0;
            if(mounted) {
                struct statvfs fs{};
                if(statvfs("sdmc:/",&fs)==0) {
                    const auto capacity=desknx::widgets::storage::calculateCapacity(
                        static_cast<std::uint64_t>(fs.f_blocks),
                        static_cast<std::uint64_t>(fs.f_bavail),
                        static_cast<std::uint64_t>(fs.f_frsize));
                    probeSucceeded=true;
                    if(capacity.available) {
                        total=capacity.totalBytes;
                        free=capacity.freeBytes;
                    }
                } else {
                    ++failedProbes;
                    // Retry once after a short delay to filter a transient fsdev error.
                    SDL_Delay(250);
                    struct statvfs retryFs{};
                    if(statvfs("sdmc:/",&retryFs)==0) {
                        const auto capacity=desknx::widgets::storage::calculateCapacity(
                            static_cast<std::uint64_t>(retryFs.f_blocks),
                            static_cast<std::uint64_t>(retryFs.f_bavail),
                            static_cast<std::uint64_t>(retryFs.f_frsize));
                        probeSucceeded=true;
                        if(capacity.available) {
                            total=capacity.totalBytes;
                            free=capacity.freeBytes;
                        }
                    } else {
                        ++failedProbes;
                    }
                }
            }

            Uint64 mountGeneration=mountBefore;
            bool stillMounted=false;
            bool storageLost=false;
            if(storageCommitMutex && SDL_LockMutex(storageCommitMutex)==0) {
                const bool sameGeneration=
                    mountBefore==gStorageControlPlane.mountGeneration();
                if(mounted && sameGeneration && gStorageControlPlane.mounted()) {
                    if(probeSucceeded) {
                        (void)gStorageControlPlane.observeMountProbe(true);
                    } else {
                        for(unsigned i=0;i<failedProbes;++i) {
                            if(gStorageControlPlane.observeMountProbe(false))
                                storageLost=true;
                        }
                    }
                }
                mountGeneration=gStorageControlPlane.mountGeneration();
                stillMounted=sdMounted.load(std::memory_order_acquire) &&
                    gStorageControlPlane.mounted();
                if(storageLost) {
                    sdMounted.store(false,std::memory_order_release);
                    stillMounted=false;
                }
                storageMountGenerationSnapshot.store(
                    mountGeneration,std::memory_order_release);
                SDL_UnlockMutex(storageCommitMutex);
            }

            if(storageLost) {
                desknx::diag::Write("storage","sd_unavailable",
                    "reason=two_consecutive_statvfs_failures generation=%llu recovery=restart_required",
                    static_cast<unsigned long long>(mountGeneration));
                // No auto-remount: not all SD-backed workers carry mount epochs yet.
                desknx::diag::MarkStorageUnavailable();
            }

            const bool available=mounted && probeSucceeded && stillMounted &&
                mountBefore==mountGeneration && total>0 && free<=total;
            if(!available) {
                total=0;
                free=0;
            }
            const Uint64 sampledAt=SDL_GetTicks64();
            if(storageStatsMutex)SDL_LockMutex(storageStatsMutex);
            backgroundSdTotalBytes=total;
            backgroundSdFreeBytes=free;
            backgroundStorageStatsAvailable=available;
            backgroundStorageUpdatedAt=sampledAt;
            backgroundStorageMountGeneration=mountGeneration;
            if(storageStatsMutex)SDL_UnlockMutex(storageStatsMutex);
            desknx::diag::Write("storage","stats_refresh",
                "available=%d total_bytes=%llu free_bytes=%llu mount_generation=%llu",
                available?1:0,static_cast<unsigned long long>(total),
                static_cast<unsigned long long>(free),
                static_cast<unsigned long long>(mountGeneration));
            nextUpdate=now+10000;
        }
        SDL_Delay(100);
    }
    return 0;
}

void refreshStorageStats() {
    // The UI copies a bounded worker snapshot even when no storage tile is
    // currently on the workspace (the diagnostics surface uses the same data).
    Uint64 updatedAt=0,mountGeneration=0;
    bool available=false;
    if(storageStatsMutex)SDL_LockMutex(storageStatsMutex);
    sdTotalBytes=backgroundSdTotalBytes;
    sdFreeBytes=backgroundSdFreeBytes;
    available=backgroundStorageStatsAvailable;
    updatedAt=backgroundStorageUpdatedAt;
    mountGeneration=backgroundStorageMountGeneration;
    if(storageStatsMutex)SDL_UnlockMutex(storageStatsMutex);

    const Uint64 now=SDL_GetTicks64();
    const Uint64 currentMountGeneration=storageMountGenerationSnapshot.load(std::memory_order_acquire);
    const bool sameMount=sdMounted.load(std::memory_order_acquire) &&
        mountGeneration==currentMountGeneration;
    storageStatsAvailable=available&&sameMount&&sdTotalBytes>0&&sdFreeBytes<=sdTotalBytes;
    storageStatsFresh=storageStatsAvailable&&
        desknx::widgets::storage::freshAt(updatedAt,now,30000);
}

void refreshDiagnosticsSnapshot(bool force=false) {
    const Uint32 now=SDL_GetTicks();
    const Uint32 interval=static_cast<Uint32>(configuredWidgetRefresh(Kind::Storage))*1000u;
    if(!force&&lastStorageUpdate!=0&&now-lastStorageUpdate<interval)return;
    lastStorageUpdate=now;

    refreshStorageStats();

    const auto items=catalogueSnapshot();
    installedGameCount=static_cast<size_t>(std::count_if(items.begin(),items.end(),
        [](const Candidate& item){return item.kind==Kind::Game;}));
    installedHomebrewCount=static_cast<size_t>(std::count_if(items.begin(),items.end(),
        [](const Candidate& item){return item.kind==Kind::Nro;}));

    // Process memory is sampled by the system telemetry worker.
    gSystemTelemetry.requestDiagnostics();
}
void refreshSystemMonitor() {
    gSystemTelemetry.requestDemand(SystemTelemetry::SystemDemand);
}

std::string initials(const std::string& name) {
    // UI-20: take initials from the raw UTF-8 string; ASCII letters pass
    // through, multibyte sequences contribute their lead byte which yields
    // '?' via fallbackAscii and is skipped as a word separator below.
    std::string s=fallbackAscii(name),out;bool begin=true;
    for(char c:s){if(c==' '||c=='-'||c=='_'||c=='.'){begin=true;continue;}if(begin){out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));begin=false;if(out.size()==2)break;}}
    return out.empty()?"APP":out;
}
SDL_Rect tileRect(const Tile&t) {
    const auto bounds=desknx::ui::HomeWorkspaceGridLayout::tile(t.x,t.y,t.w,t.h);
    return SDL_Rect{bounds.x,bounds.y,bounds.width,bounds.height};
}

void drawSystemIcon(desknx::ui::IconId icon,int x,int y,int size,Color c) {
    const int kind=static_cast<int>(icon);
    if(iconStyle==2) {
        roundRect(x-3,y-3,size+6,size+6,std::max(7,size/4),
                  Color{static_cast<Uint8>(c.r/5),static_cast<Uint8>(c.g/5),
                        static_cast<Uint8>(c.b/5),220});
        c=WHITE;
    } else if(iconStyle==1) {
        roundRect(x-3,y-3,size+6,size+6,std::max(7,size/4),
                  Color{static_cast<Uint8>(c.r/8),static_cast<Uint8>(c.g/8),
                        static_cast<Uint8>(c.b/8),54});
    }
    if(gVectorIconCache.draw(icon,x,y,size,SDL_Color{c.r,c.g,c.b,c.a}))return;
    // Geometric fallback is retained only for a broken/missing SVG asset.
    const int cx=x+size/2,cy=y+size/2;
    auto line=[&](int x1,int y1,int x2,int y2) {
        SDL_RenderDrawLine(renderer,x1,y1,x2,y2);
        if(iconStyle==1) SDL_RenderDrawLine(renderer,x1,y1+1,x2,y2+1);
    };
    auto circle=[&](int radius,bool filled) {
        for(int dy=-radius;dy<=radius;++dy) {
            const int dx=static_cast<int>(std::sqrt(std::max(0,radius*radius-dy*dy)));
            if(filled)line(cx-dx,cy+dy,cx+dx,cy+dy);
            else {line(cx-dx,cy+dy,cx-dx+2,cy+dy);line(cx+dx-2,cy+dy,cx+dx,cy+dy);}
        }
    };
    if(kind==0) { // Settings: gear and hub
        circle(size/3,false);circle(std::max(2,size/9),true);
        for(int a=0;a<8;++a) {
            const double angle=a*0.78539816339;
            const int x1=cx+static_cast<int>(std::cos(angle)*(size/3-1));
            const int y1=cy+static_cast<int>(std::sin(angle)*(size/3-1));
            const int x2=cx+static_cast<int>(std::cos(angle)*(size/2-2));
            const int y2=cy+static_cast<int>(std::sin(angle)*(size/2-2));
            line(x1,y1,x2,y2);
        }
    } else if(kind==1) { // Controller
        roundRect(x+3,y+size/3,size-6,size/2,8,Color{0,0,0,0});
        outline(x+3,y+size/3,size-6,size/2,c);
        line(x+size/4,y+size/2-4,x+size/4,y+size/2+5);
        line(x+size/4-5,y+size/2,x+size/4+5,y+size/2);
        circle(std::max(2,size/13),true);
        const int bx=x+size*3/4,by=y+size/2;
        color(c);SDL_Rect dot{bx-2,by-2,4,4};SDL_RenderFillRect(renderer,&dot);
        SDL_Rect dot2{bx+5,by-7,4,4};SDL_RenderFillRect(renderer,&dot2);
    } else if(kind==2) { // Album / photos
        outline(x+4,y+6,size-8,size-12,c);
        circle(std::max(2,size/14),true);
        line(x+8,y+size-10,x+size/3,y+size/2);
        line(x+size/3,y+size/2,x+size/2,y+size*2/3);
        line(x+size/2,y+size*2/3,x+size*3/4,y+size/3);
        line(x+size*3/4,y+size/3,x+size-8,y+size-10);
    } else if(kind==3) { // Power
        circle(size/3,false);
        line(cx, y+2, cx, cy+2);
        line(cx-size/5,y+size/4,cx-size/3,y+size/3);
        line(cx+size/5,y+size/4,cx+size/3,y+size/3);
    } else if(kind==4) { // Library
        for(int i=0;i<3;++i) {
            roundRect(x+5+i*(size-14)/3,y+6, std::max(5,(size-20)/3),size-12,3,c);
        }
    } else if(kind==5) { // Home / desktop
        line(x+4,cy,x+size/2,y+4);line(x+size/2,y+4,x+size-4,cy);
        outline(x+9,cy,size-18,size/2-5,c);
        outline(cx-5,cy+size/7,10,size/4,c);
    } else if(kind==6) { // Recent / history
        circle(size/3,false);line(cx,cy,cx,cy-size/5);line(cx,cy,cx+size/5,cy+size/8);
        line(x+3,y+size/4,x+3,y+size/2);line(x+3,y+size/4,x+size/5,y+size/4);
    } else if(kind==7) { // User profile
        circle(size/8,true);
        for(int dy=0;dy<size/3;++dy) {
            const int half=static_cast<int>(std::sqrt(std::max(0,(size/3)*(size/3)-dy*dy)));
            line(cx-half,cy+size/8+dy,cx+half,cy+size/8+dy);
        }
        line(cx-size/3,cy+size/3,cx-size/4,cy+size/2);
        line(cx+size/3,cy+size/3,cx+size/4,cy+size/2);
    } else if(kind==8) { // Tools / sliders
        for(int row=0;row<3;++row) {
            const int yy=y+size/4+row*(size/4);
            line(x+5,yy,x+size-5,yy);
            const int knobX=x+size*(row==0?1:row==1?2:3)/4;
            roundRect(knobX-3,yy-4,7,8,3,c);
        }
    }
}
[[maybe_unused]] void drawSystemIcon(int legacyKind,int x,int y,int size,Color c) {
    drawSystemIcon(desknx::ui::iconIdFromLegacyIndex(legacyKind),x,y,size,c);
}
void drawSelectionFrame(int x,int y,int w,int h,Color accent) {
    // Static frame alpha. The old 1Hz ping-pong pulse modulated the frame and
    // forced per-frame re-blending of overlapping text, which read as font
    // flicker on the Switch compositor. Focus easing (gTileFocusProgress) is
    // kept because it runs once per selection change and settles to a still
    // value, so steady state has zero animated pixels.
    const float focus=std::max(0.0f,std::min(1.0f,gTileFocusProgress));
    accent.a=static_cast<Uint8>(200.0f+55.0f*focus+0.5f);
    const int haloAlpha=static_cast<int>(accent.a/2);
    switch(selectionStyle) {
        case 1:
            rect(x,y,4,h,accent);
            outline(x,y,w,h,Color{accent.r,accent.g,accent.b,static_cast<Uint8>(haloAlpha)});
            break;
        case 2:
            outline(x-2,y-2,w+4,h+4,Color{accent.r,accent.g,accent.b,static_cast<Uint8>(haloAlpha)});
            outline(x,y,w,h,accent);
            break;
        case 3: {
            const int length=std::max(10,std::min(28,std::min(w,h)/4));
            const Color bright{accent.r,accent.g,accent.b,255};
            rect(x,y,length,3,bright);rect(x,y,3,length,bright);
            rect(x+w-length,y,length,3,bright);rect(x+w-3,y,3,length,bright);
            rect(x,y+h-3,length,3,bright);rect(x,y+h-length,3,length,bright);
            rect(x+w-length,y+h-3,length,3,bright);rect(x+w-3,y+h-length,3,length,bright);
            break;
        }
        default:
            outline(x,y,w,h,accent);
            outline(x+1,y+1,w-2,h-2,Color{255,255,255,90});
            break;
    }
}

void drawTileIcon(const Tile&t,int x,int y,int size,bool highPriority=false) {
    Color c=COLORS[static_cast<size_t>(t.color)%COLORS.size()];
    roundRect(x,y,size,size,std::max(8,size/5),Color{255,255,255,12});
    if(SDL_Texture* texture=gIconCache.get(
        t,desknx::artwork::tileRenderPriority(highPriority))) {
        int width=0,height=0;
        if(SDL_QueryTexture(texture,nullptr,nullptr,&width,&height)==0) {
            const int inset=std::max(3,size/24),inner=std::max(1,size-inset*2);
            const float factor=std::min(static_cast<float>(inner)/std::max(1,width),static_cast<float>(inner)/std::max(1,height));
            const int dw=std::max(1,static_cast<int>(width*factor)),dh=std::max(1,static_cast<int>(height*factor));
            SDL_Rect dst{x+(size-dw)/2,y+(size-dh)/2,dw,dh};SDL_RenderCopy(renderer,texture,nullptr,&dst);
            outline(x,y,size,size,Color{255,255,255,64});return;
        }
    }
    const auto tileStyle=gUiComponents.componentStyle(
        desknx::ui::ThemeComponentRole::Tile,false,false);
    if(tileStyle.bevel) {
        classicPanel(x,y,size,size,false,Color{192,192,192,255});
    } else {
        roundRect(x,y,size,size,std::max(8,size/5),c);
        roundRect(x+1,y+1,size-2,size-2,std::max(7,size/5-1),Color{255,255,255,18});
    }
    const auto& textToken=gUiComponents.themeTokens().textPrimary;
    const Color markColor{textToken.r,textToken.g,textToken.b,textToken.a};
    std::string mark=initials(t.title);int s=size>=70?3:2;int w=static_cast<int>(mark.size())*6*s-s;
    text(mark,x+(size-w)/2,y+(size-7*s)/2,s,markColor,x+size-2);
}
std::string utf8Prefix(const std::string& value,size_t maxChars) {
    size_t pos=0,count=0;
    while(pos<value.size()&&count<maxChars) {
        const unsigned char lead=static_cast<unsigned char>(value[pos]);
        size_t n=(lead<0x80)?1:((lead&0xE0)==0xC0)?2:((lead&0xF0)==0xE0)?3:((lead&0xF8)==0xF0)?4:1;
        if(pos+n>value.size())n=1;
        pos+=n;
        ++count;
    }
    return value.substr(0,pos);
}
size_t utf8Count(const std::string& value) {
    size_t count=0;
    for(size_t pos=0;pos<value.size();++count) {
        const unsigned char lead=static_cast<unsigned char>(value[pos]);
        size_t n=(lead<0x80)?1:((lead&0xE0)==0xC0)?2:((lead&0xF0)==0xE0)?3:((lead&0xF8)==0xF0)?4:1;
        pos+=(pos+n<=value.size())?n:1;
    }
    return count;
}
std::vector<std::string> wrapTileTitle(const std::string& title,size_t maxChars) {
    std::vector<std::string> words;
    for(size_t pos=0;pos<title.size();) {
        while(pos<title.size()&&std::isspace(static_cast<unsigned char>(title[pos])))++pos;
        if(pos>=title.size())break;
        size_t end=pos;
        while(end<title.size()&&!std::isspace(static_cast<unsigned char>(title[end]))) {
            const unsigned char lead=static_cast<unsigned char>(title[end]);
            size_t n=(lead<0x80)?1:((lead&0xE0)==0xC0)?2:((lead&0xF0)==0xE0)?3:((lead&0xF8)==0xF0)?4:1;
            end+=(end+n<=title.size())?n:1;
        }
        words.push_back(title.substr(pos,end-pos));
        pos=end;
    }
    std::vector<std::string> lines;
    std::string line;
    bool truncated=false;
    for(const auto& word:words) {
        const size_t wordChars=utf8Count(word);
        if(line.empty()) {
            if(wordChars<=maxChars)line=word;
            else {
                line=utf8Prefix(word,maxChars>3?maxChars-3:maxChars)+"...";
                lines.push_back(line);truncated=true;break;
            }
        } else if(utf8Count(line)+1+wordChars<=maxChars) {
            line+=" "+word;
        } else {
            lines.push_back(line);
            if(lines.size()>=2){truncated=true;break;}
            if(wordChars<=maxChars)line=word;
            else {
                line=utf8Prefix(word,maxChars>3?maxChars-3:maxChars)+"...";
                lines.push_back(line);truncated=true;break;
            }
        }
    }
    if(!line.empty()&&lines.size()<2)lines.push_back(line);
    if(truncated&&!lines.empty()) {
        std::string& last=lines.back();
        if(last.size()<3||last.substr(last.size()-3)!="...") {
            last=utf8Prefix(last,maxChars>3?maxChars-3:maxChars)+"...";
        }
    }
    if(lines.empty())lines.push_back(title.empty()?"APP":utf8Prefix(title,maxChars));
    return lines;
}
const std::vector<std::string>& cachedTileTitleLines(const std::string& title,size_t maxChars) {
    const std::string key=std::to_string(maxChars)+"\t"+title;
    auto found=tileTitleWrapCache.find(key);
    if(found!=tileTitleWrapCache.end())return found->second;
    if(tileTitleWrapCache.size()>=512)tileTitleWrapCache.clear();
    return tileTitleWrapCache.emplace(key,wrapTileTitle(title,maxChars)).first->second;
}
bool isBackendSuspendedTile(const Tile& tile) {
#ifdef DESKNX_SYSTEM_APPLET
    if(tile.kind!=Kind::Game||!g_backendAppSuspended||g_backendAppTitle==0||
       !desknx::model::isTitleId(tile.data))return false;
    char* end=nullptr;
    const auto id=std::strtoull(tile.data.c_str(),&end,16);
    return id==g_backendAppTitle&&end==tile.data.c_str()+tile.data.size();
#else
    (void)tile;
    return false;
#endif
}

void drawTileCover(const Tile& tile,const Workspace& workspace,
                   const SDL_Rect& bounds,Color cornerFill,bool selected) {
    const Color fallback=workspace.accentColor>=0
        ?COLORS[static_cast<size_t>(workspace.accentColor)%COLORS.size()]
        :COLORS[static_cast<size_t>(tile.color)%COLORS.size()];
    const SDL_Rect viewport{bounds.x+1,bounds.y+1,
        std::max(1,bounds.w-2),std::max(1,bounds.h-2)};

    SDL_Texture* texture=gIconCache.get(
        tile,desknx::artwork::tileRenderPriority(selected));
    const auto mode=static_cast<desknx::artwork::FitMode>(workspace.artworkMode);
    const auto tileStyle=gUiComponents.componentStyle(
        desknx::ui::ThemeComponentRole::Tile,false,false);
    const int tileRadius=tileStyle.radius;
    const bool artworkDrawn=texture&&gTileRenderer.artworkImage(
        texture,viewport,mode,
        SDL_Color{fallback.r,fallback.g,fallback.b,fallback.a},tileRadius);
    if(!artworkDrawn) {
        // Keep the Windows 98 fallback classic, but give SOCOMA the full-bleed
        // LiveArea-inspired treatment from the current SWIDESKNX reference:
        // theme-coloured gradient, restrained diagonal ribbons and a large
        // identity glyph instead of a small flat placeholder.
        const bool classic=gUiComponents.designSystem().classicChrome;
        if(!classic) {
            auto blend=[](Uint8 from,Uint8 to,int amount) {
                const int v=static_cast<int>(from)*(100-amount)+
                            static_cast<int>(to)*amount;
                return static_cast<Uint8>(std::max(0,std::min(255,(v+50)/100)));
            };
            const Color top{
                blend(fallback.r,255,14),blend(fallback.g,255,14),
                blend(fallback.b,255,14),255};
            const Color bottom{
                blend(fallback.r,0,68),blend(fallback.g,0,68),
                blend(fallback.b,0,68),255};
            if(!gTileRenderer.artworkGradient(viewport,
                SDL_Color{top.r,top.g,top.b,top.a},
                SDL_Color{bottom.r,bottom.g,bottom.b,bottom.a})) {
                roundRect(viewport.x,viewport.y,viewport.w,viewport.h,
                          tileRadius,fallback);
            }
            using RibbonLayout=desknx::ui::HomeArtworkFallbackLayout;
            for(int index=0;index<RibbonLayout::RibbonCount;++index) {
                const auto ribbon=RibbonLayout::ribbon(
                    viewport.w,viewport.h,tileRadius,index);
                if(!ribbon.valid())continue;
                (void)gTileRenderer.artworkRibbon(
                    viewport,ribbon.x1,ribbon.y1,ribbon.x2,ribbon.y2,
                    ribbon.thickness,
                    SDL_Color{255,255,255,static_cast<Uint8>(ribbon.alpha)});
            }
        } else {
            roundRect(viewport.x,viewport.y,viewport.w,viewport.h,
                      tileRadius,fallback);
        }
        const std::string mark=tile.kind==Kind::Nro?"NRO":initials(tile.title);
        const int scale=classic
            ?std::max(2,std::min(5,bounds.h/24))
            :std::max(3,std::min(6,std::min(viewport.w,viewport.h)/23));
        const int width=static_cast<int>(mark.size())*6*scale-scale;
        const int glyphY=classic
            ?bounds.y+(bounds.h-7*scale)/2
            :viewport.y+viewport.h*36/100-3*scale;
        text(mark,bounds.x+(bounds.w-width)/2,glyphY,scale,
             Color{255,255,255,255},bounds.x+bounds.w-8);
    }

    const auto titleMetrics=desknx::ui::TileRenderer::labelLayout(
        viewport.w,viewport.h,false,tileRadius);
    const auto& titleLines=cachedTileTitleLines(
        tile.title,static_cast<std::size_t>(titleMetrics.maxCharacters));
    const auto labelMetrics=desknx::ui::TileRenderer::labelLayout(
        viewport.w,viewport.h,titleLines.size()>1,tileRadius);
    const int stripHeight=labelMetrics.stripHeight;
    const int overlay=desknx::ui::clampTileLabelOpacity(workspace.labelOpacity);
    if(!gTileRenderer.labelScrim(viewport,titleLines.size()>1,overlay,tileRadius)&&overlay>0)
        rect(viewport.x,viewport.y+viewport.h-stripHeight,viewport.w,stripHeight,
             Color{5,9,16,static_cast<Uint8>(overlay)});
    const int titleCenter=bounds.x+bounds.w/2;
    if(titleLines.size()==1) {
        textCentered(titleLines[0],titleCenter,
            bounds.y+bounds.h-stripHeight+labelMetrics.firstLineOffset,
            2,Color{255,255,255,255},bounds.x+10,bounds.x+bounds.w-10);
    } else {
        textCentered(titleLines[0],titleCenter,
            bounds.y+bounds.h-stripHeight+labelMetrics.firstLineOffset,
            2,Color{255,255,255,255},bounds.x+10,bounds.x+bounds.w-10);
        textCentered(titleLines[1],titleCenter,
            bounds.y+bounds.h-stripHeight+labelMetrics.secondLineOffset,
            2,Color{255,255,255,255},bounds.x+10,bounds.x+bounds.w-10);
    }

    // A private mask texture preserves rounded corners for both cover and
    // contain images without changing the artwork's source crop.
    (void)gTileRenderer.maskRoundedCorners(viewport,tileRadius,
        SDL_Color{cornerFill.r,cornerFill.g,cornerFill.b,cornerFill.a});

    if(isBackendSuspendedTile(tile)) {
        const int badgeW=languageRussian?82:78;
        const int badgeX=viewport.x+viewport.w-badgeW-8;
        (void)gTileRenderer.badgeSurface(
            SDL_Rect{badgeX,viewport.y+8,badgeW,24},
            SDL_Color{86,58,22,238},SDL_Color{0,0,0,0},12);
        text(languageRussian?"ВОЗВРАТ":"RESUME",badgeX+8,viewport.y+16,1,
             Color{255,220,158,255},badgeX+badgeW-5);
    }
    // SWIDESKNX-inspired identity markers: Homebrew is explicit at a glance,
    // while saved games carry a small favourite marker on the opposite corner.
    // These are display-only overlays; launch and input ownership are untouched.
    using BadgeLayout=desknx::ui::HomeTileBadgeLayout;
    if(tile.kind==Kind::Nro) {
        const auto badge=BadgeLayout::homebrewBadge;
        const auto badgeChrome=gUiComponents.chromeStyle(
            desknx::ui::ThemeChromeRole::ToolsMenuCard,0,true);
        const SDL_Rect badgeBounds{viewport.x+badge.x,viewport.y+badge.y,
                                   badge.width,badge.height};
        if(!gUiComponents.chromeSurface(badgeBounds,badgeChrome,surfaceOpacity))
            (void)gTileRenderer.badgeSurface(
                badgeBounds,SDL_Color{badgeChrome.fill.r,badgeChrome.fill.g,
                                      badgeChrome.fill.b,badgeChrome.fill.a},
                SDL_Color{badgeChrome.edge.r,badgeChrome.edge.g,
                          badgeChrome.edge.b,badgeChrome.edge.a},
                badgeChrome.radius);
        text("HOMEBREW",badgeBounds.x+8,badgeBounds.y+7,1,
             Color{badgeChrome.primaryText.r,badgeChrome.primaryText.g,
                   badgeChrome.primaryText.b,badgeChrome.primaryText.a},
             badgeBounds.x+badgeBounds.w-5);
    } else if(tile.kind==Kind::Game&&isFavoriteTitleId(tile.data)) {
        const bool suspended=isBackendSuspendedTile(tile);
        const auto badge=suspended
            ?BadgeLayout::favoriteBadgeLeading()
            :BadgeLayout::favoriteBadge(viewport.w);
        if(badge.width>0) {
            const auto badgeChrome=gUiComponents.chromeStyle(
                desknx::ui::ThemeChromeRole::ToolsMenuIconBadge,0,false);
            const SDL_Rect badgeBounds{viewport.x+badge.x,viewport.y+badge.y,
                                       badge.width,badge.height};
            if(!gUiComponents.chromeSurface(badgeBounds,badgeChrome,surfaceOpacity))
                (void)gTileRenderer.badgeSurface(
                    badgeBounds,SDL_Color{badgeChrome.fill.r,badgeChrome.fill.g,
                                          badgeChrome.fill.b,badgeChrome.fill.a},
                    SDL_Color{badgeChrome.edge.r,badgeChrome.edge.g,
                              badgeChrome.edge.b,badgeChrome.edge.a},
                    badgeChrome.radius);
            drawSystemIcon(desknx::ui::IconId::StarFilled,
                badgeBounds.x+6,badgeBounds.y+6,16,Color{255,207,112,255});
        }
    }
}
void drawTile(const Tile&t,bool selected,const Workspace& workspace) {
    SDL_Rect r=tileRect(t);
    const Color accent=workspace.accentColor>=0
        ?COLORS[static_cast<size_t>(workspace.accentColor)%COLORS.size()]
        :COLORS[static_cast<size_t>(t.color)%COLORS.size()];
    const bool artworkTile=t.kind==Kind::Game||t.kind==Kind::Nro;
    const Color fill=artworkTile&&selected
        ?Color{29,48,73,255}:Color{22,29,42,255};
    const auto tileStyle=gUiComponents.componentStyle(
        desknx::ui::ThemeComponentRole::Tile,selected,selected);
    const auto widgetStyle=gUiComponents.componentStyle(
        desknx::ui::ThemeComponentRole::Widget,selected,selected);
    const auto& baseWidgetTokens=gUiComponents.themeTokens();
    const auto widgetChrome=gUiComponents.chromeStyle(
        desknx::ui::ThemeChromeRole::WidgetSurface,0,selected);
    const Color widgetFill=artworkTile?fill:Color{widgetChrome.fill.r,
        widgetChrome.fill.g,widgetChrome.fill.b,widgetChrome.fill.a};
    const auto& baseEdge=baseWidgetTokens.edge;
    const auto& tileIdleEdge=tileStyle.idleEdge.a>0?tileStyle.idleEdge:baseEdge;
    const auto& widgetIdleEdge=widgetStyle.idleEdge.a>0?widgetStyle.idleEdge:baseEdge;
    const auto& unselectedEdge=artworkTile?tileIdleEdge:widgetIdleEdge;
    const Color widgetEdge=selected
        ?Color{baseWidgetTokens.focus.r,baseWidgetTokens.focus.g,
              baseWidgetTokens.focus.b,baseWidgetTokens.focus.a}
        :Color{unselectedEdge.r,unselectedEdge.g,
              unselectedEdge.b,unselectedEdge.a};
    if(artworkTile) {
        const int tileRadius=tileStyle.radius;
        (void)gTileRenderer.artworkFrame(r,
            SDL_Color{widgetFill.r,widgetFill.g,widgetFill.b,widgetFill.a},
            SDL_Color{widgetEdge.r,widgetEdge.g,widgetEdge.b,widgetEdge.a},
            SDL_Color{accent.r,accent.g,accent.b,accent.a},
            tileStyle.focusGlow,surfaceOpacity,tileRadius);
    } else {
        const Color tintedWidgetFill=themeSurfaceTint(widgetFill);
        const Color tintedWidgetEdge=themeEdgeTint(widgetEdge);
        if(!gUiComponents.widgetSurface(r,
            SDL_Color{tintedWidgetFill.r,tintedWidgetFill.g,
                      tintedWidgetFill.b,tintedWidgetFill.a},
            SDL_Color{tintedWidgetEdge.r,tintedWidgetEdge.g,
                      tintedWidgetEdge.b,tintedWidgetEdge.a},
            SDL_Color{accent.r,accent.g,accent.b,accent.a},
            widgetStyle.focusGlow,surfaceOpacity)) {
            softCard(r.x,r.y,r.w,r.h,widgetFill,widgetEdge);
        }
    }

    if(artworkTile) {
        drawTileCover(t,workspace,r,fill,selected);
        if(selected)
            drawSelectionFrame(r.x,r.y,r.w,r.h,focusAccent());
    } else {
        const auto metrics=desknx::widget_layout::measure(
            r.x,r.y,r.w,r.h,t.w,t.h);
        const bool compact=metrics.compact();
        const bool banner=metrics.banner();
        const bool banner2=metrics.banner2();
        const bool banner3=metrics.banner3();
        const bool standard=metrics.standard();
        const bool dashboard=metrics.dashboard();
        const bool portrait=metrics.portrait();
        const bool wide=metrics.horizontal();
        const auto config=widgetConfig(t);
        const auto& widgetTokens=gUiComponents.themeTokens();
        const Color widgetPrimary{widgetTokens.textPrimary.r,widgetTokens.textPrimary.g,
            widgetTokens.textPrimary.b,widgetTokens.textPrimary.a};
        const Color widgetSecondary{widgetTokens.textSecondary.r,widgetTokens.textSecondary.g,
            widgetTokens.textSecondary.b,widgetTokens.textSecondary.a};
        const Color widgetAccent{widgetTokens.accent.r,widgetTokens.accent.g,
            widgetTokens.accent.b,widgetTokens.accent.a};
        const Color widgetSuccess{widgetTokens.success.r,widgetTokens.success.g,
            widgetTokens.success.b,widgetTokens.success.a};
        const Color widgetWarning{widgetTokens.warning.r,widgetTokens.warning.g,
            widgetTokens.warning.b,widgetTokens.warning.a};
        const Color widgetDanger{widgetTokens.danger.r,widgetTokens.danger.g,
            widgetTokens.danger.b,widgetTokens.danger.a};
        const Color widgetFocus{widgetTokens.focus.r,widgetTokens.focus.g,
            widgetTokens.focus.b,widgetTokens.focus.a};
        const Color widgetTrack{widgetTokens.surfaceInset.r,widgetTokens.surfaceInset.g,
            widgetTokens.surfaceInset.b,widgetTokens.surfaceInset.a};
        const bool dataA=desknx::widgets::enabled(config,0);
        const bool dataB=desknx::widgets::enabled(config,1);
        const int left=metrics.left,right=metrics.right,center=metrics.center;
        const int bodyTop=metrics.bodyTop,bottom=metrics.bodyBottom;
        const int innerWidth=std::max(1,right-left);
        auto label=[&](const std::string& value,int y) {
            textCentered(value,center,metrics.clampY(y,8),1,widgetSecondary,left,right);
        };
        auto widgetHeader=[&](desknx::ui::IconId icon,const std::string& title,int y) {
            const int headerY=metrics.clampY(y,18);
            drawSystemIcon(icon,left,headerY,18,accent);
            text(title,left+25,headerY+5,1,widgetSecondary,right);
            gUiComponents.widgetDivider(left,headerY+23,right-left,
                SDL_Color{accent.r,accent.g,accent.b,accent.a},surfaceOpacity);
        };
        auto widgetMetricSurface=[&](int x,int y,int width,int height,
                                      bool active=false) {
            const auto style=gUiComponents.chromeStyle(
                desknx::ui::ThemeChromeRole::WidgetMetricSurface,0,active);
            const SDL_Rect bounds{x,y,width,height};
            if(!gUiComponents.chromeSurface(bounds,style,surfaceOpacity))
                roundRect(x,y,width,height,style.radius,
                    Color{style.fill.r,style.fill.g,style.fill.b,style.fill.a});
            return style;
        };
        auto progress=[&](int y,int percent) {
            const int barWidth=std::max(12,right-left);
            const int bounded=std::max(0,std::min(100,percent));
            const int barY=metrics.clampY(y,8);
            roundRect(left,barY,barWidth,8,4,widgetTrack);
            roundRect(left,barY,std::max(2,barWidth*bounded/100),8,4,
                      bounded>=80?widgetDanger:widgetSuccess);
        };
        auto freeSpaceText=[&]() {
            char value[64]{};
            std::snprintf(value,sizeof(value),"%.1f GB",
                static_cast<double>(sdFreeBytes)/(1024.0*1024.0*1024.0));
            return std::string(value);
        };
        std::vector<HistoryEntry> recentGames;
        recentGames.reserve(recentLaunches.size());
        for(const auto& entry:recentLaunches)recentGames.push_back(entry);
        auto recentGameLine=[&](size_t index,int y,int iconSize) {
            if(index>=recentGames.size())return;
            const auto& entry=recentGames[index];
            Tile iconTile{entry.kind,entry.title,entry.data,0,0,1,1,static_cast<int>(index)};
            if(dataB)drawTileIcon(iconTile,left,y,iconSize);
            text(entry.title,left+(dataB?iconSize+8:0),y+(iconSize>28?6:4),1,widgetPrimary,right);
        };
        auto drawDate=[&](int y,int scale) {
            const std::string date=clockText(true);
            const std::string value=date.size()>6?date.substr(6):date;
            textCentered(value,center,metrics.clampY(y,7*scale),scale,widgetSecondary,left,right);
        };

        if(t.kind==Kind::Clock) {
            const std::time_t stamp=std::time(nullptr);
            std::tm current{};
            if(const std::tm* value=std::localtime(&stamp))current=*value;
            char timeValue[40]{},dateValue[40]{};
            const char* format=config.style==1?"%I:%M %p":(dataA?"%H:%M:%S":"%H:%M");
            if(!std::strftime(timeValue,sizeof(timeValue),format,&current))
                std::snprintf(timeValue,sizeof(timeValue),"--:--");
            std::strftime(dateValue,sizeof(dateValue),"%d.%m.%Y",&current);
            if(config.style==2&&!compact&&!wide) {
                const int radius=std::min(39,std::max(23,(wide?r.h:r.w)/3));
                const int cx=left+radius+4,cy=r.y+r.h/2;
                color(widgetSecondary);
                for(int tick=0;tick<60;++tick) {
                    const double angle=(static_cast<double>(tick)/60.0)*6.283185307179586-1.5707963267948966;
                    const int outer=radius-1,inner=radius-(tick%5==0?8:4);
                    SDL_RenderDrawLine(renderer,
                        cx+static_cast<int>(std::cos(angle)*inner),
                        cy+static_cast<int>(std::sin(angle)*inner),
                        cx+static_cast<int>(std::cos(angle)*outer),
                        cy+static_cast<int>(std::sin(angle)*outer));
                }
                auto hand=[&](double angle,int length,Color shade) {
                    color(shade);
                    SDL_RenderDrawLine(renderer,cx,cy,
                        cx+static_cast<int>(std::cos(angle)*length),
                        cy+static_cast<int>(std::sin(angle)*length));
                };
                const double minute=(current.tm_min+current.tm_sec/60.0)/60.0*6.283185307179586-1.5707963267948966;
                const double hour=((current.tm_hour%12)+current.tm_min/60.0)/12.0*6.283185307179586-1.5707963267948966;
                hand(hour,radius*5/10,widgetPrimary);
                hand(minute,radius*8/10,widgetAccent);
                roundRect(cx-3,cy-3,6,6,3,widgetPrimary);
                text(timeValue,cx+radius+12,r.y+29,config.style==2?2:3,widgetPrimary,right);
                if(dataB)label(dateValue,r.y+65);
                label("LOCAL TIME",r.y+r.h-18);
            } else {
                // The compact square always keeps the time as its primary
                // value, even when the analog presentation is selected.
                const int scale=compact?3:(wide?(banner2?3:4):(portrait?5:(standard?5:6)));
                const int timeY=compact?r.y+31:(wide?r.y+24:(portrait?r.y+62:r.y+48));
                text(timeValue,left,timeY,scale,widgetPrimary,right);
                if(dataB)label(dateValue,compact?r.y+70:(wide?r.y+78:(portrait?r.y+142:r.y+108)));
                if(banner3)label(languageRussian?"МЕСТНОЕ ВРЕМЯ":"LOCAL TIME",r.y+r.h-17);
                else label(config.style==1?"12-HOUR CLOCK":"24-HOUR CLOCK",r.y+r.h-18);
            }
        } else if(t.kind==Kind::Battery) {
            const bool powerConnected=batteryChargerType>=0&&
                batteryChargerType!=PsmChargerType_Unconnected;
            const std::string powerLabel=batteryChargerType<0?"POWER UNKNOWN":
                (powerConnected?"POWER CONNECTED":"ON BATTERY");
            const std::string batteryHeading=config.style==1?"CHARGE":
                (config.style==2?"BATTERY / POWER":"BATTERY");
            auto joyconLabel=[&](const JoyconBatteryState& joy,const char* side) {
                if(!joy.connected)return std::string(side)+"  --";
                std::string value=std::string(side)+"  "+
                    std::to_string(std::max(0,std::min(100,joy.level*25)))+"%";
                if(joy.charging)value+="  CHG";
                return value;
            };
            widgetHeader(desknx::ui::IconId::Battery,batteryHeading,r.y+9);
            const std::string joycons=joyconLabel(joyconLeft,"L")+"   "+
                joyconLabel(joyconRight,"R");
            if(compact) {
                text(battery>=0?std::to_string(battery)+"%":"N/A",
                     left,r.y+34,3,widgetPrimary,right);
                if(dataA)progress(r.y+82,battery);
                if(dataB)label(joycons,r.y+104);
            } else if(wide) {
                text(battery>=0?std::to_string(battery)+"%":"N/A",
                     left,r.y+33,3,widgetPrimary,right-70);
                if(dataA)progress(r.y+82,battery);
                drawSystemIcon(desknx::ui::IconId::Battery,r.x+r.w-62,r.y+28,38,
                    config.style==2?(powerConnected?widgetSuccess:widgetAccent):(battery>=20?widgetSuccess:widgetDanger));
                if(dataB)text(joycons,left,r.y+91,1,widgetPrimary,right);
                else text(powerLabel,left,r.y+91,1,powerConnected?widgetSuccess:widgetSecondary,right);
                if(banner3)label(powerLabel,r.y+112);
            } else if(dashboard) {
                const int mid=left+innerWidth*3/5;
                text(battery>=0?std::to_string(battery)+"%":"N/A",
                     left,r.y+43,6,widgetPrimary,mid-8);
                if(dataA)progress(r.y+142,battery);
                text(battery<0?"UNAVAILABLE":
                     battery>=80?"HIGH CHARGE":battery>=20?"NORMAL":"LOW BATTERY",
                     left,r.y+176,1,battery>=20?widgetSuccess:widgetDanger,mid-8);
                const int sideW=std::max(1,right-mid-8);
                const int sideH=64;
                (void)widgetMetricSurface(mid,r.y+38,sideW,sideH,joyconLeft.connected);
                (void)widgetMetricSurface(mid,r.y+112,sideW,sideH,joyconRight.connected);
                text(joyconLeft.connected?"JOY-CON L":"JOY-CON L",mid+8,r.y+47,1,widgetSecondary,right);
                text(joyconLeft.connected?
                    std::to_string(std::max(0,std::min(100,joyconLeft.level*25)))+"%":"N/A",
                    mid+8,r.y+70,2,widgetPrimary,right);
                text("JOY-CON R",mid+8,r.y+121,1,widgetSecondary,right);
                text(joyconRight.connected?
                    std::to_string(std::max(0,std::min(100,joyconRight.level*25)))+"%":"N/A",
                    mid+8,r.y+144,2,widgetPrimary,right);
                label(powerLabel,r.y+205);
            } else if(portrait) {
                text(battery>=0?std::to_string(battery)+"%":"N/A",
                     left,r.y+38,5,widgetPrimary,right);
                if(dataA)progress(r.y+112,battery);
                text(battery<0?"UNAVAILABLE":
                     battery>=80?"HIGH CHARGE":battery>=20?"NORMAL":"LOW BATTERY",
                     left,r.y+145,1,battery>=20?widgetSuccess:widgetDanger,right);
                if(dataB) {
                    label(powerLabel,r.y+190);
                    label(joycons,r.y+224);
                }
            } else {
                drawSystemIcon(desknx::ui::IconId::Battery,r.x+r.w-86,r.y+26,58,battery>=20?widgetSuccess:widgetDanger);
                text(battery>=0?std::to_string(battery)+"%":"N/A",
                     left,r.y+50,6,widgetPrimary,right-70);
                if(dataA)progress(r.y+145,battery);
                text(battery<0?"UNAVAILABLE":
                     battery>=80?"HIGH CHARGE":
                     battery>=20?"NORMAL":"LOW BATTERY",
                     left,r.y+172,2,battery>=20?widgetSuccess:widgetDanger,right);
                if(dataB) {
                    label(powerLabel,r.y+208);
                    label(joycons,r.y+230);
                }
            }
        } else if(t.kind==Kind::System) {
            const u32 firmware=hosversionGet();
            char firmwareText[48]{};
            std::snprintf(firmwareText,sizeof(firmwareText),"%u.%u.%u",
                HOSVER_MAJOR(firmware),HOSVER_MINOR(firmware),HOSVER_MICRO(firmware));
            char socText[32]{},pcbText[32]{},cpuText[32]{},gpuText[32]{};
            if(systemSocTemperatureAvailable)std::snprintf(socText,sizeof(socText),"%.1f C",systemSocTemperature);
            else std::snprintf(socText,sizeof(socText),"N/A");
            if(systemPcbTemperatureAvailable)std::snprintf(pcbText,sizeof(pcbText),"%.1f C",systemPcbTemperature);
            else std::snprintf(pcbText,sizeof(pcbText),"N/A");
            if(systemCpuClockAvailable)std::snprintf(cpuText,sizeof(cpuText),"%u MHz",systemCpuClockHz/1000000u);
            else std::snprintf(cpuText,sizeof(cpuText),"N/A");
            if(systemGpuClockAvailable)std::snprintf(gpuText,sizeof(gpuText),"%u MHz",systemGpuClockHz/1000000u);
            else std::snprintf(gpuText,sizeof(gpuText),"N/A");
            char atmosphereText[32]{};
            if(atmosphereVersionAvailable)
                std::snprintf(atmosphereText,sizeof(atmosphereText),"%s",
                    atmosphereVersion.c_str());
            else std::snprintf(atmosphereText,sizeof(atmosphereText),"N/A");
            const std::string systemHeading=config.style==1?"THERMAL MONITOR":
                (config.style==2?"CLOCK MONITOR":"SYSTEM MONITOR");
            widgetHeader(desknx::ui::IconId::Monitor,systemHeading,r.y+9);
            if(compact) {
                if(config.style==2&&dataB)
                    text(cpuText,left,r.y+38,2,widgetPrimary,right);
                else text(dataA?socText:"HOS "+std::string(firmwareText),left,r.y+38,2,widgetPrimary,right);
                if(dataB)label(atmosphereVersionAvailable
                    ?"AMS "+std::string(atmosphereText)
                    :"GPU "+std::string(gpuText),r.y+78);
                else if(dataA)label("PCB "+std::string(pcbText),r.y+78);
            } else if(wide) {
                if(config.style==2) {
                    if(dataB) {
                        text("CPU "+std::string(cpuText),left,r.y+35,2,widgetPrimary,right);
                        text("GPU "+std::string(gpuText),left+150,r.y+35,2,widgetAccent,right);
                    }
                    if(dataA)text("SOC "+std::string(socText)+"   PCB "+std::string(pcbText),left,r.y+72,1,widgetAccent,right);
                } else {
                    if(dataA)text("SOC "+std::string(socText),left,r.y+35,2,widgetPrimary,right);
                    if(dataA)text("PCB "+std::string(pcbText),left,r.y+65,1,widgetAccent,right);
                    if(dataB) {
                        text("CPU "+std::string(cpuText),left+150,r.y+35,1,widgetAccent,right);
                        text("GPU "+std::string(gpuText),left+150,r.y+65,1,widgetAccent,right);
                    }
                }
                if(!dataA&&!dataB)text("HOS "+std::string(firmwareText),left,r.y+43,2,widgetPrimary,right);
                if(banner3)label("HOS "+std::string(firmwareText)+"  /  AMS "+
                    std::string(atmosphereText),r.y+r.h-18);
            } else if(standard||dashboard||portrait) {
                // The larger dashboard carries both OS layers. Battery is
                // already a dedicated widget, so its slot is used for AMS.
                const char* names[]={"SOC TEMP","PCB TEMP","CPU CLOCK","GPU CLOCK","HOS VERSION","ATMOSPHERE"};
                const char* values[]={socText,pcbText,cpuText,gpuText,firmwareText,atmosphereText};
                const int count=standard?4:6;
                const int columns=metrics.gridColumns;
                const int rows=(count+columns-1)/columns;
                const int gap=7;
                const int cellW=std::max(1,(right-left-gap*(columns-1))/columns);
                const int cellH=std::max(34,(bottom-bodyTop-gap*(rows-1))/rows);
                for(int i=0;i<count;++i) {
                    const int col=i%columns,row=i/columns;
                    const int x=left+col*(cellW+gap);
                    const int y=bodyTop+row*(cellH+gap);
                    (void)widgetMetricSurface(x,y,cellW,cellH);
                    text(names[i],x+7,y+7,1,widgetSecondary,x+cellW-5);
                    text(values[i],x+7,y+cellH/2-1,1,
                         i<2?widgetPrimary:widgetAccent,x+cellW-5);
                }
            } else {
                if(config.style==2) {
                    if(dataB) {
                        text("CPU  "+std::string(cpuText),left,r.y+48,3,widgetPrimary,right);
                        text("GPU  "+std::string(gpuText),left,r.y+100,3,widgetAccent,right);
                    }
                    if(dataA)text("SOC "+std::string(socText)+"   PCB "+std::string(pcbText),
                        left,r.y+161,1,widgetSecondary,right);
                } else {
                    if(dataA) {
                        text("SOC",left,r.y+48,1,widgetSecondary,right);
                        text(socText,left,r.y+66,3,widgetPrimary,right);
                        text("PCB  "+std::string(pcbText),left,r.y+111,1,widgetSecondary,right);
                    }
                    if(dataB) {
                        text("CPU  "+std::string(cpuText),left,r.y+151,2,widgetAccent,right);
                        text("GPU  "+std::string(gpuText),left,r.y+184,2,widgetAccent,right);
                    }
                }
                if(!dataA&&!dataB)text("NATIVE LIBNX SERVICES",left,r.y+90,2,widgetSecondary,right);
            }
        } else if(t.kind==Kind::Recent) {
            const auto& entries=recentGames;
            widgetHeader(desknx::ui::IconId::Recent,"RECENT GAMES",r.y+9);
            if(compact) {
                if(entries.empty())text(languageRussian?"ПОКА НЕТ ИГР":"NO GAMES YET",left,r.y+50,1,widgetPrimary,right);
                else {
                    recentGameLine(0,r.y+42,26);
                    label(std::to_string(entries.size())+
                        (languageRussian?" НЕДАВНИХ":" RECENT"),r.y+r.h-18);
                }
            } else if(wide) {
                if(entries.empty())text(languageRussian?"ЗАПУСТИТЕ ИГРУ":"LAUNCH A GAME TO START",
                    left,r.y+48,1,widgetSecondary,right);
                else {
                    const int count=std::min<int>(
                        metrics.visibleItems(config.itemCount),
                        static_cast<int>(entries.size()));
                    const int gap=6;
                    const int cellWidth=std::max(1,(innerWidth-gap*(count-1))/count);
                    const int iconSize=banner2?26:30;
                    for(int i=0;i<count;++i) {
                        const int x=left+i*(cellWidth+gap);
                        const auto& entry=entries[static_cast<std::size_t>(i)];
                        Tile game{Kind::Game,entry.title,entry.data,0,0,1,1,i};
                        if(dataB)drawTileIcon(game,x+std::max(0,(cellWidth-iconSize)/2),
                                              r.y+29,iconSize);
                        text(entry.title,x+2,r.y+66,1,widgetPrimary,x+cellWidth-2);
                    }
                }
            } else {
                if(entries.empty())text(languageRussian?"НЕТ НЕДАВНИХ ИГР":"NO RECENT GAMES",
                    left,bodyTop+12,1,widgetPrimary,right);
                else {
                    const int count=std::min<int>(
                        metrics.visibleItems(config.itemCount),
                        static_cast<int>(entries.size()));
                    const int columns=metrics.gridColumns;
                    const int rows=(count+columns-1)/columns;
                    const int gap=6;
                    const int cellW=std::max(1,(right-left-gap*(columns-1))/columns);
                    const int cellH=std::max(30,(bottom-bodyTop-gap*(rows-1))/rows);
                    for(int i=0;i<count;++i) {
                        const int col=i%columns,row=i/columns;
                        const int x=left+col*(cellW+gap);
                        const int y=bodyTop+row*(cellH+gap);
                        (void)widgetMetricSurface(x,y,cellW,cellH);
                        const auto& entry=entries[static_cast<std::size_t>(i)];
                        Tile game{Kind::Game,entry.title,entry.data,0,0,1,1,i};
                        const int iconSize=std::min(30,std::max(20,cellH-18));
                        if(dataB)drawTileIcon(game,x+6,y+6,iconSize);
                        text(entry.title,x+(dataB?iconSize+12:7),y+cellH/2-3,
                             1,widgetPrimary,x+cellW-5);
                    }
                }
                label(languageRussian?"ИСТОРИЯ ЗАПУСКОВ":"LOCAL PLAY HISTORY",r.y+r.h-18);
            }
        } else if(t.kind==Kind::Storage) {
            const uint64_t used=sdTotalBytes>sdFreeBytes?sdTotalBytes-sdFreeBytes:0;
            const int percentUsed=storageStatsAvailable
                ?desknx::widgets::storage::percentUsed(sdTotalBytes,sdFreeBytes)
                :-1;
            const int percent=dataA&&percentUsed>=0?100-percentUsed:percentUsed;
            char usedText[48]{},totalText[48]{};
            std::snprintf(usedText,sizeof(usedText),"%.1f GB USED",
                static_cast<double>(used)/(1024.0*1024.0*1024.0));
            std::snprintf(totalText,sizeof(totalText),"%.1f GB TOTAL",
                static_cast<double>(sdTotalBytes)/(1024.0*1024.0*1024.0));
            const std::string mainValue=!storageStatsAvailable?"N/A":
                (config.style==2?freeSpaceText()+" / "+std::string(totalText):
                 (dataA?freeSpaceText()+" FREE":std::string(usedText)));
            widgetHeader(desknx::ui::IconId::Storage,
                storageStatsAvailable&&!storageStatsFresh
                    ?"SD STORAGE / STALE":"SD STORAGE",r.y+9);
            if(config.style==1&&storageStatsAvailable&&!compact) {
                text(std::to_string(percent)+"%",left,r.y+34,4,widgetPrimary,right);
                if(dataA)text(freeSpaceText()+" FREE",left,r.y+(wide?78:92),1,widgetSecondary,right);
                else text(usedText,left,r.y+(wide?78:92),1,widgetSecondary,right);
                if(dataB)progress(r.y+(wide?100:122),percent);
            } else if(compact) {
                text(mainValue,left,r.y+39,2,widgetPrimary,right);
                if(dataB)progress(r.y+82,percent);
            } else if(wide) {
                text(mainValue,left,r.y+34,banner2?2:3,widgetPrimary,right-100);
                if(dataB&&percent>=0)text(std::to_string(percent)+
                    (dataA?"% FREE":"% USED"),right-88,r.y+49,1,widgetSecondary,right);
                if(dataB)progress(r.y+83,percent);
                else if(dataA)label(totalText,r.y+83);
                if(banner3)label(std::string(usedText)+"  /  "+totalText,r.y+108);
            } else if(dashboard) {
                if(storageStatsAvailable) {
                    text(freeSpaceText()+" FREE",left,r.y+42,4,widgetPrimary,right);
                    if(dataB)progress(r.y+112,percent);
                    const int half=std::max(1,(right-left-8)/2);
                    (void)widgetMetricSurface(left,r.y+146,half,58);
                    (void)widgetMetricSurface(left+half+8,r.y+146,half,58);
                    text("USED",left+8,r.y+154,1,widgetSecondary,left+half-4);
                    text(usedText,left+8,r.y+179,1,widgetPrimary,left+half-4);
                    text("TOTAL",left+half+16,r.y+154,1,widgetSecondary,right);
                    text(totalText,left+half+16,r.y+179,1,widgetPrimary,right);
                } else text("SD CARD UNAVAILABLE",left,r.y+90,2,widgetDanger,right);
            } else if(portrait) {
                if(storageStatsAvailable) {
                    text(freeSpaceText(),left,r.y+48,5,widgetPrimary,right);
                    label(languageRussian?"СВОБОДНО":"FREE",r.y+112);
                    if(dataB)progress(r.y+148,percent);
                    text(usedText,left,r.y+183,2,widgetAccent,right);
                    text(totalText,left,r.y+222,2,widgetSecondary,right);
                } else text("SD CARD UNAVAILABLE",left,r.y+90,2,widgetDanger,right);
            } else {
                if(storageStatsAvailable) {
                    text(mainValue,left,r.y+50,4,widgetPrimary,right);
                    if(dataA)text(totalText,left,r.y+112,2,widgetSecondary,right);
                    if(dataB) {
                        progress(r.y+157,percent);
                        text(std::to_string(percent)+(dataA?"% FREE":"% USED"),
                             left,r.y+184,1,widgetAccent,right);
                    }
                } else text("SD CARD UNAVAILABLE",left,r.y+90,2,widgetDanger,right);
            }
            if(storageStatsAvailable&&!storageStatsFresh)
                label(languageRussian?"ДАННЫЕ УСТАРЕЛИ":"DATA MAY BE OUT OF DATE",
                      r.y+r.h-18);
        } else if(t.kind==Kind::Calendar) {
            std::time_t now=std::time(nullptr);
            std::tm current{};
            std::tm* nowTm=std::localtime(&now);
            if(nowTm)current=*nowTm;
            static const char* enMonths[]={"January","February","March","April","May","June",
                "July","August","September","October","November","December"};
            static const char* ruMonths[]={"ЯНВАРЬ","ФЕВРАЛЬ","МАРТ","АПРЕЛЬ","МАЙ","ИЮНЬ",
                "ИЮЛЬ","АВГУСТ","СЕНТЯБРЬ","ОКТЯБРЬ","НОЯБРЬ","ДЕКАБРЬ"};
            static const char* enWeek[]={"Mo","Tu","We","Th","Fr","Sa","Su"};
            static const char* ruWeek[]={"Пн","Вт","Ср","Чт","Пт","Сб","Вс"};
            const int month=std::max(0,std::min(11,current.tm_mon));
            const char* monthName=languageRussian?ruMonths[month]:enMonths[month];
            const std::string weekday=languageRussian?
                ruWeek[(current.tm_wday+6)%7]:enWeek[(current.tm_wday+6)%7];
            if(config.style==1) {
                label(languageRussian?"СЕГОДНЯ":"TODAY",r.y+13);
                const bool compactCalendar=wide||compact;
                text(std::to_string(current.tm_mday),left,r.y+(compactCalendar?22:30),
                     compactCalendar?4:5,widgetPrimary,right);
                text(std::string(monthName)+"  "+std::to_string(current.tm_year+1900),
                     left,r.y+(compactCalendar?68:100),compactCalendar?1:2,widgetAccent,right);
                if(dataA&&!compact)label(weekday,r.y+(wide?94:142));
                if(dataB&&!compact)label(clockText(),r.y+(wide?104:169));
                const std::string note=currentCalendarNote();
                if(dataB)label(note.empty()?
                    (languageRussian?"НАЖМИТЕ, ЧТОБЫ ДОБАВИТЬ ЗАМЕТКУ":"TAP TO ADD A NOTE"):
                    utf8Prefix(note,compactCalendar?28:56),
                    r.y+(compactCalendar?96:198));
            } else if(config.style==2) {
                label(languageRussian?"ПЛАН НА СЕГОДНЯ":"TODAY / AGENDA",r.y+14);
                const bool compactCalendar=wide||compact;
                text(weekday,left,r.y+(compactCalendar?34:40),compactCalendar?1:2,widgetAccent,right);
                text(std::to_string(current.tm_mday)+" "+monthName,left,
                    r.y+(compactCalendar?58:68),compactCalendar?1:2,widgetPrimary,right);
                if(dataA)text(std::to_string(current.tm_year+1900),left,
                    r.y+(compactCalendar?82:122),1,widgetSecondary,right);
                if(dataB)text(clockText(),left,r.y+(compactCalendar?96:158),
                    compactCalendar?1:2,widgetPrimary,right);
            } else if(compact) {
                textCentered(std::to_string(current.tm_mday),center,r.y+18,5,widgetPrimary,left,right);
                textCentered(monthName,center,r.y+78,1,widgetAccent,left,right);
            } else if(banner3) {
                label(languageRussian?"СЕГОДНЯ":"TODAY",r.y+13);
                text(std::to_string(current.tm_mday),left,r.y+33,5,widgetPrimary,left+86);
                text(std::string(monthName)+" "+std::to_string(current.tm_year+1900),
                     left+92,r.y+53,2,widgetAccent,left+innerWidth*2/3);
                text(weekday,left+innerWidth*2/3,r.y+41,2,widgetPrimary,right);
                if(dataB)text(clockText(),left+innerWidth*2/3,r.y+80,1,widgetSecondary,right);
                else drawSystemIcon(desknx::ui::IconId::Calendar,right-32,r.y+78,24,accent);
            } else if(banner2) {
                label(languageRussian?"СЕГОДНЯ":"TODAY",r.y+13);
                text(std::to_string(current.tm_mday)+" "+monthName+" "+std::to_string(current.tm_year+1900),
                     left,r.y+42,3,widgetPrimary,right);
                if(dataB)text(weekday,left,r.y+83,1,widgetAccent,right);
                drawSystemIcon(desknx::ui::IconId::Calendar,right-34,r.y+38,26,accent);
            } else {
                std::tm first=current;
                first.tm_mday=1;first.tm_hour=12;first.tm_min=0;first.tm_sec=0;
                (void)std::mktime(&first);
                std::tm lastDay=first;
                lastDay.tm_mon+=1;lastDay.tm_mday=0;
                (void)std::mktime(&lastDay);
                const int daysInMonth=lastDay.tm_mday;
                const int startColumn=(first.tm_wday+6)%7;
                label(monthName,metrics.headerY);
                text(std::to_string(current.tm_year+1900),right-42,
                     metrics.headerY,1,widgetSecondary,right);
                const int cellW=std::max(1,(right-left)/7);
                const int gridY=metrics.bodyTop;
                const int cellH=std::max(19,std::min(28,(r.h-(gridY-r.y)-40)/6));
                for(int col=0;col<7;++col)
                    text(languageRussian?ruWeek[col]:enWeek[col],
                         left+col*cellW+2,gridY,1,widgetAccent,right);
                for(int day=1;day<=daysInMonth;++day) {
                    const int index=startColumn+day-1;
                    const int col=index%7,row=index/7;
                    const int dx=left+col*cellW,dy=gridY+22+row*cellH;
                    const int safeY=metrics.clampY(dy,8);
                    if(day==current.tm_mday)
                        roundRect(dx,safeY-2,std::max(14,cellW-3),18,5,
                                  widgetAccent);
                    text(std::to_string(day),dx+3,safeY+2,1,
                         day==current.tm_mday?widgetFocus:widgetSecondary,right);
                }
                text(languageRussian?"ТЕКУЩАЯ ДАТА":"CURRENT DATE",
                     left,metrics.clampY(bottom-12,8),1,accent,right);
            }
        } else if(t.kind==Kind::Favorites || t.kind==Kind::GameLibrary) {
            const std::vector<Tile>& games=t.kind==Kind::Favorites
                ?widgetFavoritesCache
                :(dataA?widgetGameLibraryRecentCache:
                        widgetGameLibraryAlphabeticalCache);
            const bool favoritesWidget=t.kind==Kind::Favorites;
            widgetHeader(favoritesWidget?desknx::ui::IconId::Heart:desknx::ui::IconId::Library,
                favoritesWidget?"FAVORITES":"GAME LIBRARY",r.y+9);
            const bool showCover=favoritesWidget?dataA:dataB;
            if(games.empty()) {
                text(favoritesWidget
                    ?(languageRussian?"НЕТ ИЗБРАННЫХ ИГР":"NO FAVORITES SAVED")
                    :(languageRussian?"НЕТ УСТАНОВЛЕННЫХ ИГР":"NO INSTALLED GAMES"),
                     left,bodyTop+8,1,widgetSecondary,right);
            } else if(compact) {
                const Tile& game=games.front();
                if(showCover)drawTileIcon(game,left,bodyTop+2,27);
                text(game.title,left+(showCover?34:0),bodyTop+10,1,widgetPrimary,right);
                if(favoritesWidget&&dataB)
                    label(std::to_string(favoriteTitleIds.size())+
                        (languageRussian?" ИЗБРАНО":" SAVED"),r.y+r.h-18);
            } else if(wide) {
                const int count=std::min<int>(
                    metrics.visibleItems(config.itemCount),
                    static_cast<int>(games.size()));
                const int gap=6;
                const int cellW=std::max(1,(right-left-gap*(count-1))/count);
                const int iconSize=banner2?30:34;
                for(int i=0;i<count;++i) {
                    const int x=left+i*(cellW+gap);
                    const Tile& game=games[static_cast<std::size_t>(i)];
                    if(showCover)drawTileIcon(game,
                        x+std::max(0,(cellW-iconSize)/2),r.y+28,iconSize);
                    text(game.title,x+2,r.y+68,1,widgetPrimary,x+cellW-2);
                }
            } else {
                const int count=std::min<int>(
                    metrics.visibleItems(config.itemCount),
                    static_cast<int>(games.size()));
                const int columns=metrics.gridColumns;
                const int rows=(count+columns-1)/columns;
                const int gap=6;
                const int cellW=std::max(1,(right-left-gap*(columns-1))/columns);
                const int cellH=std::max(30,(bottom-bodyTop-gap*(rows-1))/rows);
                for(int i=0;i<count;++i) {
                    const int col=i%columns,row=i/columns;
                    const int x=left+col*(cellW+gap);
                    const int y=bodyTop+row*(cellH+gap);
                    (void)widgetMetricSurface(x,y,cellW,cellH);
                    const Tile& game=games[static_cast<std::size_t>(i)];
                    const int iconSize=std::min(30,std::max(18,cellH-14));
                    if(showCover)drawTileIcon(game,x+6,y+6,iconSize);
                    const int textX=x+(showCover?iconSize+12:7);
                    text(game.title,textX,y+cellH/2-3,1,widgetPrimary,x+cellW-5);
                }
            }
            if(!wide&&favoritesWidget&&dataB)
                label(std::to_string(favoriteTitleIds.size())+
                    (languageRussian?" СОХРАНЕНО":" SAVED"),r.y+r.h-18);
        } else if(t.kind==Kind::ControllerStatus) {
            // The controller list is copied from the shared HID telemetry
            // worker. This branch performs no HID service calls.
            auto controllerData=controllerStatusSnapshot;
            if(!gSystemTelemetryReady) {
                controllerData.loaded=true;
                controllerData.providerAvailable=false;
            }
            const auto view=desknx::widgets::controllers::evaluate(
                controllerData,SDL_GetTicks64());
            widgetHeader(desknx::ui::IconId::Gamepad,
                languageRussian?"КОНТРОЛЛЕРЫ":"CONTROLLERS",r.y+9);
            const char* statusLabel="UNKNOWN";
            Color statusColor=widgetSecondary;
            switch(view.state) {
                case desknx::widgets::controllers::State::Loading:
                    statusLabel=languageRussian?"ЗАГРУЗКА":"LOADING";
                    break;
                case desknx::widgets::controllers::State::Unavailable:
                    statusLabel="N/A";
                    break;
                case desknx::widgets::controllers::State::Unknown:
                    statusLabel=languageRussian?"НЕИЗВЕСТНО":"UNKNOWN";
                    break;
                case desknx::widgets::controllers::State::Stale:
                    statusLabel=languageRussian?"УСТАРЕЛО":"STALE";
                    break;
                case desknx::widgets::controllers::State::Handheld:
                    statusLabel=languageRussian?"ПОРТАТИВНЫЙ РЕЖИМ":"HANDHELD";
                    statusColor=widgetSuccess;
                    break;
                case desknx::widgets::controllers::State::Empty:
                    statusLabel=languageRussian?"НЕТ КОНТРОЛЛЕРОВ":"NO CONTROLLERS";
                    break;
                case desknx::widgets::controllers::State::Ready:
                    statusLabel=languageRussian?"ПОДКЛЮЧЕНО":"CONNECTED";
                    statusColor=widgetSuccess;
                    break;
            }
            const auto visibleCount=static_cast<int>(std::min<std::size_t>(
                view.count,controllerData.entries.size()));
            auto controllerDescription=[&](int index) {
                const auto& item=controllerData.entries[
                    static_cast<std::size_t>(index)];
                const std::string player=std::to_string(item.player);
                std::string name=desknx::widgets::controllers::typeName(
                    item.type,languageRussian);
                if(item.player!=0&&(dataA||config.style==1||config.style==2))
                    name="P"+player+"  "+name;

                auto chargePart=[](bool available,std::uint8_t level,bool charging,
                                   const char* side) {
                    if(!available)return std::string(side)+" N/A";
                    return std::string(side)+" "+std::to_string(level)+"/4"+
                        (charging?"+":"");
                };
                if(item.type==desknx::widgets::controllers::Type::JoyConPair||
                   item.type==desknx::widgets::controllers::Type::Handheld) {
                    if(item.leftBatteryAvailable||item.rightBatteryAvailable) {
                        name+="  "+chargePart(item.leftBatteryAvailable,
                            item.leftBatteryLevel,item.leftCharging,"L");
                        name+="  "+chargePart(item.rightBatteryAvailable,
                            item.rightBatteryLevel,item.rightCharging,"R");
                    } else if(config.style==2) {
                        name+="  BAT N/A";
                    }
                } else if(desknx::widgets::controllers::hasBattery(item.type)) {
                    name+=item.batteryAvailable
                        ?"  BAT "+std::to_string(item.batteryLevel)+"/4"+
                            (item.charging?"+":"")
                        :"  BAT N/A";
                }
                return name;
            };
            const bool handheldOnly=view.count==1&&
                controllerData.entries[0].player==0&&
                controllerData.entries[0].type==
                    desknx::widgets::controllers::Type::Handheld;
            const std::string countText=handheldOnly
                ?(languageRussian?"ПОРТАТИВНЫЙ РЕЖИМ":"HANDHELD MODE")
                :std::to_string(view.count)+
                    (languageRussian?" ПОДКЛ.":" CONNECTED");
            const bool handheldKnown=
                view.state==desknx::widgets::controllers::State::Ready||
                view.state==desknx::widgets::controllers::State::Handheld||
                view.state==desknx::widgets::controllers::State::Empty;
            const std::string handheldText=!handheldKnown
                ?"N/A"
                :(view.handheldControls
                    ?(languageRussian?"ПОРТАТИВНЫЙ РЕЖИМ":"HANDHELD MODE")
                    :(languageRussian?"НЕ АКТИВЕН":"NOT ACTIVE"));
            if(compact) {
                textCentered(view.state==desknx::widgets::controllers::State::Ready
                    ?(handheldOnly?(languageRussian?"HANDHELD":"HANDHELD"):
                        std::to_string(view.count)):statusLabel,center,
                    metrics.clampY(bodyTop+8,18),2,statusColor,left,right);
                label(handheldOnly
                    ?(languageRussian?"ВСТРОЕННЫЕ JOY-CON":"BUILT-IN JOY-CONS")
                    :(view.state==desknx::widgets::controllers::State::Ready
                        ?(languageRussian?"КОНТРОЛЛЕРОВ":"CONTROLLERS"):handheldText),
                    r.y+r.h-18);
            } else if(wide) {
                const std::string primary=view.state==desknx::widgets::controllers::State::Ready
                    ?countText:statusLabel;
                text(primary,left,r.y+35,2,statusColor,right);
                std::string details;
                const int detailCount=std::min(visibleCount,
                    metrics.visibleItems(config.itemCount));
                for(int i=0;i<detailCount;++i) {
                    if(!details.empty())details+="  /  ";
                    details+=controllerDescription(i);
                }
                if(details.empty())details=handheldText;
                text(details,left,r.y+72,1,widgetSecondary,right);
                if(banner3&&view.state==desknx::widgets::controllers::State::Stale)
                    label(languageRussian?"ДАННЫЕ УСТАРЕЛИ":"STALE DATA",r.y+r.h-18);
            } else {
                struct ControllerCell {
                    std::string name;
                    std::string value;
                    Color color;
                };
                ControllerCell cells[6]{};
                int count=0;
                if(dataB) {
                    cells[count++]={languageRussian?"РЕЖИМ":"MODE",handheldText,
                        view.handheldControls?widgetAccent:widgetSecondary};
                }
                const int maxCells=std::max(1,std::min(6,
                    metrics.visibleItems(config.itemCount)));
                for(int i=0;i<visibleCount&&count<maxCells;++i) {
                    const auto& item=controllerData.entries[
                        static_cast<std::size_t>(i)];
                    cells[count++]={item.player==0
                        ?(languageRussian?"ПОРТАТИВНЫЙ РЕЖИМ":"HANDHELD MODE")
                        :(languageRussian?"ИГРОК":"PLAYER"),
                        controllerDescription(i),widgetSuccess};
                }
                if(count==0) {
                    cells[count++]={languageRussian?"СОСТОЯНИЕ":"STATUS",
                        statusLabel,statusColor};

                }
                const int columns=metrics.gridColumns;
                const int rows=(count+columns-1)/columns;
                const int gap=6;
                const int cellW=std::max(1,(right-left-gap*(columns-1))/columns);
                const int cellH=std::max(32,(bottom-bodyTop-gap*(rows-1))/rows);
                for(int i=0;i<count;++i) {
                    const int col=i%columns,row=i/columns;
                    const int x=left+col*(cellW+gap);
                    const int y=bodyTop+row*(cellH+gap);
                    (void)widgetMetricSurface(x,y,cellW,cellH);
                    text(cells[i].name,x+7,y+6,1,widgetSecondary,x+cellW-5);
                    text(cells[i].value,x+7,y+cellH/2-1,1,cells[i].color,x+cellW-5);
                }
                if(view.state==desknx::widgets::controllers::State::Stale)
                    label(languageRussian?"ДАННЫЕ УСТАРЕЛИ":"STALE DATA",r.y+r.h-18);
            }
        } else if(t.kind==Kind::NetworkStatus) {
            // A NetworkStatus tile is a read-only projection of the shared
            // SystemTelemetry snapshot. No NIFM/SetSys calls happen here.
            desknx::widgets::network::Snapshot source{};
            source.loaded=quickSettingsSnapshotLoaded;
            source.providerAvailable=gSystemTelemetryReady;
            source.internetAvailable=quickInternetAvailable;
            source.internetConnected=quickInternetConnected;
            source.connectionState=quickInternetConnectionState;
            source.airplaneAvailable=quickAirplaneAvailable;
            source.airplaneMode=quickAirplaneMode;
            source.wifiAvailable=quickWifiAvailable;
            source.wifiEnabled=quickWifiEnabled;
            source.linkType=quickConnectionType==NifmInternetConnectionType_Ethernet
                ?desknx::widgets::network::LinkType::Ethernet
                :(quickConnectionType==NifmInternetConnectionType_WiFi
                    ?desknx::widgets::network::LinkType::WiFi
                    :desknx::widgets::network::LinkType::Unknown);
            source.wifiStrength=static_cast<std::uint8_t>(
                std::min<unsigned>(quickWifiStrength,3u));
            source.updatedAtMs=quickSettingsDataUpdatedAt;
            const Uint64 networkNow=SDL_GetTicks64();
            const auto view=desknx::widgets::network::evaluate(source,networkNow);

            std::string statusLong,statusShort;
            Color statusColor=widgetSecondary;
            switch(view.state) {
                case desknx::widgets::network::State::Loading:
                    statusLong=languageRussian?"ПОЛУЧЕНИЕ ДАННЫХ":"CHECKING NETWORK";
                    statusShort=languageRussian?"ЗАГРУЗКА":"LOADING";
                    break;
                case desknx::widgets::network::State::Unavailable:
                    statusLong=languageRussian?"СИСТЕМНАЯ СЛУЖБА НЕДОСТУПНА":
                        "TELEMETRY SERVICE UNAVAILABLE";
                    statusShort="N/A";
                    break;
                case desknx::widgets::network::State::Unknown:
                    statusLong=languageRussian?"СТАТУС НЕИЗВЕСТЕН":"NETWORK STATUS UNKNOWN";
                    statusShort="UNKNOWN";
                    break;
                case desknx::widgets::network::State::Stale:
                    statusLong=languageRussian?"ДАННЫЕ УСТАРЕЛИ":"NETWORK DATA STALE";
                    statusShort="STALE";
                    break;
                case desknx::widgets::network::State::AirplaneMode:
                    statusLong=languageRussian?"АВИАРЕЖИМ ВКЛЮЧЁН":"AIRPLANE MODE";
                    statusShort="AIRPLANE";
                    statusColor=widgetAccent;
                    break;
                case desknx::widgets::network::State::Checking:
                    statusLong=languageRussian?"ПРОВЕРКА СОЕДИНЕНИЯ":"CHECKING CONNECTION";
                    statusShort="CHECKING";
                    statusColor=widgetWarning;
                    break;
                case desknx::widgets::network::State::Connected:
                    statusLong=languageRussian?"ИНТЕРНЕТ ПОДКЛЮЧЁН":"INTERNET CONNECTED";
                    statusShort="ONLINE";
                    statusColor=widgetSuccess;
                    break;
                case desknx::widgets::network::State::NoInternet:
                    statusLong=languageRussian?"НЕТ ДОСТУПА К ИНТЕРНЕТУ":"NO INTERNET ACCESS";
                    statusShort="OFFLINE";
                    statusColor=widgetDanger;
                    break;
            }
            const std::string linkValue=!view.linkTypeAvailable
                ?"UNKNOWN"
                :(view.linkType==desknx::widgets::network::LinkType::Ethernet
                    ?"ETHERNET"
                    :(view.linkType==desknx::widgets::network::LinkType::WiFi
                        ?"WI-FI":"UNKNOWN"));
            const std::string wifiValue=!view.wifiAvailable
                ?"N/A":(view.wifiEnabled?"ON":"OFF");
            const std::string signalValue=!view.signalAvailable
                ?"N/A":std::to_string(view.wifiStrength)+"/3";
            const std::string airplaneValue=!view.airplaneAvailable
                ?"N/A":(view.airplaneMode?"ON":"OFF");
            const std::string ageValue=source.updatedAtMs!=0&&networkNow>=source.updatedAtMs
                ?std::to_string((networkNow-source.updatedAtMs)/1000u)+"s"
                :"N/A";
            widgetHeader(desknx::ui::IconId::Network,
                languageRussian?"СЕТЬ":"NETWORK STATUS",r.y+9);
            if(compact) {
                textCentered(statusShort,center,metrics.clampY(bodyTop+8,18),
                    2,statusColor,left,right);
                std::string detail=dataB?linkValue:
                    (dataA?signalValue:"NETWORK");
                if(dataA&&view.signalAvailable&&dataB)
                    detail+="  /  "+signalValue;
                label(detail,r.y+r.h-18);
            } else if(wide) {
                text(statusLong,left,r.y+35,2,statusColor,right);
                std::string detail=linkValue;
                if(dataA)detail+="  /  "+signalValue;
                if(banner3&&dataB)
                    detail+=std::string("  /  ")+(view.airplaneAvailable
                        ?(view.airplaneMode?"AIRPLANE ON":"AIRPLANE OFF")
                        :"AIRPLANE N/A");
                text(detail,left,r.y+72,1,widgetSecondary,right);
                if(!banner3&&view.state==desknx::widgets::network::State::Stale)
                    label(languageRussian?"ДАННЫЕ УСТАРЕЛИ":"STALE DATA",r.y+r.h-18);
            } else {
                struct NetworkCell {
                    const char* name;
                    std::string value;
                    Color color;
                };
                const NetworkCell cells[]={
                    {languageRussian?"ИНТЕРНЕТ":"INTERNET",statusShort,statusColor},
                    {languageRussian?"ТИП СЕТИ":"LINK TYPE",linkValue,widgetSecondary},
                    {"WI-FI",wifiValue,view.wifiAvailable
                        ?(view.wifiEnabled?widgetSuccess:widgetWarning):widgetSecondary},
                    {languageRussian?"СИГНАЛ":"SIGNAL",dataA?signalValue:"HIDDEN",
                        view.signalAvailable?widgetAccent:widgetSecondary},
                    {languageRussian?"АВИАРЕЖИМ":"AIRPLANE",dataB?airplaneValue:"HIDDEN",
                        view.airplaneAvailable
                            ?(view.airplaneMode?widgetAccent:widgetSuccess):widgetSecondary},
                    {languageRussian?"ОБНОВЛЕНО":"UPDATED",ageValue,widgetSecondary}
                };
                const int count=metrics.visibleItems(config.itemCount);
                const int columns=metrics.gridColumns;
                const int rows=(count+columns-1)/columns;
                const int gap=6;
                const int cellW=std::max(1,(right-left-gap*(columns-1))/columns);
                const int cellH=std::max(32,(bottom-bodyTop-gap*(rows-1))/rows);
                for(int i=0;i<count;++i) {
                    const int col=i%columns,row=i/columns;
                    const int x=left+col*(cellW+gap);
                    const int y=bodyTop+row*(cellH+gap);
                    const auto& cell=cells[i];
                    (void)widgetMetricSurface(x,y,cellW,cellH);
                    text(cell.name,x+7,y+6,1,widgetSecondary,x+cellW-5);
                    text(cell.value,x+7,y+cellH/2-1,1,cell.color,x+cellW-5);
                }
            }
} else if(t.kind==Kind::QuickSettings) {
            // Data is requested by the frame-level demand/pump path, never by
            // an individual widget draw branch.
            label(languageRussian?"БЫСТРЫЕ НАСТРОЙКИ":"QUICK SETTINGS",metrics.headerY);
            const std::string brightnessValue=!quickSettingsSnapshotLoaded
                ?(languageRussian?"ЗАГРУЗКА...":"LOADING...")
                :(quickBrightnessAvailable
                    ?std::to_string(static_cast<int>(std::lround(
                        std::max(0.0f,std::min(1.0f,quickBrightness))*100.0f)))+"%"
                    :"N/A");
            const std::string networkValue=
                quickInternetConnectionState==desknx::widgets::network::ConnectionState::Connected
                    ?(languageRussian?"ОНЛАЙН":"ONLINE")
                :quickInternetConnectionState==desknx::widgets::network::ConnectionState::Checking
                    ?(languageRussian?"ПРОВЕРКА":"CHECKING")
                :quickInternetConnectionState==desknx::widgets::network::ConnectionState::Disconnected
                    ?(languageRussian?"НЕТ ИНТЕРНЕТА":"NO INTERNET")
                :quickAirplaneMode
                    ?(languageRussian?"АВИАРЕЖИМ":"AIRPLANE")
                :quickWifiAvailable&&!quickWifiEnabled
                    ?(languageRussian?"WI-FI ВЫКЛЮЧЕН":"WI-FI DISABLED")
                    :(languageRussian?"СТАТУС НЕИЗВЕСТЕН":"STATUS UNKNOWN");
            struct QuickCell {
                std::string name;
                std::string value;
                bool available;
                bool active;
            };
            const QuickCell cells[]={
                {languageRussian?"ЗВУК":"SOUND",quickSoundAvailable?(quickSoundMuted?(languageRussian?"ВЫКЛ.":"MUTED"):(languageRussian?"ВКЛ.":"ON")):(languageRussian?"Н/Д":"N/A"),
                    quickSoundAvailable,quickSoundAvailable&&!quickSoundMuted},
                {languageRussian?"АВИАРЕЖИМ":"AIRPLANE",quickAirplaneAvailable?(quickAirplaneMode?(languageRussian?"ВКЛ.":"ON"):(languageRussian?"ВЫКЛ.":"OFF")):(languageRussian?"Н/Д":"N/A"),
                    quickAirplaneAvailable,quickAirplaneMode},
                {"WI-FI",quickWifiAvailable?(quickWifiEnabled&&!quickAirplaneMode?(languageRussian?"ВКЛ.":"ON"):(languageRussian?"ВЫКЛ.":"OFF")):(languageRussian?"Н/Д":"N/A"),
                    quickWifiAvailable,quickWifiEnabled&&!quickAirplaneMode},
                {"BLUETOOTH",quickBluetoothAvailable?(quickBluetoothEnabled?(languageRussian?"ВКЛ.":"ON"):(languageRussian?"ВЫКЛ.":"OFF")):(languageRussian?"Н/Д":"N/A"),
                    quickBluetoothAvailable,quickBluetoothEnabled},
                {languageRussian?"ЯРКОСТЬ":"BRIGHTNESS",brightnessValue,quickBrightnessAvailable,
                    quickBrightnessAvailable&&quickBrightness>=0.5f},
                {languageRussian?"СЕТЬ":"NETWORK",networkValue,quickAirplaneAvailable||quickWifiAvailable,
                    quickInternetConnected}
            };
            if(compact) {
                // 1x1 is a status summary, not an empty miniature settings
                // panel: the two most useful states remain readable.
                for(int i=0;i<2;++i) {
                    const QuickCell& cell=cells[i==0?2:0]; // Wi-Fi first, then sound
                    const int y=bodyTop+5+i*29;
                    const Color stateColor=!cell.available?widgetSecondary:
                        (cell.active?widgetSuccess:widgetWarning);
                    (void)widgetMetricSurface(left,y,std::max(1,innerWidth),23,cell.available&&cell.active);
                    text(cell.name,left+7,y+7,1,widgetSecondary,right);
                    text(cell.value,right-55,y+7,1,stateColor,right);
                }
            } else {
                const int count=metrics.visibleItems(config.itemCount);
                const int columns=metrics.gridColumns;
                const int rows=(count+columns-1)/columns;
                const int gap=6;
                const int availableHeight=std::max(rows*24,
                    bottom-bodyTop-gap*(rows-1));
                const int cellH=std::max(24,availableHeight/std::max(1,rows));
                const int cellW=std::max(1,(right-left-gap*(columns-1))/columns);
                for(int i=0;i<count;++i) {
                    const int col=i%columns,row=i/columns;
                    const int x=left+col*(cellW+gap),y=bodyTop+row*(cellH+gap);
                    const QuickCell& cell=cells[i];
                    const Color stateColor=!cell.available?widgetSecondary:
                        (cell.active?widgetSuccess:widgetWarning);
                    (void)widgetMetricSurface(x,y,cellW,cellH,cell.available&&cell.active);
                    roundRect(x+7,y+7,4,std::max(10,cellH-14),2,stateColor);
                    text(cell.name,x+15,y+5,1,widgetSecondary,x+cellW-5);
                    text(cell.value,x+15,y+cellH/2,1,stateColor,x+cellW-5);
                }
            }
        } else if(t.kind==Kind::Unsupported) {
            roundRect(r.x+3,r.y+3,std::max(1,r.w-6),std::max(1,r.h-6),14,
                      Color{39,46,58,255});
            textCentered("UNSUPPORTED ITEM",center,metrics.clampY(r.y+18,14),
                         2,WHITE,left,right);
            textCentered(t.unknownTypeCode.empty()?"?":t.unknownTypeCode,
                         center,metrics.clampY(r.y+52,14),2,MUTED,left,right);
        }
    }
}
int visibleStart() {
    return desknx::ui::WorkspaceDockLayout::visibleStart(
        deskIndex,static_cast<int>(desks.size()),touchDragging?touchDragTabStart:-1);
}
bool isWidgetKind(Kind kind);
Tile* selectedWidgetTile();
std::string widgetEditorStyleLabel(Kind kind,int style);
std::string widgetEditorDataLabel(unsigned bit);

bool currentWorkspaceIsEmpty() {
    return !desks.empty()&&deskIndex>=0&&deskIndex<static_cast<int>(desks.size())&&
        desks[static_cast<size_t>(deskIndex)].tiles.empty();
}

void cancelStaleModalTouchCaptures() {
    using desknx::ui::SurfaceId;
    using desknx::input::shouldCancelTouchCapture;

    // Library and Settings captures may survive a surface transition if the
    // initiating pointer never sends FINGERUP (for example after an applet or
    // asynchronous surface change). Cancel them as soon as they lose ownership.
    if(shouldCancelTouchCapture(catalogueTouchActive,
                               gSurfaceManager.isTop(SurfaceId::Library))) {
        catalogueTouchActive=false;
        catalogueTouchMoved=false;
        catalogueTouchFingerId=0;
        catalogueTouchStartY=0;
        catalogueTouchRow=0;
        lastCatalogueTap=-1;
    }
    if(shouldCancelTouchCapture(settingsTouchTracking,
                               gSurfaceManager.isTop(SurfaceId::LauncherSettings))) {
        settingsTouchTracking=false;
        settingsTouchMoved=false;
        settingsTouchFingerId=0;
        settingsTouchStartX=settingsTouchStartY=settingsTouchStartLocal=0;
        settingsTouchSetting=-1;
        settingsTouchMode=SettingsTouchMode::None;
    }

    // Modal lists share one capture variable, so resolve its actual owner from
    // the mode instead of assuming that any visible parent may retain the
    // pointer. This also handles a child modal appearing above a list.
    SurfaceId modalOwner=SurfaceId::EmptyDesktop;
    switch(modalListTouchMode) {
        case ModalListTouchMode::Recent: modalOwner=SurfaceId::RecentGames;break;
        case ModalListTouchMode::Favorites:
        case ModalListTouchMode::RemoveFavorite: modalOwner=SurfaceId::Favorites;break;
        case ModalListTouchMode::WorkspacePicker: modalOwner=SurfaceId::WorkspacePicker;break;
        case ModalListTouchMode::MediaPicker: modalOwner=SurfaceId::MediaPicker;break;
        case ModalListTouchMode::None: break;
    }
    if(modalListTouchTracking&&
       (modalOwner==SurfaceId::EmptyDesktop||!gSurfaceManager.isTop(modalOwner))) {
        modalListTouchTracking=false;
        modalListTouchMoved=false;
        modalListTouchFingerId=0;
        modalListTouchStartX=modalListTouchStartY=modalListTouchStartIndex=0;
        modalListTouchMode=ModalListTouchMode::None;
    }

    // Do not keep an artwork-picker pointer capture after its modal loses
    // input ownership because of an async completion or parent transition.
    if(shouldCancelTouchCapture(steamGridDbTouchTracking,
                               gSurfaceManager.isTop(SurfaceId::SteamGridDb))) {
        steamGridDbTouchTracking=false;
        steamGridDbTouchDragged=false;
        steamGridDbTouchFingerId=0;
        steamGridDbTouchStartX=steamGridDbTouchStartY=0;
    }
}

void refreshSurfaceManager() {
    using desknx::ui::SurfaceId;
    gSurfaceManager.beginFrame();
    if(currentWorkspaceIsEmpty())
        (void)gSurfaceManager.push(SurfaceId::EmptyDesktop,false,false,0);

    // Keep this order identical to drawScreen(): surfaces are registered
    // back-to-front, so the last drawn modal also owns controller/touch input.
    if(listOpen)(void)gSurfaceManager.push(SurfaceId::Library,true,true,174);
    if(workspaceMenu)(void)gSurfaceManager.push(SurfaceId::WorkspaceMenu,true,true,174);
    if(workspaceSettingsMenu)(void)gSurfaceManager.push(SurfaceId::WorkspaceSettings,true,true,174);
    if(workspaceAppearanceResetPrompt)
        (void)gSurfaceManager.push(SurfaceId::ResetWorkspaceAppearanceConfirmation,true,true,190);
    if(workspacePicker)(void)gSurfaceManager.push(SurfaceId::WorkspacePicker,true,true,174);
    if(deletePrompt)(void)gSurfaceManager.push(SurfaceId::DeleteConfirmation,true,true,174);
    if(recentOpen)(void)gSurfaceManager.push(SurfaceId::RecentGames,true,true,174);
    if(favoritesOpen)(void)gSurfaceManager.push(SurfaceId::Favorites,true,true,174);
    if(widgetEditorOpen)(void)gSurfaceManager.push(SurfaceId::WidgetEditor,true,true,174);
    if(systemMenu)(void)gSurfaceManager.push(SurfaceId::SystemMenu,true,true,174);
    if(appSettingsMenu)(void)gSurfaceManager.push(SurfaceId::LauncherSettings,true,true,174);
    if(diagnosticsOpen)(void)gSurfaceManager.push(SurfaceId::Diagnostics,true,true,174);
    if(mediaPickerOpen)(void)gSurfaceManager.push(SurfaceId::MediaPicker,true,true,174);
    if(powerMenu)(void)gSurfaceManager.push(SurfaceId::PowerMenu,true,true,174);
    if(userPickerOpen)(void)gSurfaceManager.push(SurfaceId::UserPicker,true,true,174);
    if(steamGridDbPickerOpen)(void)gSurfaceManager.push(SurfaceId::SteamGridDb,true,true,174);
    if(quickSettingsOpen)(void)gSurfaceManager.push(SurfaceId::QuickSettings,true,true,174);
    if(resetAppearancePrompt)
        (void)gSurfaceManager.push(SurfaceId::ResetAppearanceConfirmation,true,true,190);
}

void diagnoseAndRestoreRendererFrameState(const char* phase) {
    if (!renderer) return;
    SDL_BlendMode drawBlend = SDL_BLENDMODE_NONE;
    const int blendQuery = SDL_GetRenderDrawBlendMode(renderer, &drawBlend);
    const auto violations = desknx::ui::RendererStateViolations({
        SDL_GetRenderTarget(renderer) != nullptr,
        SDL_RenderIsClipEnabled(renderer) == SDL_TRUE,
        blendQuery == 0 ? static_cast<int>(drawBlend) : -1
    }, static_cast<int>(SDL_BLENDMODE_BLEND));
    if (violations != desknx::ui::RendererStateNone) {
        SDL_Rect clip{};
        if (SDL_RenderIsClipEnabled(renderer) == SDL_TRUE)
            SDL_RenderGetClipRect(renderer, &clip);
        desknx::diag::Write("render", "renderer_state_recovered",
            "phase=%s violations=0x%02X clip=%d,%d,%d,%d blend_query=%d",
            phase ? phase : "unknown", static_cast<unsigned int>(violations),
            clip.x, clip.y, clip.w, clip.h, blendQuery);
    }
    const auto recovery = desknx::ui::RestoreRendererFrameBaseline(renderer);
    if (!recovery.recovered()) {
        desknx::diag::Write("render", "renderer_state_recovery_failed",
            "phase=%s target_rc=%d clip_rc=%d blend_rc=%d",
            phase ? phase : "unknown", recovery.renderTargetResult,
            recovery.clipResult, recovery.blendResult);
    }
}

void drawScreen() {
    using desknx::ui::SurfaceId;
    const Uint32 motionNow=SDL_GetTicks();
    if(deskIndex!=gMotionWorkspace||selectedX!=gMotionSelectedX||selectedY!=gMotionSelectedY) {
        gMotionWorkspace=deskIndex;
        gMotionSelectedX=selectedX;
        gMotionSelectedY=selectedY;
        gTileFocusTransition=gMotionController.begin(
            0.0f,1.0f,motionNow,160,desknx::ui::MotionCurve::EaseOutCubic);
    }
    gTileFocusProgress=gMotionController.sample(gTileFocusTransition,motionNow);
    diagnoseAndRestoreRendererFrameState("frame_begin");
    gVisualEngine.beginFrame();
    gUiComponents.setThemeModule(desknx::ui::ThemeRegistry::fromLegacyIndex(themeIndex),
        desknx::ui::ColorToken{BLUE.r,BLUE.g,BLUE.b,BLUE.a});
    const std::uint32_t screenState=
        (static_cast<std::uint32_t>(std::max(0,deskIndex))&0x0Fu) |
        (listOpen?1u<<4:0u) | (recentOpen?1u<<5:0u) |
        (systemMenu?1u<<6:0u) | (appSettingsMenu?1u<<7:0u) |
        (workspaceMenu?1u<<8:0u) | (workspaceSettingsMenu?1u<<9:0u) |
        (workspacePicker?1u<<10:0u) | (mediaPickerOpen?1u<<11:0u) |
        (powerMenu?1u<<12:0u) | (userPickerOpen?1u<<13:0u) |
        (deletePrompt?1u<<14:0u) | (quickSettingsOpen?1u<<15:0u) |
        (resetAppearancePrompt?1u<<16:0u);
    if(lastUiScreenState==UINT32_MAX) {
        lastUiScreenState=screenState;
    } else if(screenState!=lastUiScreenState) {
        lastUiScreenState=screenState;
        uiTransitionStart=motionEffects?SDL_GetTicks():0;
    }
    const bool emptyDesktopSurface=currentWorkspaceIsEmpty();
    refreshSurfaceManager();
    const bool modalSurfaceActive=gSurfaceManager.backdropActive();
    // Publish the active desktop image before consuming a worker result. This
    // prevents a just-completed image from the previous workspace being
    // uploaded for one extra frame after a rapid desktop switch.
    const std::string* activeBackground=nullptr;
    if(deskIndex>=0&&static_cast<std::size_t>(deskIndex)<desks.size()&&
       !desks[static_cast<std::size_t>(deskIndex)].backgroundPath.empty()) {
        activeBackground=&desks[static_cast<std::size_t>(deskIndex)].backgroundPath;
    } else if(!wallpaperPath.empty()) {
        activeBackground=&wallpaperPath;
    }
    if(activeBackground)gWorkspaceBackgroundCache.setPriorityPath(*activeBackground);
    else gWorkspaceBackgroundCache.clearPriority();
    gWorkspaceBackgroundCache.beginFrame();
    gFontRenderer.beginFrame();
    std::uint32_t telemetryDemand=0;
    if(hasWidgetKind(Kind::Battery)||hasWidgetKind(Kind::ControllerStatus))
        telemetryDemand|=SystemTelemetry::BatteryDemand;
    if(hasWidgetKind(Kind::System))telemetryDemand|=SystemTelemetry::SystemDemand;
    if(hasWidgetKind(Kind::QuickSettings)||hasWidgetKind(Kind::NetworkStatus)||quickSettingsOpen)
        telemetryDemand|=SystemTelemetry::QuickSettingsDemand;
    if(diagnosticsOpen)telemetryDemand|=SystemTelemetry::DiagnosticsDemand;
    static std::uint32_t lastTelemetryDemand=UINT32_MAX;
    // The first startup frame is rendered before the telemetry worker exists.
    // Do not cache its demand mask until the worker can actually receive it.
    if(gSystemTelemetryReady&&telemetryDemand!=lastTelemetryDemand) {
        gSystemTelemetry.setDemandMask(telemetryDemand);
        lastTelemetryDemand=telemetryDemand;
    }
    if((hasWidgetKind(Kind::QuickSettings)||hasWidgetKind(Kind::NetworkStatus))&&
       !gSystemTelemetryReady&&!quickSettingsSnapshotLoaded)
        refreshQuickSettingsSnapshot(true);
    if(quickSettingsOpen)refreshQuickSettingsSnapshot();
    gModalLayer.beginFrame(renderer,modalSurfaceActive,SW,SH);
    const std::vector<Candidate>& available = listOpen ? visibleCatalogueSnapshot() : visibleCatalogueCache;
    bool catalogReadyNow=false,catalogCompleteNow=false,catalogTruncatedNow=false;
    bool catalogueNsAvailableNow=false;
    std::uint32_t catalogueNsErrorNow=0;
    size_t catalogueGameCountNow=0,catalogueNroCountNow=0;
    readCatalogueState(catalogReadyNow,catalogCompleteNow,catalogTruncatedNow,
        &catalogueNsAvailableNow,&catalogueNsErrorNow,
        &catalogueGameCountNow,&catalogueNroCountNow);
    static desknx::artwork::PrefetchContext previousPrefetchContext{};
    const std::uint64_t currentCatalogue=visibleCacheCatalogueRevision^
        (catalogueViewRevision*0x9E3779B97F4A7C15ull);
    const desknx::artwork::PrefetchContext currentPrefetchContext{
        true,listOpen,deskIndex,currentCatalogue,layoutMutationRevision};
    if(desknx::artwork::shouldRebuildPrefetchContext(
           previousPrefetchContext,currentPrefetchContext)) {
        // Do not cancel the decoder queue on focus movement or desktop changes.
        // The tile draw path requests visible images at a higher priority and
        // IconCache promotes a matching queued/in-flight decode. Old desktop
        // work may finish into the bounded LRU cache, avoiding a decode cycle
        // every time the user returns to a previous workspace.
        if(listOpen&&!available.empty()) {
            const int first=std::max(0,listIndex-2);
            const int last=std::min(static_cast<int>(available.size())-1,listIndex+2);
            for(int index=first;index<=last;++index) {
                const Candidate& candidate=available[static_cast<std::size_t>(index)];
                Tile tile{candidate.kind,candidate.title,candidate.data,0,0,1,1,candidate.color};
                gIconCache.prefetch(tile,index==listIndex
                    ?desknx::artwork::FocusedTilePriority
                    :desknx::artwork::LibraryIconPriority);
            }
        } else if(!desks.empty()) {
            const Workspace& activeDesk=desks[static_cast<size_t>(
                std::max(0,std::min(deskIndex,static_cast<int>(desks.size())-1)))];
            gIconCache.prefetchWorkspace(activeDesk,selectedX,selectedY);
        }
        previousPrefetchContext=currentPrefetchContext;
    }
    gIconCache.beginFrame();
    refreshStorageStats();
    const SDL_Color gradientTop{
        THEME_TOP.r,THEME_TOP.g,THEME_TOP.b,THEME_TOP.a};
    const SDL_Color gradientBottom{
        THEME_BOTTOM.r,THEME_BOTTOM.g,THEME_BOTTOM.b,THEME_BOTTOM.a};
    const auto& themeDesign=gUiComponents.designSystem();
    const auto themeChrome=[&](desknx::ui::ThemeChromeRole role,
                                int variant=0,bool active=false) {
        return gUiComponents.chromeStyle(role,variant,active);
    };
    const auto backdropChrome=themeChrome(
        desknx::ui::ThemeChromeRole::LauncherBackdrop);
    if(backdropChrome.fullBleed) {
        rect(0,0,SW,SH,BG);
    } else if(!gVisualEngine.drawVerticalGradient(gradientTop,gradientBottom)) {
        // Keep a resilient fallback if surface/texture allocation fails.
        for(int band=0;band<24;++band) {
            const double t=static_cast<double>(band)/23.0;
            const auto blend=[&](Uint8 a,Uint8 b) {
                return static_cast<Uint8>(static_cast<double>(a)+
                    (static_cast<double>(b)-static_cast<double>(a))*t);
            };
            rect(0,band*30,SW,31,Color{blend(THEME_TOP.r,THEME_BOTTOM.r),
                blend(THEME_TOP.g,THEME_BOTTOM.g),blend(THEME_TOP.b,THEME_BOTTOM.b),255});
        }
    }
    if(!desks.empty())
        drawWorkspaceBackground(desks[static_cast<size_t>(std::max(0,
            std::min(deskIndex,static_cast<int>(desks.size())-1)))]);
    else
        drawWallpaper();

    // Header geometry stays shared; only the semantic surface comes from the theme.
    const auto headerChrome=themeChrome(desknx::ui::ThemeChromeRole::HeaderBand);
    if(headerChrome.drawSurface) {
        const auto& layout=gUiComponents.designSystem().layout;
        const int hx=headerChrome.bevel?8:layout.unit*4;
        const int hy=headerChrome.bevel?8:layout.unit*2;
        const int hw=headerChrome.bevel?SW-16:SW-layout.unit*8;
        const int hh=headerChrome.bevel?76:layout.headerHeight;
        const SDL_Rect headerBounds{hx,hy,hw,hh};
        if(!gUiComponents.chromeSurface(headerBounds,headerChrome,surfaceOpacity)) {
            if(headerChrome.bevel)
                classicPanel(hx,hy,hw,hh,false,Color{headerChrome.fill.r,headerChrome.fill.g,
                    headerChrome.fill.b,headerChrome.fill.a});
            else
                softCard(hx,hy,hw,hh,
                    Color{headerChrome.fill.r,headerChrome.fill.g,headerChrome.fill.b,headerChrome.fill.a},
                    Color{headerChrome.edge.r,headerChrome.edge.g,headerChrome.edge.b,headerChrome.edge.a});
        }
        (void)gUiComponents.chromeAccentLine(SDL_Rect{hx,hy,hw,hh},headerChrome);
    }
    // Header layout and hit targets remain shared, while badge treatment is theme-owned.
    const auto brandChrome=themeChrome(desknx::ui::ThemeChromeRole::HeaderBrand);
    if(brandChrome.drawSurface) {
        const SDL_Rect brandBounds{10,12,44,56};
        if(!gUiComponents.chromeSurface(brandBounds,brandChrome,surfaceOpacity))
            softCard(brandBounds.x,brandBounds.y,brandBounds.w,brandBounds.h,
                Color{brandChrome.fill.r,brandChrome.fill.g,brandChrome.fill.b,brandChrome.fill.a},
                Color{brandChrome.edge.r,brandChrome.edge.g,brandChrome.edge.b,brandChrome.edge.a});
        text("DN",19,22,2,BLUE,50);
        text("NX",19,47,1,MUTED,50);
    }
    struct HeaderTool { int icon; bool active; const char* label; };
    // Compact localized labels let the persistent navigation use Body
    // typography without widening its shared controller/touch hit targets.
    const HeaderTool headerTools[]={
        {2,false,languageRussian?"АЛЬБОМ":"GALLERY"},
        {0,appSettingsMenu,languageRussian?"НАСТР.":"SETTINGS"},
        {1,false,languageRussian?"ПАДЫ":"PADS"}
    };
    using HeaderLayout=desknx::ui::LauncherHeaderLayout;
    for(int i=0;i<HeaderLayout::ToolCount;++i) {
        const auto bounds=HeaderLayout::toolButton(i);
        const auto& item=headerTools[i];
        const int x=bounds.x;
        const auto toolChrome=themeChrome(desknx::ui::ThemeChromeRole::HeaderTool,
            headerStyle,item.active);
        if(toolChrome.drawSurface) {
            const int visualHeight=toolChrome.visualHeight>0
                ?toolChrome.visualHeight:bounds.height;
            const SDL_Rect toolBounds{bounds.x,bounds.y+toolChrome.visualOffsetY,
                bounds.width,visualHeight};
            if(!gUiComponents.chromeSurface(toolBounds,toolChrome,surfaceOpacity))
                uiButton(bounds.x,bounds.y+toolChrome.visualOffsetY,
                    bounds.width,visualHeight,toolChrome.radius,
                    desknx::ui::ButtonVariant::Glass,
                    Color{toolChrome.fill.r,toolChrome.fill.g,toolChrome.fill.b,toolChrome.fill.a},
                    Color{toolChrome.edge.r,toolChrome.edge.g,toolChrome.edge.b,toolChrome.edge.a},
                    item.active,false,BLUE);
        }
        (void)gUiComponents.chromeAccentLine(
            SDL_Rect{bounds.x,bounds.y,bounds.width,bounds.height},toolChrome);
        const Color toolIconColor{toolChrome.icon.r,toolChrome.icon.g,
                                  toolChrome.icon.b,toolChrome.icon.a};
        const Color toolTextColor{toolChrome.primaryText.r,toolChrome.primaryText.g,
                                  toolChrome.primaryText.b,toolChrome.primaryText.a};
        drawSystemIcon(item.icon,x+12,bounds.y+7,24,toolIconColor);
        textCenteredRole(item.label,bounds.x+bounds.width/2,bounds.y+32,
            desknx::ui::TextRole::Body,toolTextColor,bounds.x+3,bounds.x+bounds.width-3);
    }
    // Compact overflow button keeps the quick tools reachable by touch without
    // restoring a fourth top-level navigation destination.
    const auto overflow=HeaderLayout::overflowButton;
    uiButton(overflow.x,overflow.y,overflow.width,overflow.height,14,
        desknx::ui::ButtonVariant::Chip,Color{37,47,62,230},Color{255,255,255,24});
    text("...",overflow.x+11,overflow.y+18,2,WHITE,overflow.x+overflow.width-5);
    const auto profile=HeaderLayout::userProfileButton;
    const auto profileChrome=themeChrome(desknx::ui::ThemeChromeRole::HeaderProfile);
    if(profileChrome.drawSurface) {
        const SDL_Rect profileBounds{profile.x,profile.y,profile.width,profile.height};
        if(!gUiComponents.chromeSurface(profileBounds,profileChrome,surfaceOpacity)) {
            if(profileChrome.bevel)
                classicPanel(profile.x,profile.y,profile.width,profile.height,false,
                    Color{profileChrome.fill.r,profileChrome.fill.g,
                          profileChrome.fill.b,profileChrome.fill.a});
            else
                softCard(profile.x,profile.y,profile.width,profile.height,
                    Color{profileChrome.fill.r,profileChrome.fill.g,
                          profileChrome.fill.b,profileChrome.fill.a},
                    Color{profileChrome.edge.r,profileChrome.edge.g,
                          profileChrome.edge.b,profileChrome.edge.a});
        }
    }
    drawSystemIcon(desknx::ui::IconId::User,profile.x+16,profile.y+10,27,
        Color{profileChrome.icon.r,profileChrome.icon.g,
              profileChrome.icon.b,profileChrome.icon.a});
    textRole(selectedUserLabel,profile.x+56,profile.y+15,
        desknx::ui::TextRole::Body,WHITE,profile.x+270);
#ifdef DESKNX_SYSTEM_APPLET
    textRole(languageRussian?"СМЕНИТЬ":"CHANGE",profile.x+284,profile.y+15,
        desknx::ui::TextRole::Caption,BLUE,profile.x+358);
#else
    textRole(languageRussian?"СИСТ.":"SYSTEM",profile.x+284,profile.y+15,
        desknx::ui::TextRole::Caption,MUTED,profile.x+358);
#endif
    const auto clockBadge=HeaderLayout::clockIndicator;
    uiButton(clockBadge.x,clockBadge.y,clockBadge.width,clockBadge.height,18,
        desknx::ui::ButtonVariant::Chip,Color{32,43,59,235},Color{255,255,255,18});
    text(clockText(),clockBadge.x+28,clockBadge.y+13,3,WHITE,clockBadge.x+124);
    rect(clockBadge.x+136,clockBadge.y+10,1,26,Color{255,255,255,30});
    const Color batteryColor=battery<0?MUTED:(battery<20?RED:GREEN);
    const std::string batteryLabel=battery>=0
        ?std::to_string(battery)+"%"
        :(languageRussian?"АКБ --":"BAT --");
    textRole(batteryLabel,clockBadge.x+146,clockBadge.y+15,
        desknx::ui::TextRole::Body,batteryColor,clockBadge.x+205);
    const bool headerNetworkFresh=quickSettingsSnapshotLoaded&&quickSettingsSnapshotTick!=0&&
        static_cast<Uint32>(SDL_GetTicks()-quickSettingsSnapshotTick)<=15000;
    const std::string headerNetwork=!headerNetworkFresh
        ?(languageRussian?"СЕТЬ --":"NETWORK --")
        :(quickInternetAvailable
            ?(quickInternetConnected
                ?(languageRussian?"ОНЛАЙН":"INTERNET")
                :(languageRussian?"НЕТ СЕТИ":"NO INTERNET"))
            :(quickWifiAvailable
                ?(quickWifiEnabled
                    ?(languageRussian?"WI-FI ВКЛ":"WI-FI ON")
                    :(languageRussian?"WI-FI ВЫКЛ":"WI-FI OFF"))
                :(languageRussian?"СЕТЬ Н/Д":"NETWORK N/A")));
    textRole(headerNetwork,clockBadge.x+215,clockBadge.y+15,
        desknx::ui::TextRole::Body,
        !headerNetworkFresh?MUTED:(quickInternetConnected?GREEN:BLUE),
        clockBadge.x+clockBadge.width-8);

    const auto workspaceChrome=themeChrome(desknx::ui::ThemeChromeRole::WorkspaceFrame);
    const auto& workspaceLayout=gUiComponents.designSystem().layout;
    const SDL_Rect workspaceBounds{workspaceLayout.pageInset,workspaceLayout.workspaceTop,
        SW-workspaceLayout.pageInset*2,workspaceLayout.workspaceHeight};
    if(workspaceChrome.bevel) {
        classicPanel(workspaceBounds.x,workspaceBounds.y,workspaceBounds.w,workspaceBounds.h,
            false,Color{workspaceChrome.fill.r,workspaceChrome.fill.g,
                        workspaceChrome.fill.b,workspaceChrome.fill.a});
    } else if(workspaceChrome.drawSurface) {
        if(!gUiComponents.materialSurface(workspaceBounds,
            SDL_Color{workspaceChrome.fill.r,workspaceChrome.fill.g,
                      workspaceChrome.fill.b,workspaceChrome.fill.a},
            SDL_Color{workspaceChrome.edge.r,workspaceChrome.edge.g,
                      workspaceChrome.edge.b,workspaceChrome.edge.a},
            workspaceChrome.material,workspaceChrome.radius,true,surfaceOpacity))
            softCard(workspaceBounds.x,workspaceBounds.y,workspaceBounds.w,workspaceBounds.h,
                Color{workspaceChrome.fill.r,workspaceChrome.fill.g,
                      workspaceChrome.fill.b,workspaceChrome.fill.a},
                Color{workspaceChrome.edge.r,workspaceChrome.edge.g,
                      workspaceChrome.edge.b,workspaceChrome.edge.a});
    } else {
        softCard(workspaceBounds.x,workspaceBounds.y,workspaceBounds.w,workspaceBounds.h,
            Color{25,35,49,186},Color{255,255,255,30});
    }
    (void)gUiComponents.chromeAccentLine(workspaceBounds,workspaceChrome);
    const auto titlebarChrome=themeChrome(desknx::ui::ThemeChromeRole::WorkspaceTitlebar);
    const SDL_Rect titlebarBounds{workspaceBounds.x+2,workspaceBounds.y+2,
        workspaceBounds.w-4,27};
    if(titlebarChrome.drawSurface) {
        // Use the same theme-owned material painter as the rest of the chrome:
        // SOCOMA gets its inset glass title strip, while Windows 98 keeps the
        // exact opaque navy title bar. The titlebar hit geometry is unchanged.
        if(!gUiComponents.chromeSurface(titlebarBounds,titlebarChrome,surfaceOpacity)) {
            rect(titlebarBounds.x,titlebarBounds.y,titlebarBounds.w,titlebarBounds.h,
                Color{titlebarChrome.fill.r,titlebarChrome.fill.g,
                      titlebarChrome.fill.b,titlebarChrome.fill.a});
        }
        text("DeskNX - "+desks[static_cast<size_t>(deskIndex)].name,
            titlebarBounds.x+18,titlebarBounds.y+9,2,
            Color{titlebarChrome.primaryText.r,titlebarChrome.primaryText.g,
                  titlebarChrome.primaryText.b,titlebarChrome.primaryText.a},
            titlebarBounds.x+titlebarBounds.w-210);
    }
    Workspace& d=desks[static_cast<size_t>(deskIndex)];
    const auto gridChrome=themeChrome(desknx::ui::ThemeChromeRole::WorkspaceGrid);
    if(gridChrome.drawSurface) {
        const std::string itemSummary=std::to_string(d.tiles.size())+
            (languageRussian?" ЭЛЕМ.":" ITEMS");
        if(titlebarChrome.drawSurface) {
            textRole(itemSummary,titlebarBounds.x+titlebarBounds.w-190,
                titlebarBounds.y+8,desknx::ui::TextRole::Caption,
                Color{titlebarChrome.secondaryText.r,titlebarChrome.secondaryText.g,
                      titlebarChrome.secondaryText.b,titlebarChrome.secondaryText.a},
                titlebarBounds.x+titlebarBounds.w-18);
        } else {
            textRole(languageRussian?"РАБОЧИЙ СТОЛ":"WORKSPACE",76,107,
                desknx::ui::TextRole::Caption,BLUE,210);
            textRole(d.name,76,124,desknx::ui::TextRole::Body,WHITE,310);
            textRole(itemSummary,1060,112,desknx::ui::TextRole::Body,MUTED,1208);
        }
        const Color gridColor{gridChrome.fill.r,gridChrome.fill.g,
                              gridChrome.fill.b,gridChrome.fill.a};
        for(int gy=0;gy<ROWS;++gy)for(int gx=0;gx<COLS;++gx) {
            const int px=LEFT+gx*(CW+GX),py=TOP+gy*(CH+GY);
            outline(px+1,py+1,CW-2,CH-2,gridColor);
        }
    }
    if(editing) {
        static std::array<SDL_Rect,2048> dottedRects{};
        std::size_t dottedRectCount=0;
        for(int y=0;y<ROWS;++y)for(int x=0;x<COLS;++x)if(itemAt(d,x,y)<0) {
            const int px=LEFT+x*(CW+GX),py=TOP+y*(CH+GY);
            desknx::ui::forEachDottedCellRect(px,py,CW,CH,[&](int rx,int ry,int rw,int rh) {
                if(dottedRectCount<dottedRects.size())dottedRects[dottedRectCount++]={rx,ry,rw,rh};
            });
        }
        const SDL_Color dottedColor{67,79,98,180};
        if(dottedRectCount>0&&(!gVisualEngine.ready()||
           !gVisualEngine.fillRects(dottedRects.data(),dottedRectCount,dottedColor))) {
            SDL_SetRenderDrawColor(renderer,dottedColor.r,dottedColor.g,dottedColor.b,dottedColor.a);
            (void)SDL_RenderFillRects(renderer,dottedRects.data(),static_cast<int>(dottedRectCount));
        }
        if(selectedX>=0&&selectedX<COLS&&selectedY>=0&&selectedY<ROWS&&itemAt(d,selectedX,selectedY)<0) {
            const int px=LEFT+selectedX*(CW+GX),py=TOP+selectedY*(CH+GY);
            const auto emptyCellChrome=themeChrome(desknx::ui::ThemeChromeRole::EmptyCell);
            if(emptyCellChrome.bevel)
                classicPanel(px+2,py+2,CW-4,CH-4,false,
                    Color{emptyCellChrome.fill.r,emptyCellChrome.fill.g,
                          emptyCellChrome.fill.b,emptyCellChrome.fill.a});
            else
                roundRect(px+2,py+2,CW-4,CH-4,emptyCellChrome.radius,
                    Color{emptyCellChrome.fill.r,emptyCellChrome.fill.g,
                          emptyCellChrome.fill.b,emptyCellChrome.fill.a});
            outline(px+2,py+2,CW-4,CH-4,focusAccent());
            text("+",px+CW/2-4,py+CH/2-10,2,WHITE,px+CW-3);
        }
    }
    for(const auto&t:d.tiles)drawTile(t,selectedX>=t.x&&selectedX<t.x+t.w&&selectedY>=t.y&&selectedY<t.y+t.h,d);
    if(editing&&dragging)textRole(languageRussian?"ПЕРЕМЕЩЕНИЕ":"MOVING",1040,118,
        desknx::ui::TextRole::Caption,BLUE,1260);
    const auto& footer=desknx::ui::WorkspaceFooterLayout{};
    const SDL_Rect footerBounds{footer.surface.x,footer.surface.y,
                                footer.surface.width,footer.surface.height};
    const auto footerChrome=themeChrome(desknx::ui::ThemeChromeRole::WorkspaceFooter);
    const Color footerPrimary{footerChrome.primaryText.r,footerChrome.primaryText.g,
                              footerChrome.primaryText.b,footerChrome.primaryText.a};
    const Color footerSecondary{footerChrome.secondaryText.r,footerChrome.secondaryText.g,
                                footerChrome.secondaryText.b,footerChrome.secondaryText.a};
    const Color footerAccent{footerChrome.accent.r,footerChrome.accent.g,
                             footerChrome.accent.b,footerChrome.accent.a};
    const auto& themeColors=gUiComponents.designSystem().colors;
    const Color footerWarning{themeColors.warning.r,themeColors.warning.g,
                              themeColors.warning.b,themeColors.warning.a};
    if(!gUiComponents.chromeSurface(footerBounds,footerChrome,surfaceOpacity))
        softCard(footer.surface.x,footer.surface.y,footer.surface.width,footer.surface.height,
            Color{18,26,39,238},Color{255,255,255,16});
    (void)gUiComponents.chromeAccentLine(footerBounds,footerChrome);
    const bool show=statusUntil==0||SDL_GetTicks()<statusUntil;
    roundRect(footer.statusIndicator.x,footer.statusIndicator.y,
        footer.statusIndicator.width,footer.statusIndicator.height,4,show?BLUE:GREEN);
    const std::string readyStatus=editing
        ?(languageRussian?"РЕЖИМ РЕДАКТИРОВАНИЯ":"ARRANGE MODE")
        :(languageRussian?"ГОТОВО":"READY");
    textRole(show?statusText:readyStatus,
        footer.statusLabel.x,footer.statusLabel.y,
        desknx::ui::TextRole::Body,show?footerPrimary:footerSecondary,
        footer.statusLabel.x+footer.statusLabel.width);
    if(!dragging) {
        const char* globalHints=languageRussian
            ?(editing?"− УДАЛИТЬ   R3 СТОЛЫ   + НОВЫЙ СТОЛ":
                      "− ПИТАНИЕ   R3 СТОЛЫ   + НОВЫЙ СТОЛ")
            :(editing?"− REMOVE   R3 WORKSPACES   + NEW DESK":
                      "− POWER   R3 WORKSPACES   + NEW DESK");
        textRole(globalHints,footer.globalHintLabel.x,footer.globalHintLabel.y,
            desknx::ui::TextRole::Caption,footerSecondary,
            footer.globalHintLabel.x+footer.globalHintLabel.width);
    }
    struct Hint { const char* key; const char* action; };
    const Hint normalHints[]={
        {"A",languageRussian?"ОТКР.":"OPEN"},
        {"Y",languageRussian?"ДОБ.":"ADD"},
        {"X",languageRussian?"ПРАВ.":"EDIT"},
        {"L3",languageRussian?"МЕНЮ":"MENU"}
    };
    const Hint resumeHints[]={
        {"A",languageRussian?"ВОЗВР.":"RESUME"},
        {"Y",languageRussian?"ДОБАВИТЬ":"ADD"},
        {"X",languageRussian?"ПРАВИТЬ":"EDIT"},
        {"L3",languageRussian?"МЕНЮ":"MENU"}
    };
    const Hint editHints[]={
        {"A",languageRussian?"ДВИГ.":"MOVE"},
        {"D-PAD",languageRussian?"ПОЗ.":"POSITION"},
        {"ZL/ZR",languageRussian?"РАЗМЕР":"SIZE"},
        {"-",languageRussian?"УДАЛ.":"REMOVE"}
    };
    const Hint dragHints[]={
        {"D-PAD",languageRussian?"ДВИГАТЬ":"MOVE"},
        {"L/R",languageRussian?"СТОЛ":"DESK"},
        {"A / B",languageRussian?"БРОС.":"DROP"},
        {"-",languageRussian?"УДАЛИТЬ":"REMOVE"}
    };
    const int selectedTileIndex=itemAt(d,selectedX,selectedY);
    if(editing&&!dragging&&selectedTileIndex>=0) {
        // Real touch targets mirror the selected tile's controller actions.
        const auto& sizeDown=desknx::ui::WorkspaceFooterLayout::tileSizeDecreaseButton;
        const auto& sizeUp=desknx::ui::WorkspaceFooterLayout::tileSizeIncreaseButton;
        const auto& remove=desknx::ui::WorkspaceFooterLayout::removeTileButton;
        uiButton(sizeDown.x,sizeDown.y,sizeDown.width,sizeDown.height,10,
            desknx::ui::ButtonVariant::Chip,Color{35,57,83,255},Color{255,255,255,12});
        textRole("ZL",sizeDown.x+12,sizeDown.y+13,
            desknx::ui::TextRole::Caption,footerAccent,sizeDown.x+45);
        textRole(languageRussian?"РАЗМЕР −":"SIZE −",sizeDown.x+50,sizeDown.y+9,
            desknx::ui::TextRole::Body,footerPrimary,sizeDown.x+sizeDown.width-7);
        uiButton(sizeUp.x,sizeUp.y,sizeUp.width,sizeUp.height,10,
            desknx::ui::ButtonVariant::Chip,Color{35,57,83,255},Color{255,255,255,12});
        textRole("ZR",sizeUp.x+12,sizeUp.y+13,
            desknx::ui::TextRole::Caption,footerAccent,sizeUp.x+45);
        textRole(languageRussian?"РАЗМЕР +":"SIZE +",sizeUp.x+50,sizeUp.y+9,
            desknx::ui::TextRole::Body,footerPrimary,sizeUp.x+sizeUp.width-7);
        uiButton(remove.x,remove.y,remove.width,remove.height,10,
            desknx::ui::ButtonVariant::Chip,Color{91,39,48,255},Color{255,255,255,12});
        textRole(languageRussian?"МИНУС":"MINUS",remove.x+12,remove.y+14,
            desknx::ui::TextRole::Caption,footerSecondary,remove.x+62);
        textRole(languageRussian?"УДАЛИТЬ":"REMOVE TILE",
            remove.x+68,remove.y+9,desknx::ui::TextRole::Body,footerPrimary,
            remove.x+remove.width-8);
    } else if(!editing&&!dragging&&selectedTileIndex>=0&&
              isWidgetKind(d.tiles[static_cast<size_t>(selectedTileIndex)].kind)) {
        const auto& widgetSettings=desknx::ui::WorkspaceFooterLayout::widgetSettingsButton;
        uiButton(widgetSettings.x,widgetSettings.y,widgetSettings.width,widgetSettings.height,10,
            desknx::ui::ButtonVariant::Chip,Color{35,68,101,255},Color{255,255,255,12});
        textRole("ZR",widgetSettings.x+13,widgetSettings.y+14,
            desknx::ui::TextRole::Caption,footerAccent,widgetSettings.x+47);
        textRole(languageRussian?"НАСТРОЙКИ":"SETTINGS",
            widgetSettings.x+54,widgetSettings.y+10,
            desknx::ui::TextRole::Body,footerPrimary,
            widgetSettings.x+widgetSettings.width-7);
        for(int i=0;i<3;++i) {
            const auto button=desknx::ui::WorkspaceFooterLayout::widgetActionButton(i);
            uiButton(button.x,button.y,button.width,button.height,10,
                desknx::ui::ButtonVariant::Chip,Color{34,45,63,255},Color{255,255,255,12});
            textRole(normalHints[i].key,button.x+7,button.y+14,
                desknx::ui::TextRole::Caption,footerAccent,button.x+33);
            textRole(normalHints[i].action,button.x+36,button.y+10,
                desknx::ui::TextRole::Body,footerSecondary,button.x+button.width-5);
        }
    } else {
        const Hint* hints=dragging?dragHints:(editing?editHints:normalHints);
        const bool resumeSelected=!editing&&!dragging&&selectedTileIndex>=0&&
            isBackendSuspendedTile(d.tiles[static_cast<size_t>(selectedTileIndex)]);
        for(int i=0;i<4;++i) {
            const auto button=desknx::ui::WorkspaceFooterLayout::hintButton(i);
            uiButton(button.x,button.y,button.width,button.height,10,
                desknx::ui::ButtonVariant::Chip,Color{34,45,63,255},Color{255,255,255,12});
            textRole(hints[i].key,button.x+10,button.y+14,
                desknx::ui::TextRole::Caption,footerAccent,button.x+48);
            textRole((resumeSelected?resumeHints:hints)[i].action,
                button.x+51,button.y+9,desknx::ui::TextRole::Body,
                resumeSelected&&i==0?footerWarning:footerSecondary,
                button.x+button.width-6);
        }
    }
    // Dock shape and colors are theme data; geometry remains the shared hit-target contract.
    const int effectiveDockStyle=desknx::ui::WorkspaceDockStyleForTheme(themeIndex);
    const auto dockSurface=desknx::ui::WorkspaceDockLayout::surface(effectiveDockStyle);
    const auto dockBackdropChrome=themeChrome(desknx::ui::ThemeChromeRole::DockBackdrop);
    const auto dockChrome=themeChrome(desknx::ui::ThemeChromeRole::DockSurface);
    const SDL_Rect dockBounds{dockSurface.x,dockSurface.y,
                              dockSurface.width,dockSurface.height};
    if(dockBackdropChrome.fullBleed) {
        rect(0,620,SW,100,Color{dockBackdropChrome.fill.r,dockBackdropChrome.fill.g,
                                dockBackdropChrome.fill.b,dockBackdropChrome.fill.a});
        rect(0,620,SW,1,Color{255,255,255,255});
        rect(0,621,SW,2,Color{223,223,223,255});
    }
    if(dockChrome.drawSurface) {
        if(!gUiComponents.chromeSurface(dockBounds,dockChrome,surfaceOpacity))
            softCard(dockSurface.x,dockSurface.y,dockSurface.width,dockSurface.height,
                Color{dockChrome.fill.r,dockChrome.fill.g,dockChrome.fill.b,dockChrome.fill.a},
                Color{dockChrome.edge.r,dockChrome.edge.g,dockChrome.edge.b,dockChrome.edge.a});
    }
    (void)gUiComponents.chromeAccentLine(dockBounds,dockChrome);
    const int deskStart=visibleStart();
    for(int slot=0;slot<VisibleDeskTabs&&deskStart+slot<static_cast<int>(desks.size());++slot) {
        const int index=deskStart+slot;
        const auto bounds=desknx::ui::WorkspaceDockLayout::tab(slot,effectiveDockStyle);
        const bool active=index==deskIndex;
        const auto tabChrome=themeChrome(desknx::ui::ThemeChromeRole::DockTab,
            effectiveDockStyle,active);
        if(!gUiComponents.chromeSurface(
            SDL_Rect{bounds.x,bounds.y,bounds.width,bounds.height},
            tabChrome,surfaceOpacity))
            uiButton(bounds.x,bounds.y,bounds.width,bounds.height,tabChrome.radius,
                desknx::ui::ButtonVariant::Glass,
                Color{tabChrome.fill.r,tabChrome.fill.g,tabChrome.fill.b,tabChrome.fill.a},
                Color{tabChrome.edge.r,tabChrome.edge.g,tabChrome.edge.b,tabChrome.edge.a},
                active,false,BLUE);
        (void)gUiComponents.chromeAccentLine(
            SDL_Rect{bounds.x,bounds.y,bounds.width,bounds.height},tabChrome);
        textRole(desks[static_cast<size_t>(index)].name,bounds.x+12,
            bounds.y+(effectiveDockStyle==1?12:13),desknx::ui::TextRole::Body,
            Color{tabChrome.primaryText.r,tabChrome.primaryText.g,
                  tabChrome.primaryText.b,tabChrome.primaryText.a},
            bounds.x+bounds.width-8);
    }
    const auto addWorkspace=desknx::ui::WorkspaceDockLayout::addButton;
    const bool canAddWorkspace=desks.size()<static_cast<size_t>(MAX_DESKS);
    uiButton(addWorkspace.x,addWorkspace.y,addWorkspace.width,addWorkspace.height,14,
        desknx::ui::ButtonVariant::Chip,canAddWorkspace?Color{35,70,105,255}:Color{34,43,58,235},
        Color{255,255,255,18},false,false,canAddWorkspace?BLUE:MUTED);
    text("+",addWorkspace.x+17,addWorkspace.y+11,3,canAddWorkspace?BLUE:MUTED,addWorkspace.x+addWorkspace.width-10);
    const auto menuButton=desknx::ui::WorkspaceDockLayout::menuButton;
    uiButton(menuButton.x,menuButton.y,menuButton.width,menuButton.height,14,
        desknx::ui::ButtonVariant::Chip,Color{34,43,58,235},Color{255,255,255,18});
    text("...",menuButton.x+10,menuButton.y+19,2,WHITE,menuButton.x+menuButton.width-8);
    const auto pagePicker=desknx::ui::WorkspaceDockLayout::pagePicker;
    textRole(std::to_string(deskIndex+1)+" / "+std::to_string(desks.size()),
        pagePicker.x+16,pagePicker.y+12,desknx::ui::TextRole::Body,
        MUTED,pagePicker.x+pagePicker.width-10);
    const auto editButton=desknx::ui::WorkspaceDockLayout::editButton;
    uiButton(editButton.x,editButton.y,editButton.width,editButton.height,16,
        desknx::ui::ButtonVariant::Glass,editing?Color{53,100,156,255}:Color{34,46,64,255},
        Color{144,189,244,110},editing);
    drawSystemIcon(desknx::ui::IconId::Home,editButton.x+12,editButton.y+12,30,WHITE);
    textRole(editing?(languageRussian?"ГОТОВО":"DONE"):
            (languageRussian?"ПРАВИТЬ":"EDIT"),
        editButton.x+52,editButton.y+15,desknx::ui::TextRole::Body,
        WHITE,editButton.x+editButton.width-8);
    static bool modalComposeFailed=false;
    const bool modalComposeOk=gModalLayer.compose(gSurfaceManager.dimAlpha());
    if(!modalComposeOk&&!modalComposeFailed)
        desknx::diag::Write("ui","modal_compose_failed",
            "error=%s",SDL_GetError());
    modalComposeFailed=!modalComposeOk;
    if(emptyDesktopSurface&&!gSurfaceManager.hasBlockingSurface()) {
        using EmptyLayout=desknx::ui::EmptyDesktopLayout;
        const auto surface=EmptyLayout::surface;
        const auto icon=EmptyLayout::iconBadge;
        const auto add=EmptyLayout::addAppsButton;
        const auto create=EmptyLayout::createWorkspaceButton;
        softCard(surface.x,surface.y,surface.width,surface.height,
            Color{19,29,43,250},Color{255,255,255,38});
        const auto emptyIconChrome=themeChrome(
            desknx::ui::ThemeChromeRole::ToolsMenuIconBadge);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{icon.x,icon.y,icon.width,icon.height},
            emptyIconChrome,surfaceOpacity);
        drawSystemIcon(desknx::ui::IconId::Library,icon.x+13,icon.y+13,24,
            Color{emptyIconChrome.icon.r,emptyIconChrome.icon.g,
                  emptyIconChrome.icon.b,emptyIconChrome.icon.a});
        textRole(languageRussian?"РАБОЧИЙ СТОЛ ПУСТ":"THIS DESKTOP IS EMPTY",
            EmptyLayout::titleX,EmptyLayout::titleY,
            desknx::ui::TextRole::Subheading,WHITE,EmptyLayout::titleRight);
        textRole(languageRussian
                ?"Добавьте игры, homebrew или виджеты."
                :"Add games, homebrew or widgets to build your workspace.",
            EmptyLayout::descriptionX,EmptyLayout::descriptionY,
            desknx::ui::TextRole::Body,MUTED,EmptyLayout::descriptionRight);
        const auto emptyAddChrome=themeChrome(
            desknx::ui::ThemeChromeRole::ToolsMenuCard,0,true);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{add.x,add.y,add.width,add.height},
            emptyAddChrome,surfaceOpacity);
        textRole(languageRussian?"Y  ДОБАВИТЬ":"Y  ADD APPS",
            add.x+22,add.y+8,desknx::ui::TextRole::Body,
            Color{emptyAddChrome.primaryText.r,emptyAddChrome.primaryText.g,
                  emptyAddChrome.primaryText.b,emptyAddChrome.primaryText.a},
            add.x+add.width-12);
        uiButton(create.x,create.y,create.width,create.height,13,
            desknx::ui::ButtonVariant::Chip,Color{32,45,63,255},
            Color{255,255,255,20});
        textRole(languageRussian?"+  СОЗДАТЬ СТОЛ":"+  CREATE DESKTOP",
            create.x+22,create.y+11,desknx::ui::TextRole::Body,WHITE,
            create.x+create.width-16);
    }
    if(gSurfaceManager.contains(SurfaceId::Library)) {

        const int mx=65,my=70,mw=1150,mh=570;
        const auto librarySurfaceChrome=themeChrome(
            desknx::ui::ThemeChromeRole::LibrarySurface);
        modalCard(mx,my,mw,mh,
            Color{librarySurfaceChrome.fill.r,librarySurfaceChrome.fill.g,
                  librarySurfaceChrome.fill.b,librarySurfaceChrome.fill.a},
            Color{librarySurfaceChrome.edge.r,librarySurfaceChrome.edge.g,
                  librarySurfaceChrome.edge.b,librarySurfaceChrome.edge.a});
        const auto libraryHeaderChrome=themeChrome(
            desknx::ui::ThemeChromeRole::LibraryHeader);
        if(libraryHeaderChrome.drawSurface) {
            const SDL_Rect libraryHeaderBounds{mx+18,my+14,mw-36,88};
            if(!gUiComponents.chromeSurface(
                libraryHeaderBounds,libraryHeaderChrome,surfaceOpacity))
                softCard(libraryHeaderBounds.x,libraryHeaderBounds.y,
                    libraryHeaderBounds.w,libraryHeaderBounds.h,
                    Color{libraryHeaderChrome.fill.r,libraryHeaderChrome.fill.g,
                          libraryHeaderChrome.fill.b,libraryHeaderChrome.fill.a},
                    Color{libraryHeaderChrome.edge.r,libraryHeaderChrome.edge.g,
                          libraryHeaderChrome.edge.b,libraryHeaderChrome.edge.a});
            (void)gUiComponents.chromeAccentLine(
                libraryHeaderBounds,libraryHeaderChrome);
            rect(mx+18,my+14,4,88,
                Color{libraryHeaderChrome.accent.r,libraryHeaderChrome.accent.g,
                      libraryHeaderChrome.accent.b,libraryHeaderChrome.accent.a});
            const char* libraryEyebrow=themeIndex==1
                ?(languageRussian?"SOCOMA / ЦЕНТР ПРИЛОЖЕНИЙ":"SOCOMA / APPLICATION CONTROL")
                :(languageRussian?"DESKNX / ДИСПЕТЧЕР ПРОГРАММ":"DESKNX / APP MANAGER");
            textRole(libraryEyebrow,mx+36,my+20,
                desknx::ui::TextRole::Caption,
                Color{libraryHeaderChrome.accent.r,libraryHeaderChrome.accent.g,
                      libraryHeaderChrome.accent.b,libraryHeaderChrome.accent.a},mx+mw-30);
            textRole(languageRussian?"БИБЛИОТЕКА ПРИЛОЖЕНИЙ":"APP LIBRARY",
                mx+36,my+39,desknx::ui::TextRole::Subheading,
                Color{libraryHeaderChrome.primaryText.r,libraryHeaderChrome.primaryText.g,
                      libraryHeaderChrome.primaryText.b,libraryHeaderChrome.primaryText.a},
                mx+mw-24);
        } else {
            textRole(languageRussian?"БИБЛИОТЕКА ПРИЛОЖЕНИЙ":"APP LIBRARY",
                mx+28,my+17,desknx::ui::TextRole::Subheading,
                Color{libraryHeaderChrome.primaryText.r,libraryHeaderChrome.primaryText.g,
                      libraryHeaderChrome.primaryText.b,libraryHeaderChrome.primaryText.a},
                mx+mw-24);
            textRole(languageRussian
                    ?"Установленные игры, homebrew и системные виджеты"
                    :"Installed games, homebrew and system widgets",
                 mx+30,my+43,desknx::ui::TextRole::Body,
                 Color{libraryHeaderChrome.secondaryText.r,
                       libraryHeaderChrome.secondaryText.g,
                       libraryHeaderChrome.secondaryText.b,
                       libraryHeaderChrome.secondaryText.a},mx+mw-24);
        }
        const char* chipLabelsEn[]={"Y  SEARCH","X  SORT","L/R  FILTER","-  CLEAR",
            "R3  RESCAN","B  CLOSE","A  ADD"};
        const char* chipLabelsRu[]={"Y  ПОИСК","X  СОРТ","L/R  ФИЛЬТР","-  СБРОС",
            "R3  СКАН","B  ЗАКРЫТЬ","A  ДОБАВИТЬ"};
        const char** chipLabels=languageRussian?chipLabelsRu:chipLabelsEn;
        for(int i=0;i<desknx::ui::LibraryToolbarLayout::ButtonCount;++i) {
            const auto chip=desknx::ui::LibraryToolbarLayout::button(i,themeIndex);
            const auto chipChrome=themeChrome(
                desknx::ui::ThemeChromeRole::LibraryToolbarChip);
            const Color chipFill=themeSurfaceTint(Color{chipChrome.fill.r,
                chipChrome.fill.g,chipChrome.fill.b,chipChrome.fill.a});
            const Color chipEdge=themeEdgeTint(Color{chipChrome.edge.r,
                chipChrome.edge.g,chipChrome.edge.b,chipChrome.edge.a});
            (void)gUiComponents.button(
                SDL_Rect{chip.x,chip.y,chip.width,chip.height},
                desknx::ui::ButtonVariant::Chip,
                desknx::ui::ButtonState{},
                SDL_Color{chipFill.r,chipFill.g,chipFill.b,chipFill.a},
                SDL_Color{chipEdge.r,chipEdge.g,chipEdge.b,chipEdge.a},
                chipChrome.radius,
                SDL_Color{chipChrome.accent.r,chipChrome.accent.g,
                          chipChrome.accent.b,chipChrome.accent.a});
            text(chipLabels[i],chip.x+7,chip.y+18,1,
                Color{chipChrome.primaryText.r,chipChrome.primaryText.g,
                      chipChrome.primaryText.b,chipChrome.primaryText.a},
                chip.x+chip.width-5);
        }
        const char* filterLabel=desknx::catalog_view::FilterName(catalogueFilter);
        const char* sortLabel=desknx::catalog_view::SortName(catalogueSort);
        if(languageRussian) {
            switch(catalogueFilter) {
                case desknx::catalog_view::FilterMode::All: filterLabel="ВСЕ"; break;
                case desknx::catalog_view::FilterMode::Games: filterLabel="ИГРЫ"; break;
                case desknx::catalog_view::FilterMode::Homebrew: filterLabel="HOMEBREW"; break;
                case desknx::catalog_view::FilterMode::Widgets: filterLabel="ВИДЖЕТЫ"; break;
            }
            switch(catalogueSort) {
                case desknx::catalog_view::SortMode::Name: sortLabel="ИМЯ"; break;
                case desknx::catalog_view::SortMode::Recent: sortLabel="НЕДАВНИЕ"; break;
                case desknx::catalog_view::SortMode::Size: sortLabel="РАЗМЕР"; break;
            }
        }
        std::string viewLabel=std::string(languageRussian?"ФИЛЬТР: ":"FILTER: ")+
            filterLabel+(languageRussian?"     СОРТ: ":"     SORT: ")+sortLabel;
        if(!catalogueQuery.empty())
            viewLabel+=(languageRussian?"     ПОИСК: ":"     SEARCH: ")+catalogueQuery;
        if(!catalogCompleteNow)viewLabel+=(languageRussian?"     /  ОБНОВЛЕНИЕ":"     /  UPDATING");
        if(catalogueNsErrorNow!=0) {
            char nsError[40]{};
            std::snprintf(nsError,sizeof(nsError),"     /  NS  0X%08X",
                static_cast<unsigned int>(catalogueNsErrorNow));
            viewLabel+=nsError;
        }
        const int toolbarBottom=desknx::ui::LibraryToolbarLayout::button(
            0,themeIndex).y+desknx::ui::LibraryToolbarLayout::ButtonHeight;
        const int statusY=toolbarBottom+4;
        const Color libraryAccent{libraryHeaderChrome.accent.r,
            libraryHeaderChrome.accent.g,libraryHeaderChrome.accent.b,
            libraryHeaderChrome.accent.a};
        text(viewLabel,mx+28,statusY,1,libraryAccent,mx+mw-22);
        if(!libraryHeaderChrome.drawSurface)
            text("SELECT AN APP TO SEE DETAILS",mx+28,my+114,1,
                 Color{libraryHeaderChrome.secondaryText.r,
                       libraryHeaderChrome.secondaryText.g,
                       libraryHeaderChrome.secondaryText.b,
                       libraryHeaderChrome.secondaryText.a},mx+760);
        if(available.empty()) { listIndex=0; listOffset=0; }
        else {
            listIndex=std::max(0,std::min(listIndex,static_cast<int>(available.size())-1));
            listOffset=desknx::library_grid::offsetForSelection(
                listIndex,static_cast<int>(available.size()));
        }
        const auto libraryListChrome=themeChrome(
            desknx::ui::ThemeChromeRole::LibraryListSurface);
        const SDL_Rect libraryListBounds{mx+20,my+122,730,420};
        if(libraryListChrome.bevel) {
            classicPanel(libraryListBounds.x,libraryListBounds.y,
                libraryListBounds.w,libraryListBounds.h,false,
                Color{libraryListChrome.fill.r,libraryListChrome.fill.g,
                      libraryListChrome.fill.b,libraryListChrome.fill.a});
        } else if(libraryListChrome.drawSurface) {
            if(!gUiComponents.materialSurface(libraryListBounds,
                SDL_Color{libraryListChrome.fill.r,libraryListChrome.fill.g,
                          libraryListChrome.fill.b,libraryListChrome.fill.a},
                SDL_Color{libraryListChrome.edge.r,libraryListChrome.edge.g,
                          libraryListChrome.edge.b,libraryListChrome.edge.a},
                libraryListChrome.material,libraryListChrome.radius,true,
                surfaceOpacity))
                roundRect(libraryListBounds.x,libraryListBounds.y,
                    libraryListBounds.w,libraryListBounds.h,
                    libraryListChrome.radius,
                    Color{libraryListChrome.fill.r,libraryListChrome.fill.g,
                          libraryListChrome.fill.b,libraryListChrome.fill.a});
        }
        if(!catalogCompleteNow&&available.empty()) {
            textRole(languageRussian?"ПОДГОТОВКА БИБЛИОТЕКИ":"PREPARING YOUR LIBRARY",
                mx+42,my+150,desknx::ui::TextRole::Body,WHITE,mx+720);
            textRole(languageRussian
                    ?"Первое сканирование читает установленные игры и homebrew с SD-карты."
                    :"The first scan reads installed apps and SD-card homebrew.",
                 mx+42,my+181,desknx::ui::TextRole::Body,MUTED,mx+720);
        } else if(catalogCompleteNow&&available.empty()) {
            if(!catalogueNsAvailableNow) {
                char errorText[96]{};
                std::snprintf(errorText,sizeof(errorText),"%s  0X%08X",
                    languageRussian?"СЛУЖБА ИГР НЕДОСТУПНА":"GAME SERVICE UNAVAILABLE",
                    static_cast<unsigned int>(catalogueNsErrorNow));
                textRole(errorText,mx+42,my+150,desknx::ui::TextRole::Caption,RED,mx+720);
                textRole(languageRussian
                        ?"Сохранённая библиотека появится здесь, когда кэш станет доступен."
                        :"A saved library will appear here when a valid cache is available.",
                     mx+42,my+180,desknx::ui::TextRole::Body,MUTED,mx+720);
            } else {
                textRole(languageRussian?"НЕТ ПОДХОДЯЩИХ ПРИЛОЖЕНИЙ":"NO MATCHING APPS",
                    mx+42,my+150,desknx::ui::TextRole::Body,WHITE,mx+720);
                textRole(languageRussian
                        ?"Измените фильтр или очистите поисковый запрос."
                        :"Change the filter or clear your search.",
                     mx+42,my+181,desknx::ui::TextRole::Body,MUTED,mx+720);
            }
        } else {
            for(int row=0;row<desknx::library_grid::VisibleRows;++row) {
                for(int column=0;column<desknx::library_grid::Columns;++column) {
                    const int i=desknx::library_grid::indexAt(listOffset,row,column,
                        static_cast<int>(available.size()));
                    if(i<0)continue;
                    const Candidate& candidate=available[static_cast<size_t>(i)];
                    const auto cardBounds=desknx::ui::LibraryCardGridLayout::card(row,column);
                    const int x=cardBounds.x,y=cardBounds.y;
                    constexpr int cardW=desknx::ui::LibraryCardGridLayout::CardWidth;
                    constexpr int cardH=desknx::ui::LibraryCardGridLayout::CardHeight;
                    const bool selectedCard=i==listIndex;
                    Tile iconTile{candidate.kind,candidate.title,candidate.data,0,0,1,1,candidate.color};
                    std::string appBadge=typeName(candidate.kind);
                    Color badgeColor=selectedCard?BLUE:MUTED;
                    if(candidate.kind==Kind::Game) {
                        appBadge=candidate.displayVersion.empty()
                            ?(languageRussian?"ВЕРСИЯ Н/Д":"VERSION N/A")
                            :"v"+candidate.displayVersion;
                    }
                    const bool artworkCandidate=candidate.kind==Kind::Game||
                        candidate.kind==Kind::Nro;
                    if(artworkCandidate) {
                        const auto cardStyle=gUiComponents.componentStyle(
                            desknx::ui::ThemeComponentRole::Tile,
                            selectedCard,selectedCard);
                        const int cardRadius=cardStyle.radius;
                        const Color accent=COLORS[static_cast<size_t>(candidate.color)%
                            COLORS.size()];
                        const Color cardFill=selectedCard
                            ?Color{36,60,91,255}:Color{20,29,43,255};
                        const Color cardEdge=selectedCard
                            ?Color{106,175,255,190}:Color{255,255,255,20};
                        const SDL_Rect cardBounds{x,y,cardW,cardH};
                        (void)gTileRenderer.artworkFrame(cardBounds,
                            SDL_Color{cardFill.r,cardFill.g,cardFill.b,cardFill.a},
                            SDL_Color{cardEdge.r,cardEdge.g,cardEdge.b,cardEdge.a},
                            SDL_Color{accent.r,accent.g,accent.b,accent.a},
                            cardStyle.focusGlow,surfaceOpacity,cardRadius);
                        // Library and desktop share one artwork painter so
                        // real covers, full-bleed SOCOMA fallbacks, title scrims,
                        // Homebrew/favourite markers and corner masks stay in sync.
                        Workspace libraryArtworkWorkspace{};
                        libraryArtworkWorkspace.artworkMode=0;
                        libraryArtworkWorkspace.labelOpacity=224;
                        libraryArtworkWorkspace.accentColor=desks[
                            static_cast<size_t>(deskIndex)].accentColor;
                        drawTileCover(iconTile,libraryArtworkWorkspace,
                                      cardBounds,cardFill,selectedCard);
                        if(candidate.kind==Kind::Game) {
                            const int statusWidth=std::max(54,std::min(
                                144,18+static_cast<int>(appBadge.size())*6));
                            (void)gTileRenderer.badgeSurface(
                                SDL_Rect{x+8,y+8,statusWidth,22},
                                SDL_Color{12,20,31,224},
                                SDL_Color{255,255,255,28},8);
                            text(appBadge,x+15,y+15,1,badgeColor,
                                 x+statusWidth+1);
                        }
                        if(selectedCard)
                            drawSelectionFrame(x,y,cardW,cardH,focusAccent());
                    } else {
                        softCard(x,y,cardW,cardH,
                            selectedCard?Color{36,60,91,255}:Color{20,29,43,255},
                            selectedCard?Color{106,175,255,190}:Color{255,255,255,20});
                        drawTileIcon(iconTile,x+(cardW-66)/2,y+7,66,selectedCard);
                        if(selectedCard)outline(x+1,y+1,cardW-2,cardH-2,focusAccent());
                        textCentered(candidate.title,x+cardW/2,y+79,2,
                            selectedCard?Color{255,255,255,255}:Color{201,211,225,255},x+8,x+cardW-8);
                        textCentered(appBadge,x+cardW/2,y+101,1,badgeColor,x+8,x+cardW-8);
                    }
                }
            }
        }
        const auto libraryDetailChrome=themeChrome(
            desknx::ui::ThemeChromeRole::LibraryDetailSurface);
        const auto libraryDetailPanel=desknx::ui::LibraryDetailLayout::panel;
        const SDL_Rect libraryDetailBounds{libraryDetailPanel.x,
            libraryDetailPanel.y,libraryDetailPanel.width,libraryDetailPanel.height};
        if(!gUiComponents.chromeSurface(
            libraryDetailBounds,libraryDetailChrome,surfaceOpacity))
            sidePanelCard(libraryDetailBounds.x,libraryDetailBounds.y,
                libraryDetailBounds.w,libraryDetailBounds.h,
                Color{libraryDetailChrome.fill.r,libraryDetailChrome.fill.g,
                      libraryDetailChrome.fill.b,libraryDetailChrome.fill.a},
                Color{libraryDetailChrome.edge.r,libraryDetailChrome.edge.g,
                      libraryDetailChrome.edge.b,libraryDetailChrome.edge.a});
        if(!available.empty()) {
            const Candidate& selected=available[static_cast<size_t>(
                std::max(0,std::min(listIndex,static_cast<int>(available.size())-1)))];
            Tile preview{selected.kind,selected.title,selected.data,0,0,1,1,selected.color};
            const bool artworkSelected=selected.kind==Kind::Game||
                selected.kind==Kind::Nro;
            if(artworkSelected) {
                const auto previewLayout=desknx::ui::LibraryDetailLayout::artworkPreview;
                const SDL_Rect previewBounds{previewLayout.x,previewLayout.y,
                    previewLayout.width,previewLayout.height};
                const auto previewStyle=gUiComponents.componentStyle(
                    desknx::ui::ThemeComponentRole::Tile,true,true);
                const Color previewFill{20,29,43,255};
                const Color previewEdge{106,175,255,190};
                const Color previewAccent=COLORS[
                    static_cast<size_t>(selected.color)%COLORS.size()];
                (void)gTileRenderer.artworkFrame(previewBounds,
                    SDL_Color{previewFill.r,previewFill.g,previewFill.b,previewFill.a},
                    SDL_Color{previewEdge.r,previewEdge.g,previewEdge.b,previewEdge.a},
                    SDL_Color{previewAccent.r,previewAccent.g,previewAccent.b,previewAccent.a},
                    previewStyle.focusGlow,surfaceOpacity,previewStyle.radius);
                Workspace previewWorkspace{};
                previewWorkspace.artworkMode=0; // detail always previews full cover art
                previewWorkspace.labelOpacity=224;
                previewWorkspace.accentColor=desks[
                    static_cast<size_t>(deskIndex)].accentColor;
                drawTileCover(preview,previewWorkspace,previewBounds,previewFill,true);
                drawSelectionFrame(previewBounds.x,previewBounds.y,
                    previewBounds.w,previewBounds.h,focusAccent());
            } else {
                drawTileIcon(preview,mx+902,my+120,90,true);
                textRole(selected.title,mx+798,my+216,
                    desknx::ui::TextRole::Body,WHITE,mx+mw-30);
            }
            std::string detailType=typeName(selected.kind);
            Color detailColor=BLUE;
            if(selected.kind==Kind::Game) {
                detailType=selected.displayVersion.empty()
                    ?(languageRussian?"УСТАНОВЛЕНА: Н/Д":"INSTALLED: N/A")
                    :(languageRussian?"УСТАНОВЛЕНА: ":"INSTALLED: ")+selected.displayVersion;
                detailColor=BLUE;
            }
            textRole(detailType,mx+800,my+249,
                desknx::ui::TextRole::Caption,detailColor,mx+mw-30);
            if(selected.kind==Kind::Game) {
                textRole(languageRussian?"ID ЗАГОЛОВКА":"TITLE ID",mx+800,my+278,
                    desknx::ui::TextRole::Caption,MUTED,mx+mw-30);
                textRole(selected.data,mx+800,my+294,
                    desknx::ui::TextRole::Body,WHITE,mx+mw-30);
                if(selected.occupiedSizeAvailable&&selected.occupiedSizeBytes>0) {
                    char sizeLabel[64]{};
                    const double gib=static_cast<double>(selected.occupiedSizeBytes)/(1024.0*1024.0*1024.0);
                    const char* sizePrefix=languageRussian?"РАЗМЕР":"INSTALLED SIZE";
                    if(gib>=1.0)std::snprintf(sizeLabel,sizeof(sizeLabel),"%s  %.2f GB",sizePrefix,gib);
                    else std::snprintf(sizeLabel,sizeof(sizeLabel),"%s  %.0f MB",sizePrefix,
                        static_cast<double>(selected.occupiedSizeBytes)/(1024.0*1024.0));
                    textRole(sizeLabel,mx+800,my+318,
                        desknx::ui::TextRole::Caption,MUTED,mx+mw-30);
                } else {
                    textRole(languageRussian?"РАЗМЕР  --":"INSTALLED SIZE  --",
                        mx+800,my+318,desknx::ui::TextRole::Caption,MUTED,mx+mw-30);
                }
                if(!selected.playStatsQueried) {
                    textRole(languageRussian?"СТАТИСТИКА НЕ ЗАГРУЖЕНА":"PLAY STATS NOT LOADED",
                        mx+800,my+340,desknx::ui::TextRole::Caption,MUTED,mx+mw-30);
                } else if(!selected.playStatsAvailable) {
                    textRole(languageRussian?"СТАТИСТИКА НЕДОСТУПНА":"PLAY STATS UNAVAILABLE",
                        mx+800,my+340,desknx::ui::TextRole::Caption,RED,mx+mw-30);
                } else {
                    char playLabel[48]{};
                    const unsigned long long minutes=
                        static_cast<unsigned long long>(selected.playtimeSeconds/60);
                    if(minutes<60)
                        std::snprintf(playLabel,sizeof(playLabel),"%s  %llu %s",
                            languageRussian?"ВРЕМЯ":"PLAY TIME",minutes,
                            languageRussian?"МИН":"MIN");
                    else
                        std::snprintf(playLabel,sizeof(playLabel),"%s  %llu:%02llu",
                            languageRussian?"ВРЕМЯ":"PLAY TIME",minutes/60,minutes%60);
                    textRole(playLabel,mx+800,my+384,
                        desknx::ui::TextRole::Caption,MUTED,mx+mw-30);
                }
                char launchLabel[48]{};
                std::snprintf(launchLabel,sizeof(launchLabel),"%s  %u",
                    languageRussian?"ЗАПУСКИ":"LAUNCHES",selected.launchCount);
                textRole(launchLabel,mx+800,my+406,
                    desknx::ui::TextRole::Caption,MUTED,mx+mw-30);
                if(selected.lastPlayed!=0) {
                    const std::time_t stamp=static_cast<std::time_t>(selected.lastPlayed);
                    std::tm local{};char dateLabel[48]{};
                    if(localtime_r(&stamp,&local)&&
                       std::strftime(dateLabel,sizeof(dateLabel),
                           languageRussian?"ИГРАЛИ  %d.%m.%Y":"LAST PLAYED  %d.%m.%Y",&local))
                        textRole(dateLabel,mx+800,my+428,
                            desknx::ui::TextRole::Caption,MUTED,mx+mw-30);
                } else {
                    textRole(languageRussian?"ЕЩЁ НЕ ЗАПУСКАЛАСЬ":"NOT PLAYED YET",
                        mx+800,my+428,desknx::ui::TextRole::Caption,MUTED,mx+mw-30);
                }
            } else if(selected.kind==Kind::Nro) {
                std::string fileName=selected.data;
                const size_t slash=fileName.find_last_of('/');
                const std::string folder=slash==std::string::npos?std::string{}:fileName.substr(0,slash);
                if(slash!=std::string::npos)fileName=fileName.substr(slash+1);
                textRole(languageRussian?"ФАЙЛ":"FILE",mx+800,my+282,
                    desknx::ui::TextRole::Caption,MUTED,mx+mw-30);
                textRole(fileName,mx+800,my+298,
                    desknx::ui::TextRole::Body,WHITE,mx+mw-30);
                textRole(languageRussian?"ПАПКА":"FOLDER",mx+800,my+326,
                    desknx::ui::TextRole::Caption,MUTED,mx+mw-30);
                textRole(folder,mx+800,my+342,
                    desknx::ui::TextRole::Caption,WHITE,mx+mw-30);
                const uint64_t bytes=cachedNroFileSize(selected.data);
                if(bytes>0) {
                    char sizeLabel[48]{};
                    if(bytes>=1024ULL*1024ULL)
                        std::snprintf(sizeLabel,sizeof(sizeLabel),"SIZE  %llu MB",bytes/(1024ULL*1024ULL));
                    else
                        std::snprintf(sizeLabel,sizeof(sizeLabel),"SIZE  %llu KB",bytes/1024ULL);
                    text(sizeLabel,mx+800,my+370,1,MUTED,mx+mw-30);
                }
            } else {
                textRole(languageRussian?"СИСТЕМНЫЙ ВИДЖЕТ":"SYSTEM WIDGET",
                    mx+800,my+282,desknx::ui::TextRole::Caption,MUTED,mx+mw-30);
                textRole(languageRussian
                        ?"Показывает актуальную информацию на рабочем столе."
                        :"Adds live information to your desktop.",
                    mx+800,my+302,desknx::ui::TextRole::Body,WHITE,mx+mw-30);
            }
            text(std::to_string(listIndex+1)+" OF "+std::to_string(available.size()),
                 mx+800,my+438,1,MUTED,mx+mw-30);
            using DetailLayout=desknx::ui::LibraryDetailLayout;
            const auto add=DetailLayout::addButton;
            const auto libraryAddChrome=themeChrome(
                desknx::ui::ThemeChromeRole::ToolsMenuCard,0,true);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{add.x,add.y,add.width,add.height},
                libraryAddChrome,surfaceOpacity);
            textRole("A  ADD TO WORKSPACE",add.x+24,add.y+7,
                desknx::ui::TextRole::Body,
                Color{libraryAddChrome.primaryText.r,libraryAddChrome.primaryText.g,
                      libraryAddChrome.primaryText.b,libraryAddChrome.primaryText.a},
                mx+mw-30);
            if(selected.kind==Kind::Game) {
                const bool selectedFavorite=isFavoriteTitleId(selected.data);
                const auto star=DetailLayout::favoriteButton;
                uiButton(star.x,star.y,star.width,star.height,9,
                    desknx::ui::ButtonVariant::Chip,
                    selectedFavorite?Color{75,58,29,255}:Color{34,48,65,255},
                    selectedFavorite?Color{255,207,112,110}:Color{255,255,255,24},
                    false,false,selectedFavorite?Color{255,207,112,255}:MUTED);
                drawSystemIcon(selectedFavorite?desknx::ui::IconId::StarFilled:
                    desknx::ui::IconId::StarOutline,star.x+11,star.y+7,18,
                    selectedFavorite?Color{255,207,112,255}:Color{178,190,207,255});
                if(editing) {
                    const auto name=DetailLayout::renameButton;
                    uiButton(name.x,name.y,name.width,name.height,9,
                        desknx::ui::ButtonVariant::Chip,
                        Color{43,61,85,255},Color{255,255,255,18});
                    text("NAME",name.x+20,name.y+11,1,WHITE,name.x+name.width-10);
                    const auto cover=DetailLayout::coverButton;
                    uiButton(cover.x,cover.y,cover.width,cover.height,9,
                        desknx::ui::ButtonVariant::Chip,
                        Color{39,83,119,255},Color{106,175,255,80},false,false,BLUE);
                    text("COVER",cover.x+16,cover.y+11,1,WHITE,cover.x+cover.width-8);
                } else {
                    const auto editMode=DetailLayout::editModeButton;
                    uiButton(editMode.x,editMode.y,editMode.width,editMode.height,9,
                        desknx::ui::ButtonVariant::Chip,
                        Color{39,83,119,255},Color{106,175,255,80},false,false,BLUE);
                    text("EDIT MODE",editMode.x+50,editMode.y+11,1,WHITE,
                        editMode.x+editMode.width-12);
                }
            }
        }
        const std::string counts=languageRussian
            ?std::to_string(catalogueGameCountNow)+" ИГР  /  "+
             std::to_string(catalogueNroCountNow)+" HOMEBREW  /  "+
             std::to_string(available.size())+" ПОКАЗАНО"
            :std::to_string(catalogueGameCountNow)+" GAMES  /  "+
             std::to_string(catalogueNroCountNow)+" HOMEBREW  /  "+
             std::to_string(available.size())+" SHOWN";
        text(counts,mx+28,my+mh-26,1,MUTED,mx+mw-30);
    }
    if(gSurfaceManager.contains(SurfaceId::WorkspaceMenu)) {

        modalCard(340,176,600,370,Color{18,25,37,255},Color{255,255,255,26});
        const auto workspaceMenuHeader=themeChrome(
            desknx::ui::ThemeChromeRole::LibraryHeader);
        const SDL_Rect workspaceMenuHeaderBounds{374,184,532,46};
        (void)gUiComponents.chromeSurface(
            workspaceMenuHeaderBounds,workspaceMenuHeader,surfaceOpacity);
        (void)gUiComponents.chromeAccentLine(workspaceMenuHeaderBounds,workspaceMenuHeader);
        textRole(languageRussian?"ПАРАМЕТРЫ РАБОЧЕГО СТОЛА":"WORKSPACE OPTIONS",
            390,190,desknx::ui::TextRole::Heading,
            Color{workspaceMenuHeader.primaryText.r,workspaceMenuHeader.primaryText.g,
                  workspaceMenuHeader.primaryText.b,workspaceMenuHeader.primaryText.a},900);
        const Workspace& current=desks[static_cast<size_t>(deskIndex)];
        const bool canMoveTile=editing&&itemAt(current,selectedX,selectedY)>=0;
        const char* actions[]={
            languageRussian?"ОТКРЫТЬ РАБОЧИЙ СТОЛ":"OPEN WORKSPACE",
            languageRussian?"ПЕРЕМЕСТИТЬ ПЛИТКУ":"MOVE TILE TO ANOTHER WORKSPACE",
            languageRussian?"НАСТРОИТЬ РАБОЧИЙ СТОЛ":"CUSTOMIZE WORKSPACE",
            languageRussian?"ПЕРЕИМЕНОВАТЬ":"RENAME WORKSPACE",
            languageRussian?"УДАЛИТЬ РАБОЧИЙ СТОЛ":"DELETE WORKSPACE",
            languageRussian?"ОТМЕНА":"CANCEL"
        };
        for(int i=0;i<desknx::ui::WorkspaceMenuLayout::ActionCount;++i) {
            const auto row=desknx::ui::WorkspaceMenuLayout::row(i);
            const bool disabled=i==1&&!canMoveTile;
            const auto rowChrome=themeChrome(
                desknx::ui::ThemeChromeRole::SettingsRow,0,i==workspaceMenuIndex);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{row.x,row.y,row.width,row.height},rowChrome,surfaceOpacity);
            const auto& labelToken=disabled?themeDesign.colors.textTertiary:
                (i==workspaceMenuIndex?themeDesign.colors.textPrimary:
                                      themeDesign.colors.textSecondary);
            textRole(actions[i],row.x+22,row.y+7,desknx::ui::TextRole::Body,
                Color{labelToken.r,labelToken.g,labelToken.b,labelToken.a},
                row.x+row.width-12);
        }
        textRole(languageRussian?"РЕЖИМ РЕДАКТИРОВАНИЯ: ВЫБЕРИТЕ ПЛИТКУ ДЛЯ ПЕРЕМЕЩЕНИЯ":
             "EDIT MODE: SELECT A TILE BEFORE MOVING IT",390,514,
             desknx::ui::TextRole::Caption,
             Color{themeDesign.colors.textSecondary.r,themeDesign.colors.textSecondary.g,
                   themeDesign.colors.textSecondary.b,themeDesign.colors.textSecondary.a},900);
        textRole(languageRussian?"ПРИ ПЕРЕТАСКИВАНИИ L/R МЕНЯЮТ РАБОЧИЙ СТОЛ":
             "D-PAD + L/R WHILE DRAGGING ALSO MOVES BETWEEN WORKSPACES",
             390,532,desknx::ui::TextRole::Caption,
             Color{themeDesign.colors.accent.r,themeDesign.colors.accent.g,
                   themeDesign.colors.accent.b,themeDesign.colors.accent.a},920);
    }
    if(gSurfaceManager.contains(SurfaceId::WorkspaceSettings)) {

        modalCard(300,104,680,520,Color{17,24,36,255},Color{255,255,255,28});
        const Workspace& desk=desks[static_cast<size_t>(deskIndex)];
        const auto workspaceAppearanceHeader=themeChrome(
            desknx::ui::ThemeChromeRole::LibraryHeader);
        const SDL_Rect workspaceAppearanceHeaderBounds{324,116,632,58};
        (void)gUiComponents.chromeSurface(
            workspaceAppearanceHeaderBounds,workspaceAppearanceHeader,surfaceOpacity);
        (void)gUiComponents.chromeAccentLine(
            workspaceAppearanceHeaderBounds,workspaceAppearanceHeader);
        textRole(languageRussian?"НАСТРОЙКА РАБОЧЕГО СТОЛА":"CUSTOMIZE DESKTOP",
            344,122,desknx::ui::TextRole::Heading,
            Color{workspaceAppearanceHeader.primaryText.r,
                  workspaceAppearanceHeader.primaryText.g,
                  workspaceAppearanceHeader.primaryText.b,
                  workspaceAppearanceHeader.primaryText.a},930);
        textRole(desk.name+(languageRussian?"  /  ОФОРМЛЕНИЕ":"  /  PERSONAL APPEARANCE"),
            346,178,desknx::ui::TextRole::Caption,
            Color{themeDesign.colors.textSecondary.r,themeDesign.colors.textSecondary.g,
                  themeDesign.colors.textSecondary.b,themeDesign.colors.textSecondary.a},930);
        const auto close=desknx::ui::WorkspaceAppearanceLayout::closeButton;
        const auto workspaceAppearanceBack=themeChrome(
            desknx::ui::ThemeChromeRole::SettingsBackButton);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{close.x,close.y,close.width,close.height},
            workspaceAppearanceBack,surfaceOpacity);
        textRole(languageRussian?"B НАЗАД":"B BACK",close.x+10,close.y+8,
            desknx::ui::TextRole::Body,
            Color{workspaceAppearanceBack.primaryText.r,
                  workspaceAppearanceBack.primaryText.g,
                  workspaceAppearanceBack.primaryText.b,
                  workspaceAppearanceBack.primaryText.a},close.x+close.width-8);
        const char* fitNames[]={languageRussian?"ЗАПОЛНИТЬ":"COVER",
                                languageRussian?"ВПИСАТЬ":"CONTAIN",
                                languageRussian?"РАСТЯНУТЬ":"STRETCH"};
        const char* labels[]={
            languageRussian?"ФОН РАБОЧЕГО СТОЛА":"CHOOSE DESKTOP BACKGROUND",
            languageRussian?"ВПИСЫВАНИЕ ФОНА":"BACKGROUND FIT",
            languageRussian?"ВПИСЫВАНИЕ ОБЛОЖКИ":"GAME ART FIT",
            languageRussian?"ПРОЗРАЧНОСТЬ НАЗВАНИЯ":"TITLE OVERLAY",
            languageRussian?"ЦВЕТ АКЦЕНТА":"ACCENT COLOR",
            languageRussian?"СБРОСИТЬ ОФОРМЛЕНИЕ":"RESET DESKTOP STYLE",
            languageRussian?"ГОТОВО":"DONE"
        };
        const std::string values[]={
            desk.backgroundPath.empty()?(languageRussian?"СИСТЕМНЫЕ ОБОИ":"GLOBAL WALLPAPER"):
                                         (languageRussian?"СВОЁ ИЗОБРАЖЕНИЕ":"CUSTOM IMAGE"),
            fitNames[std::max(0,std::min(2,desk.backgroundFit))],
            fitNames[std::max(0,std::min(2,desk.artworkMode))],
            std::to_string(desk.labelOpacity)+" / 255",
            desk.accentColor<0?(languageRussian?"АВТО / ЦВЕТ ПЛИТКИ":"AUTO / TILE COLORS"):
                (languageRussian?"ПАЛИТРА ":"PALETTE ")+std::to_string(desk.accentColor+1),
            languageRussian?"ВОССТАНОВИТЬ ПО УМОЛЧАНИЮ":"RESTORE DEFAULTS",
            languageRussian?"ЗАКРЫТЬ МЕНЮ":"CLOSE THIS MENU"
        };
        for(int i=0;i<desknx::ui::WorkspaceAppearanceLayout::RowCount;++i) {
            const auto row=desknx::ui::WorkspaceAppearanceLayout::row(i);
            const bool selected=i==workspaceSettingsIndex;
            const auto rowChrome=themeChrome(
                desknx::ui::ThemeChromeRole::SettingsRow,0,selected);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{row.x,row.y,row.width,row.height},rowChrome,surfaceOpacity);
            textRole(labels[i],row.x+20,row.y+8,desknx::ui::TextRole::Body,
                Color{rowChrome.primaryText.r,rowChrome.primaryText.g,
                      rowChrome.primaryText.b,rowChrome.primaryText.a},row.x+350);
            const Color valueColor=selected
                ?Color{rowChrome.primaryText.r,rowChrome.primaryText.g,
                       rowChrome.primaryText.b,rowChrome.primaryText.a}
                :Color{rowChrome.accent.r,rowChrome.accent.g,
                       rowChrome.accent.b,rowChrome.accent.a};
            textRole(values[i],row.x+360,row.y+8,desknx::ui::TextRole::Body,
                valueColor,row.x+484);
            if(i>=1&&i<=4) {
                const auto decrease=desknx::ui::WorkspaceAppearanceLayout::decrementButton(i);
                const auto increase=desknx::ui::WorkspaceAppearanceLayout::incrementButton(i);
                const auto adjustChrome=themeChrome(
                    desknx::ui::ThemeChromeRole::LibraryToolbarChip,0,selected);
                (void)gUiComponents.chromeSurface(
                    SDL_Rect{decrease.x,decrease.y,decrease.width,decrease.height},
                    adjustChrome,surfaceOpacity);
                textRole("−",decrease.x+12,decrease.y+4,desknx::ui::TextRole::Body,
                    Color{adjustChrome.primaryText.r,adjustChrome.primaryText.g,
                          adjustChrome.primaryText.b,adjustChrome.primaryText.a},
                    decrease.x+decrease.width-2);
                (void)gUiComponents.chromeSurface(
                    SDL_Rect{increase.x,increase.y,increase.width,increase.height},
                    adjustChrome,surfaceOpacity);
                textRole("+",increase.x+12,increase.y+4,desknx::ui::TextRole::Body,
                    Color{adjustChrome.primaryText.r,adjustChrome.primaryText.g,
                          adjustChrome.primaryText.b,adjustChrome.primaryText.a},
                    increase.x+increase.width-2);
            }
        }
        textRole(languageRussian?"ОБЛОЖКА ЗАПОЛНЯЕТ ПЛИТКУ; ВПИСАТЬ — ПОКАЗАТЬ ИЗОБРАЖЕНИЕ ЦЕЛИКОМ":
             "COVER FILLS THE TILE; CONTAIN SHOWS THE WHOLE IMAGE",346,568,
             desknx::ui::TextRole::Caption,
             Color{themeDesign.colors.textSecondary.r,themeDesign.colors.textSecondary.g,
                   themeDesign.colors.textSecondary.b,themeDesign.colors.textSecondary.a},930);
        textRole(languageRussian?"ВВЕРХ/ВНИЗ ВЫБОР   ВЛЕВО/ВПРАВО ИЗМЕНИТЬ   A ПРИМЕНИТЬ   B НАЗАД":
             "UP/DOWN SELECT   LEFT/RIGHT CHANGE   A APPLY   B BACK",346,606,
             desknx::ui::TextRole::Caption,
             Color{themeDesign.colors.accent.r,themeDesign.colors.accent.g,
                   themeDesign.colors.accent.b,themeDesign.colors.accent.a},970);
    }
    if(gSurfaceManager.contains(SurfaceId::ResetWorkspaceAppearanceConfirmation)) {
        const auto dialog=desknx::ui::WorkspaceAppearanceResetConfirmationLayout{};
        modalCard(dialog.surface.x,dialog.surface.y,dialog.surface.width,dialog.surface.height,
            Color{24,27,38,255},Color{255,190,85,90},true);
        const Color resetTitleColor{themeDesign.colors.textPrimary.r,
            themeDesign.colors.textPrimary.g,themeDesign.colors.textPrimary.b,
            themeDesign.colors.textPrimary.a};
        const Color resetBodyColor{themeDesign.colors.textSecondary.r,
            themeDesign.colors.textSecondary.g,themeDesign.colors.textSecondary.b,
            themeDesign.colors.textSecondary.a};
        textRole(languageRussian?"СБРОСИТЬ ОФОРМЛЕНИЕ?":"RESET THIS WORKSPACE'S APPEARANCE?",
             dialog.surface.x+40,dialog.surface.y+28,desknx::ui::TextRole::Heading,
             resetTitleColor,dialog.surface.x+dialog.surface.width-30);
        textRole(languageRussian?"Будут сброшены только фон, вписывание, подписи и акцент.":
             "Only this workspace's background, fit, title overlay and accent will reset.",
             dialog.surface.x+44,dialog.surface.y+82,desknx::ui::TextRole::Body,
             resetBodyColor,dialog.surface.x+dialog.surface.width-30);
        const auto resetChrome=themeChrome(
            desknx::ui::ThemeChromeRole::DialogDestructiveAction,0,
            workspaceAppearanceResetFocus==0);
        const auto cancelChrome=themeChrome(
            desknx::ui::ThemeChromeRole::SettingsBackButton,0,
            workspaceAppearanceResetFocus==1);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{dialog.resetButton.x,dialog.resetButton.y,
                     dialog.resetButton.width,dialog.resetButton.height},
            resetChrome,surfaceOpacity);
        textRole(languageRussian?"СБРОСИТЬ":"RESET",dialog.resetButton.x+38,
            dialog.resetButton.y+8,desknx::ui::TextRole::Body,
            Color{resetChrome.primaryText.r,resetChrome.primaryText.g,
                  resetChrome.primaryText.b,resetChrome.primaryText.a},
            dialog.resetButton.x+dialog.resetButton.width-10);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{dialog.cancelButton.x,dialog.cancelButton.y,
                     dialog.cancelButton.width,dialog.cancelButton.height},
            cancelChrome,surfaceOpacity);
        textRole(languageRussian?"ОТМЕНА":"CANCEL",dialog.cancelButton.x+56,
            dialog.cancelButton.y+8,desknx::ui::TextRole::Body,
            Color{cancelChrome.primaryText.r,cancelChrome.primaryText.g,
                  cancelChrome.primaryText.b,cancelChrome.primaryText.a},
            dialog.cancelButton.x+dialog.cancelButton.width-10);
        textRole(languageRussian?"ВЛЕВО/ВПРАВО ВЫБРАТЬ   A ПОДТВЕРДИТЬ   B ОТМЕНА":
             "LEFT/RIGHT SELECT   A CONFIRM   B CANCEL",dialog.surface.x+44,
             dialog.surface.y+208,desknx::ui::TextRole::Caption,resetBodyColor,
             dialog.surface.x+dialog.surface.width-24);
    }
    if(gSurfaceManager.contains(SurfaceId::WorkspacePicker)) {

        modalCard(320,72,640,580,Color{18,25,37,255},Color{255,255,255,26});
        const auto workspaceHeaderChrome=themeChrome(
            desknx::ui::ThemeChromeRole::LibraryHeader);
        const SDL_Rect workspaceHeaderBounds{344,88,592,72};
        (void)gUiComponents.chromeSurface(
            workspaceHeaderBounds,workspaceHeaderChrome,surfaceOpacity);
        (void)gUiComponents.chromeAccentLine(workspaceHeaderBounds,workspaceHeaderChrome);
        textRole(workspacePickerMoveTile
                 ?(languageRussian?"ПЕРЕМЕСТИТЬ ПЛИТКУ":"MOVE TILE TO WORKSPACE")
                 :(languageRussian?"ОТКРЫТЬ РАБОЧИЙ СТОЛ":"OPEN WORKSPACE"),
             360,98,desknx::ui::TextRole::Heading,
             Color{workspaceHeaderChrome.primaryText.r,workspaceHeaderChrome.primaryText.g,
                   workspaceHeaderChrome.primaryText.b,workspaceHeaderChrome.primaryText.a},920);
        textRole(languageRussian?"ВЫБЕРИТЕ ОДИН ИЗ "+std::to_string(desks.size())+" РАБОЧИХ СТОЛОВ":
             "SELECT ANY OF YOUR "+std::to_string(desks.size())+" WORKSPACES",
             360,136,desknx::ui::TextRole::Caption,
             Color{workspaceHeaderChrome.secondaryText.r,workspaceHeaderChrome.secondaryText.g,
                   workspaceHeaderChrome.secondaryText.b,workspaceHeaderChrome.secondaryText.a},920);
        const int workspaceCount=static_cast<int>(desks.size());
        workspacePickerIndex=workspaceCount>0?std::max(0,std::min(workspaceCount-1,workspacePickerIndex)):0;
        const int visibleWorkspaceCount=desknx::ui::WorkspacePickerLayout::visibleCount(
            workspacePickerOffset,workspaceCount);
        for(int visible=0;visible<visibleWorkspaceCount;++visible) {
            const int index=workspacePickerOffset+visible;
            const auto row=desknx::ui::WorkspacePickerLayout::row(visible);
            const bool selected=index==workspacePickerIndex;
            const bool current=index==deskIndex;
            const auto rowChrome=themeChrome(
                desknx::ui::ThemeChromeRole::SettingsRow,0,selected);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{row.x,row.y,row.width,row.height},rowChrome,surfaceOpacity);
            textRole(desks[static_cast<std::size_t>(index)].name,
                row.x+22,row.y+8,desknx::ui::TextRole::Body,
                Color{rowChrome.primaryText.r,rowChrome.primaryText.g,
                      rowChrome.primaryText.b,rowChrome.primaryText.a},row.x+390);
            const std::string detail=current?(languageRussian?"ТЕКУЩИЙ":"CURRENT"):
                std::to_string(desks[static_cast<std::size_t>(index)].tiles.size())+
                (languageRussian?" ЭЛЕМ.":" ITEMS");
            const Color detailColor=current
                ?Color{rowChrome.accent.r,rowChrome.accent.g,rowChrome.accent.b,rowChrome.accent.a}
                :Color{rowChrome.secondaryText.r,rowChrome.secondaryText.g,
                       rowChrome.secondaryText.b,rowChrome.secondaryText.a};
            textRole(detail,row.x+440,row.y+8,desknx::ui::TextRole::Body,
                detailColor,row.x+row.width-12);
        }
        const auto cancel=desknx::ui::WorkspacePickerLayout::cancelButton;
        const auto workspaceCancelChrome=themeChrome(
            desknx::ui::ThemeChromeRole::SettingsBackButton);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{cancel.x,cancel.y,cancel.width,cancel.height},
            workspaceCancelChrome,surfaceOpacity);
        textRole(languageRussian?"ОТМЕНА":"CANCEL",cancel.x+32,cancel.y+8,
            desknx::ui::TextRole::Body,
            Color{workspaceCancelChrome.primaryText.r,workspaceCancelChrome.primaryText.g,
                  workspaceCancelChrome.primaryText.b,workspaceCancelChrome.primaryText.a},
            cancel.x+cancel.width-12);
        text(workspacePickerMoveTile
                 ?(languageRussian?"A ПЕРЕМЕСТИТЬ   B ОТМЕНА":"A MOVE HERE   B CANCEL")
                 :(languageRussian?"A ОТКРЫТЬ   B НАЗАД":"A OPEN   B BACK"),
             360,608,1,MUTED,730);
    }
    if(gSurfaceManager.contains(SurfaceId::DeleteConfirmation)) {
        const auto& dialog=desknx::ui::WorkspaceDeleteConfirmationLayout;
        const size_t tileCount=desks[static_cast<size_t>(deskIndex)].tiles.size();
        modalCard(dialog.surface.x,dialog.surface.y,dialog.surface.width,dialog.surface.height,
            Color{24,27,38,255},Color{255,99,112,100},true);
        const int textRight=dialog.surface.x+dialog.surface.width-30;
        const auto& deleteColors=gUiComponents.themeTokens();
        const Color deletePrimaryText{deleteColors.textPrimary.r,deleteColors.textPrimary.g,
            deleteColors.textPrimary.b,deleteColors.textPrimary.a};
        const Color deleteSecondaryText{deleteColors.textSecondary.r,deleteColors.textSecondary.g,
            deleteColors.textSecondary.b,deleteColors.textSecondary.a};
        textRole(languageRussian?"УДАЛИТЬ РАБОЧИЙ СТОЛ?":"DELETE WORKSPACE?",
             dialog.titleX,dialog.titleY,desknx::ui::TextRole::Heading,
             deletePrimaryText,textRight);
        textRole(desks[static_cast<size_t>(deskIndex)].name,
            dialog.subtitleX,dialog.subtitleY,desknx::ui::TextRole::Subheading,
            deleteSecondaryText,textRight);
        textRole(languageRussian
                ?std::to_string(tileCount)+" ЯРЛЫКОВ БУДУТ УДАЛЕНЫ; УСТАНОВЛЕННЫЕ ИГРЫ ОСТАНУТСЯ"
                :std::to_string(tileCount)+" SHORTCUTS WILL BE REMOVED; INSTALLED APPS STAY INSTALLED",
            dialog.descriptionX,dialog.descriptionY,desknx::ui::TextRole::Body,
            deleteSecondaryText,textRight);
        const bool deleteFocused=workspaceDeleteFocus==0;
        const auto deleteChrome=themeChrome(
            desknx::ui::ThemeChromeRole::DialogDestructiveAction,0,deleteFocused);
        const auto deleteCancelChrome=themeChrome(
            desknx::ui::ThemeChromeRole::SettingsBackButton,0,workspaceDeleteFocus==1);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{dialog.primaryButton.x,dialog.primaryButton.y,
                     dialog.primaryButton.width,dialog.primaryButton.height},
            deleteChrome,surfaceOpacity);
        textRole(languageRussian?"УДАЛИТЬ":"DELETE",dialog.primaryButton.x+18,
            dialog.primaryButton.y+8,desknx::ui::TextRole::Body,
            Color{deleteChrome.primaryText.r,deleteChrome.primaryText.g,
                  deleteChrome.primaryText.b,deleteChrome.primaryText.a},
            dialog.primaryButton.x+dialog.primaryButton.width-15);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{dialog.secondaryButton.x,dialog.secondaryButton.y,
                     dialog.secondaryButton.width,dialog.secondaryButton.height},
            deleteCancelChrome,surfaceOpacity);
        textRole(languageRussian?"ОТМЕНА":"CANCEL",dialog.secondaryButton.x+18,
            dialog.secondaryButton.y+8,desknx::ui::TextRole::Body,
            Color{deleteCancelChrome.primaryText.r,deleteCancelChrome.primaryText.g,
                  deleteCancelChrome.primaryText.b,deleteCancelChrome.primaryText.a},
            dialog.secondaryButton.x+dialog.secondaryButton.width-10);
        textRole(languageRussian?"ВЛЕВО/ВПРАВО ВЫБРАТЬ   A ПОДТВЕРДИТЬ   B ОТМЕНА":
             "LEFT/RIGHT SELECT   A CONFIRM   B CANCEL",dialog.footer.x,dialog.footer.y,
            desknx::ui::TextRole::Caption,deleteSecondaryText,
            dialog.footer.x+dialog.footer.width);
    }
    // PowerMenu modal (ТЗ 6.1/6.2: "-" opens the power menu; PWR-03).
    if(gSurfaceManager.contains(SurfaceId::RecentGames)) {
        const auto entries=recentEntriesForModal();
        using ListLayout=desknx::ui::ModalListLayout;
        modalCard(230,78,820,544,Color{17,24,36,255},Color{255,255,255,25});
        const char* heading=recentGamesOnly
            ?(languageRussian?"НЕДАВНИЕ ИГРЫ":"RECENT GAMES")
            :(languageRussian?"НЕДАВНИЕ ЗАПУСКИ":"RECENTLY OPENED");
        const auto recentHeaderChrome=themeChrome(
            desknx::ui::ThemeChromeRole::LibraryHeader);
        const SDL_Rect recentHeaderBounds{250,92,780,60};
        (void)gUiComponents.chromeSurface(
            recentHeaderBounds,recentHeaderChrome,surfaceOpacity);
        (void)gUiComponents.chromeAccentLine(recentHeaderBounds,recentHeaderChrome);
        textRole(heading,266,100,desknx::ui::TextRole::Heading,
            Color{recentHeaderChrome.primaryText.r,recentHeaderChrome.primaryText.g,
                  recentHeaderChrome.primaryText.b,recentHeaderChrome.primaryText.a},820);
        const auto back=ListLayout::backButton;
        const auto listBackChrome=themeChrome(
            desknx::ui::ThemeChromeRole::SettingsBackButton);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{back.x,back.y,back.width,back.height},
            listBackChrome,surfaceOpacity);
        textRole(languageRussian?"B НАЗАД":"B BACK",
            back.x+10,back.y+8,desknx::ui::TextRole::Body,
            Color{listBackChrome.primaryText.r,listBackChrome.primaryText.g,
                  listBackChrome.primaryText.b,listBackChrome.primaryText.a},
            back.x+back.width-5);
        const auto primary=ListLayout::primaryButton;
        const auto launchChrome=themeChrome(
            desknx::ui::ThemeChromeRole::ToolsMenuCard,0,true);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{primary.x,primary.y,primary.width,primary.height},
            launchChrome,surfaceOpacity);
        textRole(languageRussian?"ЗАПУСК":"LAUNCH",
             primary.x+10,primary.y+8,desknx::ui::TextRole::Body,
             Color{launchChrome.primaryText.r,launchChrome.primaryText.g,
                   launchChrome.primaryText.b,launchChrome.primaryText.a},
             primary.x+primary.width-6);
        textRole(languageRussian?"ВЫБЕРИТЕ СТРОКУ И НАЖМИТЕ A ИЛИ «ЗАПУСК»":
             "SELECT A ROW, THEN PRESS A OR LAUNCH",282,153,
             desknx::ui::TextRole::Caption,MUTED,850);
        if(entries.empty()) {
            textRole(recentGamesOnly
                 ?(languageRussian?"НЕДАВНИХ ИГР ПОКА НЕТ":"NO RECENT GAMES YET")
                 :(languageRussian?"НЕДАВНИХ ЗАПУСКОВ ПОКА НЕТ":"NO RECENT LAUNCHES YET"),
                 310,241,desknx::ui::TextRole::Body,WHITE,970);
            textRole(languageRussian?"ЗАПУСТИТЕ ИГРУ ИЛИ HOMEBREW, ЧТОБЫ ОНИ ПОЯВИЛИСЬ ЗДЕСЬ":
                 "LAUNCH A GAME OR HOMEBREW APP TO SEE IT HERE",310,276,
                 desknx::ui::TextRole::Body,MUTED,970);
        } else {
            recentIndex=std::max(0,std::min(recentIndex,static_cast<int>(entries.size())-1));
            recentOffset=ListLayout::offsetForSelection(recentIndex,recentOffset,
                static_cast<int>(entries.size()));
            const int visible=ListLayout::visibleCount(static_cast<int>(entries.size()),recentOffset);
            for(int row=0;row<visible;++row) {
                const int index=recentOffset+row;
                const auto& entry=entries[static_cast<std::size_t>(index)];
                const auto bounds=ListLayout::row(row);
                const bool selectedRow=index==recentIndex;
                const auto rowChrome=themeChrome(
                    desknx::ui::ThemeChromeRole::SettingsRow,0,selectedRow);
                (void)gUiComponents.chromeSurface(
                    SDL_Rect{bounds.x,bounds.y+2,bounds.width,bounds.height-4},
                    rowChrome,surfaceOpacity);
                Tile iconTile{entry.kind,entry.title,entry.data,0,0,1,1,index%12};
                drawTileIcon(iconTile,bounds.x+12,bounds.y+8,28,selectedRow);
                textRole(entry.title,bounds.x+58,bounds.y+8,
                    desknx::ui::TextRole::Body,
                    Color{rowChrome.primaryText.r,rowChrome.primaryText.g,
                          rowChrome.primaryText.b,rowChrome.primaryText.a},850);
                const char* kindLabel=entry.kind==Kind::Game
                    ?(languageRussian?"ИГРА":"GAME"):"HOMEBREW";
                textRole(kindLabel,bounds.x+592,bounds.y+10,
                    desknx::ui::TextRole::Caption,
                    Color{rowChrome.secondaryText.r,rowChrome.secondaryText.g,
                          rowChrome.secondaryText.b,rowChrome.secondaryText.a},
                    bounds.x+bounds.width-12);
            }
        }
        text(languageRussian?"A  ЗАПУСТИТЬ     B  НАЗАД":"A  LAUNCH SELECTED     B  BACK",
             282,594,1,BLUE,850);
    }
    if(gSurfaceManager.contains(SurfaceId::Favorites)) {
        favoritesView=favoriteTiles();
        using ListLayout=desknx::ui::ModalListLayout;
        modalCard(230,78,820,544,Color{17,24,36,255},Color{255,255,255,25});
        const auto favoritesHeaderChrome=themeChrome(
            desknx::ui::ThemeChromeRole::LibraryHeader);
        const SDL_Rect favoritesHeaderBounds{250,92,780,60};
        (void)gUiComponents.chromeSurface(
            favoritesHeaderBounds,favoritesHeaderChrome,surfaceOpacity);
        (void)gUiComponents.chromeAccentLine(favoritesHeaderBounds,favoritesHeaderChrome);
        textRole(languageRussian?"ИЗБРАННЫЕ ИГРЫ":"FAVORITE GAMES",
            266,100,desknx::ui::TextRole::Heading,
            Color{favoritesHeaderChrome.primaryText.r,favoritesHeaderChrome.primaryText.g,
                  favoritesHeaderChrome.primaryText.b,favoritesHeaderChrome.primaryText.a},820);
        const auto back=ListLayout::backButton;
        const auto favoritesBackChrome=themeChrome(
            desknx::ui::ThemeChromeRole::SettingsBackButton);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{back.x,back.y,back.width,back.height},
            favoritesBackChrome,surfaceOpacity);
        textRole(languageRussian?"B НАЗАД":"B BACK",
            back.x+10,back.y+8,desknx::ui::TextRole::Body,
            Color{favoritesBackChrome.primaryText.r,favoritesBackChrome.primaryText.g,
                  favoritesBackChrome.primaryText.b,favoritesBackChrome.primaryText.a},
            back.x+back.width-5);
        const auto primary=ListLayout::primaryButton;
        const bool hasFavorites=!favoritesView.empty();
        const auto favoritesPrimaryChrome=themeChrome(
            desknx::ui::ThemeChromeRole::ToolsMenuCard,0,true);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{primary.x,primary.y,primary.width,primary.height},
            favoritesPrimaryChrome,surfaceOpacity);
        textRole(hasFavorites?(languageRussian?"ЗАПУСК":"LAUNCH"):
             (languageRussian?"ОТКРЫТЬ":"LIBRARY"),
             primary.x+10,primary.y+8,desknx::ui::TextRole::Body,
             Color{favoritesPrimaryChrome.primaryText.r,
                   favoritesPrimaryChrome.primaryText.g,
                   favoritesPrimaryChrome.primaryText.b,
                   favoritesPrimaryChrome.primaryText.a},
             primary.x+primary.width-6);
        if(!hasFavorites) {
            textRole(favoriteTitleIds.empty()
                 ?(languageRussian?"ЗДЕСЬ ПОКА НЕТ ИЗБРАННОГО":"NO FAVORITES YET")
                 :(languageRussian?"ИЗБРАННЫЕ ИГРЫ ПОКА НЕ НАЙДЕНЫ В КАТАЛОГЕ":
                   "FAVORITES ARE NOT IN THE CURRENT CATALOGUE"),
                 310,241,desknx::ui::TextRole::Body,WHITE,970);
            textRole(languageRussian?"ОТКРОЙТЕ БИБЛИОТЕКУ И ОТМЕТЬТЕ ИГРЫ ЗВЁЗДОЧКОЙ":
                 "OPEN THE LIBRARY AND MARK GAMES WITH THE STAR",310,276,
                 desknx::ui::TextRole::Body,MUTED,970);
            text(languageRussian?"A  ОТКРЫТЬ БИБЛИОТЕКУ     B  НАЗАД":
                 "A  OPEN LIBRARY     B  BACK",282,594,1,BLUE,850);
        } else {
            favoritesIndex=std::max(0,std::min(favoritesIndex,
                static_cast<int>(favoritesView.size())-1));
            favoritesOffset=ListLayout::offsetForSelection(favoritesIndex,favoritesOffset,
                static_cast<int>(favoritesView.size()));
            const int visible=ListLayout::visibleCount(
                static_cast<int>(favoritesView.size()),favoritesOffset);
            for(int row=0;row<visible;++row) {
                const int index=favoritesOffset+row;
                const auto& game=favoritesView[static_cast<std::size_t>(index)];
                const auto bounds=ListLayout::row(row);
                const bool selectedRow=index==favoritesIndex;
                const auto rowChrome=themeChrome(
                    desknx::ui::ThemeChromeRole::SettingsRow,0,selectedRow);
                (void)gUiComponents.chromeSurface(
                    SDL_Rect{bounds.x,bounds.y+2,bounds.width,bounds.height-4},
                    rowChrome,surfaceOpacity);
                drawTileIcon(game,bounds.x+12,bounds.y+8,28,selectedRow);
                const auto remove=ListLayout::favoriteRemoveTarget(row);
                textRole(game.title,bounds.x+58,bounds.y+8,
                    desknx::ui::TextRole::Body,
                    Color{rowChrome.primaryText.r,rowChrome.primaryText.g,
                          rowChrome.primaryText.b,rowChrome.primaryText.a},
                    remove.x-8);
                const auto removeChrome=themeChrome(
                    desknx::ui::ThemeChromeRole::DialogDestructiveAction,0,false);
                (void)gUiComponents.chromeSurface(
                    SDL_Rect{remove.x+4,remove.y+4,remove.width-8,remove.height-8},
                    removeChrome,surfaceOpacity);
                drawSystemIcon(desknx::ui::IconId::StarFilled,
                    remove.x+12,remove.y+12,20,
                    Color{removeChrome.icon.r,removeChrome.icon.g,
                          removeChrome.icon.b,removeChrome.icon.a});
            }
            text(std::to_string(favoritesView.size())+
                 (languageRussian?"  ИЗБРАННЫХ ИГР":"  FAVORITES SAVED"),
                 282,594,1,BLUE,540);
            text(languageRussian?"A  ЗАПУСТИТЬ     MINUS  УБРАТЬ ИЗ ИЗБРАННОГО":
                 "A  LAUNCH     MINUS  REMOVE FROM FAVORITES",560,594,1,BLUE,1120);
        }
    }
    if(gSurfaceManager.contains(SurfaceId::WidgetEditor)) {
        Tile* tile=selectedWidgetTile();
        if(!tile)widgetEditorOpen=false;
        else {
            const auto config=widgetConfig(*tile);
            const std::string sizeValue=std::to_string(tile->w)+" x "+std::to_string(tile->h);
            const std::string refreshValue=std::to_string(config.refreshSeconds)+" SEC";
            const std::string itemValue=std::to_string(config.itemCount)+" ITEMS";
            const int optionCount=widgetEditorRowCount(tile->kind)-5;
            const int refreshRow=2+optionCount;
            const int itemCountRow=refreshRow+1;
            const int finishRow=itemCountRow+1;
            std::string values[8]{};
            values[0]=sizeValue;
            values[1]=widgetEditorStyleLabel(tile->kind,config.style);
            for(int bit=0;bit<optionCount;++bit)
                values[2+bit]=desknx::widgets::enabled(config,
                    static_cast<unsigned>(bit))?"ON":"OFF";
            values[refreshRow]=refreshValue;
            values[itemCountRow]=itemValue;
            values[finishRow]="DONE";
            const int rowCount=widgetEditorRowCount(tile->kind);
    
            modalCard(260,82,760,548,Color{17,24,36,255},Color{255,255,255,28});
            text("WIDGET EDITOR",300,110,3,WHITE,970);
            text(typeName(widgetEditorKind)+"  /  CHANGES SAVE AUTOMATICALLY",
                 302,150,1,MUTED,970);
            const auto closeButton=desknx::ui::WidgetEditorLayout::closeButton();
            const auto widgetEditorBackChrome=themeChrome(
                desknx::ui::ThemeChromeRole::SettingsBackButton);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{closeButton.x,closeButton.y,
                         closeButton.width,closeButton.height},
                widgetEditorBackChrome,surfaceOpacity);
            textRole("B BACK",closeButton.x+10,closeButton.y+8,
                desknx::ui::TextRole::Body,
                Color{widgetEditorBackChrome.primaryText.r,
                      widgetEditorBackChrome.primaryText.g,
                      widgetEditorBackChrome.primaryText.b,
                      widgetEditorBackChrome.primaryText.a},
                closeButton.x+closeButton.width-6);
            for(int row=0;row<rowCount;++row) {
                const auto rowBounds=desknx::ui::WidgetEditorLayout::row(row);
                const int y=rowBounds.y;
                const bool selected=row==widgetEditorRow;
                const auto rowChrome=themeChrome(
                    desknx::ui::ThemeChromeRole::SettingsRow,0,selected);
                (void)gUiComponents.chromeSurface(
                    SDL_Rect{rowBounds.x,rowBounds.y,rowBounds.width,rowBounds.height},
                    rowChrome,surfaceOpacity);
                std::string label;
                if(row==0)label="SIZE";
                else if(row==1)label="STYLE";
                else if(row>=2&&row<2+optionCount)
                    label=widgetEditorDataLabel(static_cast<unsigned>(row-2));
                else if(row==refreshRow)label="REFRESH RATE";
                else if(row==itemCountRow)label="ITEM COUNT";
                else label="FINISH";
                textRole(label,316,y+9,desknx::ui::TextRole::Body,
                    Color{rowChrome.primaryText.r,rowChrome.primaryText.g,
                          rowChrome.primaryText.b,rowChrome.primaryText.a},660);
                const Color valueColor=selected
                    ?Color{rowChrome.primaryText.r,rowChrome.primaryText.g,
                           rowChrome.primaryText.b,rowChrome.primaryText.a}
                    :Color{rowChrome.accent.r,rowChrome.accent.g,
                           rowChrome.accent.b,rowChrome.accent.a};
                textRole(values[row],700,y+9,desknx::ui::TextRole::Body,
                    valueColor,876);
                if(row<finishRow) {
                    const auto decrease=desknx::ui::WidgetEditorLayout::decrementButton(row);
                    const auto increase=desknx::ui::WidgetEditorLayout::incrementButton(row);
                    const auto adjustChrome=themeChrome(
                        desknx::ui::ThemeChromeRole::LibraryToolbarChip,0,selected);
                    (void)gUiComponents.chromeSurface(
                        SDL_Rect{decrease.x,decrease.y,decrease.width,decrease.height},
                        adjustChrome,surfaceOpacity);
                    textRole("−",decrease.x+12,decrease.y+4,
                        desknx::ui::TextRole::Body,
                        Color{adjustChrome.primaryText.r,adjustChrome.primaryText.g,
                              adjustChrome.primaryText.b,adjustChrome.primaryText.a},
                        decrease.x+decrease.width-2);
                    (void)gUiComponents.chromeSurface(
                        SDL_Rect{increase.x,increase.y,increase.width,increase.height},
                        adjustChrome,surfaceOpacity);
                    textRole("+",increase.x+12,increase.y+4,
                        desknx::ui::TextRole::Body,
                        Color{adjustChrome.primaryText.r,adjustChrome.primaryText.g,
                              adjustChrome.primaryText.b,adjustChrome.primaryText.a},
                        increase.x+increase.width-2);
                }
            }
            text("UP / DOWN  ROW     LEFT / RIGHT  CHANGE     A  APPLY",
                 302,600,1,BLUE,970);
        }
    }
    if(gSurfaceManager.contains(SurfaceId::SystemMenu)) {
        using ToolLayout=desknx::ui::ToolsMenuLayout;
        modalCard(110,104,1060,512,Color{17,24,36,255},Color{255,255,255,25});
        textRole(languageRussian?"ИНСТРУМЕНТЫ":"TOOLS",146,130,
            desknx::ui::TextRole::Heading,WHITE,1020);
        textBlock(languageRussian?"Библиотека, недавние приложения, избранное и системные действия.":
             "Library, recent apps, favorites and system actions.",
             148,168,desknx::ui::TextRole::Caption,MUTED,1020);
        struct SystemTool { desknx::ui::IconId icon; const char* title; const char* subtitle; };
        const SystemTool tools[]={
            {desknx::ui::IconId::Library,languageRussian?"БИБЛИОТЕКА":"APP LIBRARY",
             languageRussian?"ИГРЫ И HOMEBREW":"GAMES & HOMEBREW"},
            {desknx::ui::IconId::Recent,languageRussian?"НЕДАВНИЕ":"RECENT",
             languageRussian?"ПОСЛЕДНИЕ ЗАПУСКИ":"RECENT LAUNCHES"},
            {desknx::ui::IconId::Power,languageRussian?"ПИТАНИЕ":"POWER",
             languageRussian?"СОН, ПЕРЕЗАПУСК":"SLEEP, REBOOT, SHUTDOWN"},
            {desknx::ui::IconId::Home,languageRussian?"РЕДАКТИРОВАТЬ":"ARRANGE MODE",
             languageRussian?"ПЛИТКИ И ИХ РАЗМЕР":"MOVE / RESIZE TILES"},
            {desknx::ui::IconId::Sliders,languageRussian?"ВИДЖЕТЫ":"WIDGETS",
             languageRussian?"ДОБАВИТЬ И НАСТРОИТЬ":"ADD / CONFIGURE"},
            {desknx::ui::IconId::Network,languageRussian?"БЫСТРЫЕ НАСТРОЙКИ":"QUICK SETTINGS",
             languageRussian?"СЕТЬ, ЗВУК, ЯРКОСТЬ":"NETWORK, SOUND, BRIGHTNESS"},
            {desknx::ui::IconId::Heart,languageRussian?"ИЗБРАННОЕ":"FAVORITES",
             languageRussian?"СОХРАНЁННЫЕ ИГРЫ":"SAVED GAMES"},
            {desknx::ui::IconId::Monitor,languageRussian?"ДИАГНОСТИКА":"DIAGNOSTICS",
             languageRussian?"СОСТОЯНИЕ СИСТЕМЫ":"SYSTEM STATUS & METRICS"}
        };
        for(int index=0;index<ToolLayout::CardCount;++index) {
            const auto& item=tools[index];
            const auto bounds=ToolLayout::card(index);
            const bool selected=systemMenuIndex==index;
            const auto cardChrome=themeChrome(
                desknx::ui::ThemeChromeRole::ToolsMenuCard,0,selected);
            const auto badgeChrome=themeChrome(
                desknx::ui::ThemeChromeRole::ToolsMenuIconBadge,0,selected);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{bounds.x,bounds.y,bounds.width,bounds.height},
                cardChrome,surfaceOpacity);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{bounds.x+12,bounds.y+14,54,54},
                badgeChrome,surfaceOpacity);
            drawSystemIcon(item.icon,bounds.x+23,bounds.y+25,32,
                Color{badgeChrome.icon.r,badgeChrome.icon.g,
                      badgeChrome.icon.b,badgeChrome.icon.a});
            textRole(item.title,bounds.x+76,bounds.y+18,
                desknx::ui::TextRole::Body,
                Color{cardChrome.primaryText.r,cardChrome.primaryText.g,
                      cardChrome.primaryText.b,cardChrome.primaryText.a},
                bounds.x+bounds.width-10);
            text(item.subtitle,bounds.x+14,bounds.y+90,1,
                Color{cardChrome.secondaryText.r,cardChrome.secondaryText.g,
                      cardChrome.secondaryText.b,cardChrome.secondaryText.a},
                bounds.x+bounds.width-10);
        }
        const auto back=ToolLayout::backButton;
        const auto backChrome=themeChrome(
            desknx::ui::ThemeChromeRole::ToolsMenuBackButton);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{back.x,back.y,back.width,back.height},backChrome,surfaceOpacity);
        textRole(languageRussian?"B НАЗАД":"B BACK",back.x+14,back.y+10,
            desknx::ui::TextRole::Body,
            Color{backChrome.primaryText.r,backChrome.primaryText.g,
                  backChrome.primaryText.b,backChrome.primaryText.a},
            back.x+back.width-6);
        text(languageRussian?"L3 ИНСТРУМЕНТЫ     A ВЫБРАТЬ     КАСАНИЕ — ОТКРЫТЬ":
             "L3 OPEN TOOLS     A SELECT     TOUCH A CARD",
             148,568,1,BLUE,1120);
    }
    if(gSurfaceManager.contains(SurfaceId::LauncherSettings)) {
        using SettingsLayout=desknx::ui::SettingsCategoryLayout;
        const int category=std::max(0,std::min(SettingsLayout::CategoryCount-1,
            appSettingsCategory));
        const int categoryCount=SettingsLayout::itemCount(category);
        int selectedLocal=SettingsLayout::localIndex(category,appSettingsIndex);
        if(selectedLocal<0)selectedLocal=0;
        selectedLocal=std::max(0,std::min(categoryCount-1,selectedLocal));
        appSettingsIndex=SettingsLayout::settingIndex(category,selectedLocal);
        appSettingsOffset=SettingsLayout::offsetForSelection(
            selectedLocal,appSettingsOffset,category);
        const auto& settingsTokens=gUiComponents.themeTokens();
        const Color settingsPrimary{settingsTokens.textPrimary.r,settingsTokens.textPrimary.g,
            settingsTokens.textPrimary.b,settingsTokens.textPrimary.a};
        const Color settingsSecondary{settingsTokens.textSecondary.r,settingsTokens.textSecondary.g,
            settingsTokens.textSecondary.b,settingsTokens.textSecondary.a};
        const Color settingsAccent{settingsTokens.accent.r,settingsTokens.accent.g,
            settingsTokens.accent.b,settingsTokens.accent.a};

        modalCard(200,38,880,644,Color{17,24,36,255},Color{255,255,255,42});
        textRole(languageRussian?"НАСТРОЙКИ DESKNX":"DESKNX SETTINGS",
            244,68,desknx::ui::TextRole::Heading,settingsPrimary,900);
        textRole(languageRussian?"КАТЕГОРИИ НАСТРОЕК":"SETTINGS CATEGORIES",
            246,108,desknx::ui::TextRole::Body,settingsSecondary,890);
        const auto back=SettingsLayout::backButton;
        const auto backChrome=themeChrome(
            desknx::ui::ThemeChromeRole::SettingsBackButton);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{back.x,back.y,back.width,back.height},backChrome,surfaceOpacity);
        textRole(languageRussian?"B НАЗАД":"B BACK",back.x+16,back.y+13,
            desknx::ui::TextRole::Body,
            Color{backChrome.primaryText.r,backChrome.primaryText.g,
                  backChrome.primaryText.b,backChrome.primaryText.a},
            back.x+back.width-8);

        const char* categoryNamesRu[]={"ОФОРМЛЕНИЕ","РАБОЧИЕ СТОЛЫ","БИБЛИОТЕКА","СИСТЕМА"};
        const char* categoryNamesEn[]={"APPEARANCE","WORKSPACES","LIBRARY","SYSTEM"};
        const char* categoryNavRu[]={"ТЕМА","СТОЛЫ","ИГРЫ","СИСТЕМА"};
        const char* categoryNavEn[]={"THEME","DESKTOPS","LIBRARY","SYSTEM"};
        const char* categoryHintsRu[]={"ТЕМА И ЗНАЧКИ","ПЛИТКИ",
            "ИГРЫ И ОБЛОЖКИ","ЯЗЫК И СТАТУС"};
        const char* categoryHintsEn[]={"THEME & ICONS","TILES",
            "GAMES & ART","LANGUAGE"};
        const desknx::ui::IconId categoryIcons[]={
            desknx::ui::IconId::Settings,desknx::ui::IconId::Home,
            desknx::ui::IconId::Library,desknx::ui::IconId::Monitor
        };
        for(int index=0;index<SettingsLayout::CategoryCount;++index) {
            const auto bounds=SettingsLayout::categoryTab(index);
            const bool selected=index==category;
            const auto categoryChrome=themeChrome(
                desknx::ui::ThemeChromeRole::SettingsCategory,0,selected);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{bounds.x,bounds.y,bounds.width,bounds.height},
                categoryChrome,surfaceOpacity);
            const Color categoryIcon{categoryChrome.icon.r,categoryChrome.icon.g,
                categoryChrome.icon.b,categoryChrome.icon.a};
            const Color categoryPrimary{categoryChrome.primaryText.r,
                categoryChrome.primaryText.g,categoryChrome.primaryText.b,
                categoryChrome.primaryText.a};
            const Color categorySecondary{categoryChrome.secondaryText.r,
                categoryChrome.secondaryText.g,categoryChrome.secondaryText.b,
                categoryChrome.secondaryText.a};
            drawSystemIcon(categoryIcons[index],bounds.x+12,bounds.y+20,30,
                categoryIcon);
            textRole(languageRussian?categoryNavRu[index]:categoryNavEn[index],
                bounds.x+52,bounds.y+10,desknx::ui::TextRole::Body,
                categoryPrimary,bounds.x+bounds.width-8);
            text(languageRussian?categoryHintsRu[index]:categoryHintsEn[index],
                bounds.x+52,bounds.y+39,1,categorySecondary,bounds.x+bounds.width-8);
        }

        const char* categoryDescriptionsRu[]={
            "ОБОИ, ТЕМА И ВИЗУАЛЬНЫЕ ЭФФЕКТЫ",
            "РАБОЧИЕ СТОЛЫ, ПЛИТКИ И ВИДЖЕТЫ",
            "СКАНИРОВАНИЕ И ОБЛОЖКИ ИГР",
            "ЯЗЫК, ДИАГНОСТИКА И СБРОС ОФОРМЛЕНИЯ"
        };
        const char* categoryDescriptionsEn[]={
            "GLOBAL LAUNCHER APPEARANCE AND MOTION",
            "WORKSPACES, TILES AND WIDGETS",
            "LIBRARY SCANNING AND GAME ARTWORK",
            "LANGUAGE, DIAGNOSTICS AND APPEARANCE RESET"
        };
        textRole(languageRussian?categoryNamesRu[category]:categoryNamesEn[category],
            424,122,desknx::ui::TextRole::Subheading,settingsPrimary,1028);
        textRole(languageRussian?categoryDescriptionsRu[category]:categoryDescriptionsEn[category],
            426,147,desknx::ui::TextRole::Body,settingsSecondary,1028);

        const char* actionsEn[]={
            "GLOBAL WALLPAPER","CUSTOM FONT","ICON PACK","THEME","ACCENT COLOUR",
            "STEAMGRIDDB API KEY","ADD WIDGET","WORKSPACE MANAGEMENT","ARRANGE MODE",
            "RESCAN LIBRARY","RESET APPEARANCE","LANGUAGE","ICON STYLE",
            "RUNTIME DIAGNOSTICS","HEADER STYLE","DOCK STYLE","SURFACE OPACITY",
            "SELECTION EFFECT","MOTION MODE","CURRENT WORKSPACE"
        };
        const char* actionsRu[]={
            "ОБОИ ЛАУНЧЕРА","ПОЛЬЗОВАТЕЛЬСКИЙ ШРИФТ","НАБОР ЗНАЧКОВ","ТЕМА",
            "ЦВЕТ АКЦЕНТА","КЛЮЧ STEAMGRIDDB","ДОБАВИТЬ ВИДЖЕТ",
            "УПРАВЛЕНИЕ РАБОЧИМИ СТОЛАМИ","РЕЖИМ РЕДАКТИРОВАНИЯ",
            "ОБНОВИТЬ БИБЛИОТЕКУ","СБРОСИТЬ ОФОРМЛЕНИЕ","ЯЗЫК",
            "СТИЛЬ ЗНАЧКОВ","ДИАГНОСТИКА","СТИЛЬ ШАПКИ","СТИЛЬ ДОКА",
            "ПРОЗРАЧНОСТЬ","ЭФФЕКТ ВЫДЕЛЕНИЯ","РЕЖИМ АНИМАЦИИ",
            "ТЕКУЩИЙ РАБОЧИЙ СТОЛ"
        };
        const char* iconStylesEn[]={"CLEAN SVG","SOFT SVG","SVG BADGE"};
        const char* iconStylesRu[]={"ЧИСТЫЕ SVG","МЯГКИЕ SVG","SVG С ПОДЛОЖКОЙ"};
        const char* motionModesEn[]={"FULL","REDUCED","LOW POWER"};
        const char* motionModesRu[]={"ПОЛНЫЙ","СНИЖЕННЫЙ","ЭКОНОМИЯ"};
        auto valueForSetting=[&](int setting)->std::string {
            switch(setting) {
                case 0:return wallpaperPath.empty()
                    ?(languageRussian?"СИСТЕМНЫЕ":"SYSTEM DEFAULT")
                    :(languageRussian?"СВОИ ОБОИ":"CUSTOM WALLPAPER");
                case 1:return fontPath.empty()
                    ?(languageRussian?"СТАНДАРТНЫЙ":"DEFAULT FONT")
                    :(languageRussian?"СВОЙ ШРИФТ":"CUSTOM FONT");
                case 2:return iconPackPath.empty()
                    ?(languageRussian?"ВСТРОЕННЫЙ":"BUILT-IN")
                    :(languageRussian?"СВОЙ НАБОР":"CUSTOM PACK");
                case 3:return themeName(themeIndex);
                case 4:return accentColorName(accentColorIndex);
                case 5:return steamGridDbApiKey.empty()
                    ?(languageRussian?"НЕ НАСТРОЕН":"NOT CONFIGURED")
                    :(languageRussian?"НАСТРОЕН":"CONFIGURED");
                case 6:return languageRussian?"ВЫБРАТЬ":"OPEN PICKER";
                case 7:return languageRussian?"ОТКРЫТЬ МЕНЮ":"OPEN MENU";
                case 8:return editing
                    ?(languageRussian?"ВКЛЮЧЁН":"ENABLED")
                    :(languageRussian?"ВЫКЛЮЧЕН":"DISABLED");
                case 9:
                    if(!catalogReadyNow&&!catalogCompleteNow)
                        return languageRussian?"ЗАПУСК":"INITIALIZING";
                    if(!catalogueNsAvailableNow)
                        return languageRussian?"СЛУЖБА НЕДОСТУПНА":"SERVICE OFFLINE";
                    return languageRussian?"ГОТОВО":"READY";
                case 10:return languageRussian?"ТРЕБУЕТ ПОДТВЕРЖДЕНИЯ":"CONFIRM REQUIRED";
                case 11:return languageRussian?"РУССКИЙ":"ENGLISH";
                case 12:return languageRussian
                    ?iconStylesRu[static_cast<std::size_t>(iconStyle)]
                    :iconStylesEn[static_cast<std::size_t>(iconStyle)];
                case 13:return languageRussian?"ОТКРЫТЬ":"OPEN";
                case 14:return languageRussian
                    ?(themeDesign.classicChrome?"КЛАССИЧЕСКАЯ":"ТЕХНИЧЕСКАЯ")
                    :(themeDesign.classicChrome?"CLASSIC CHROME":"TECHNICAL RAIL");
                case 15:return languageRussian
                    ?(themeDesign.classicChrome?"КЛАССИЧЕСКАЯ":"СЕГМЕНТИРОВАННЫЙ")
                    :(themeDesign.classicChrome?"CLASSIC TASKBAR":"SEGMENTED DOCK");
                case 16:return themeDesign.classicChrome
                    ?(languageRussian?"ФИКСИРОВАНО":"FIXED")
                    :std::to_string(surfaceOpacity*100/255)+"%";
                case 17:return selectionStyleName(selectionStyle);
                case 18: {
                    const int index=std::max(0,std::min(2,
                        static_cast<int>(gMotionController.mode())));
                    return languageRussian?motionModesRu[index]:motionModesEn[index];
                }
                case 19:
                    if(deskIndex<0||deskIndex>=static_cast<int>(desks.size()))
                        return languageRussian?"НЕДОСТУПЕН":"UNAVAILABLE";
                    return desks[static_cast<std::size_t>(deskIndex)].name;
                default:return {};
            }
        };
        for(int row=0;row<SettingsLayout::VisibleRows;++row) {
            const int local=appSettingsOffset+row;
            if(local>=categoryCount)break;
            const int setting=SettingsLayout::settingIndex(category,local);
            const auto bounds=SettingsLayout::row(row);
            const bool selected=local==selectedLocal;
            const bool themeOwned=(setting==14||setting==15||
                (setting==16&&themeDesign.classicChrome));
            const bool destructive=setting==10;
            const auto rowChrome=themeChrome(
                desknx::ui::ThemeChromeRole::SettingsRow,0,selected);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{bounds.x,bounds.y,bounds.width,bounds.height},
                rowChrome,surfaceOpacity);
            const auto& themeColors=gUiComponents.themeTokens();
            const Color danger{themeColors.danger.r,themeColors.danger.g,
                themeColors.danger.b,themeColors.danger.a};
            const Color rowPrimary{rowChrome.primaryText.r,rowChrome.primaryText.g,
                rowChrome.primaryText.b,rowChrome.primaryText.a};
            const Color rowSecondary{rowChrome.secondaryText.r,rowChrome.secondaryText.g,
                rowChrome.secondaryText.b,rowChrome.secondaryText.a};
            const Color rowAccent{rowChrome.accent.r,rowChrome.accent.g,
                rowChrome.accent.b,rowChrome.accent.a};
            if(destructive)
                roundRect(bounds.x+2,bounds.y+2,4,bounds.height-4,2,danger);
            textRole(languageRussian?actionsRu[setting]:actionsEn[setting],
                bounds.x+16,bounds.y+10,desknx::ui::TextRole::Body,
                destructive?danger:rowPrimary,bounds.x+284);
            const std::string value=valueForSetting(setting);
            textRole(value,bounds.x+302,bounds.y+10,
                desknx::ui::TextRole::Body,
                destructive?danger:(themeOwned?rowSecondary:
                    (selected?rowAccent:rowPrimary)),
                SettingsLayout::ValueTextRight);
            if(setting==19) {
                const auto& accent=rowChrome.accent;
                text(">",1002,bounds.y+13,2,
                    Color{accent.r,accent.g,accent.b,accent.a},1028);
            }
            if(SettingsLayout::hasCarousel(setting,themeIndex)) {
                const auto previous=SettingsLayout::decrementButton(row);
                const auto next=SettingsLayout::incrementButton(row);
                uiButton(previous.x,previous.y,previous.width,previous.height,8,
                    desknx::ui::ButtonVariant::Chip,Color{34,46,64,255},
                    Color{255,255,255,18},false,selected,BLUE);
                uiButton(next.x,next.y,next.width,next.height,8,
                    desknx::ui::ButtonVariant::Chip,Color{34,46,64,255},
                    Color{255,255,255,18},false,selected,BLUE);
                const Color arrowColor=selected?settingsAccent:settingsSecondary;
                text("<",previous.x+14,previous.y+12,2,arrowColor,
                     previous.x+previous.width-3);
                text(">",next.x+14,next.y+12,2,arrowColor,
                     next.x+next.width-3);
            }
        }

        std::string statusLine;
        if(category==static_cast<int>(desknx::ui::SettingsCategory::LibraryArtwork)) {
            if(!catalogReadyNow&&!catalogCompleteNow)statusLine=
                languageRussian?"БИБЛИОТЕКА ЗАГРУЖАЕТСЯ":"LIBRARY INITIALIZING";
            else if(!catalogueNsAvailableNow)statusLine=
                languageRussian?"СЛУЖБА ИГР НЕДОСТУПНА":"GAME SERVICE OFFLINE";
            else statusLine=languageRussian?"БИБЛИОТЕКА ГОТОВА":"LIBRARY READY";
        } else if(category==static_cast<int>(desknx::ui::SettingsCategory::Workspace)) {
            const std::string activeName=
                deskIndex>=0&&deskIndex<static_cast<int>(desks.size())
                    ?desks[static_cast<std::size_t>(deskIndex)].name
                    :(languageRussian?"НЕДОСТУПЕН":"UNAVAILABLE");
            statusLine=(languageRussian?"АКТИВЕН: ":"ACTIVE: ")+activeName+" / "+
                std::to_string(desks.size())+
                (languageRussian?" РАБОЧИХ СТОЛОВ":" WORKSPACES");
        } else if(category==static_cast<int>(desknx::ui::SettingsCategory::Appearance)) {
            statusLine=languageRussian?"НАСТРОЙКИ ОФОРМЛЕНИЯ":"APPEARANCE OPTIONS";
        } else {
            statusLine=languageRussian?"ЯЗЫК И ОБСЛУЖИВАНИЕ":"LANGUAGE AND MAINTENANCE";
        }
        text(statusLine,426,574,1,settingsSecondary,780);
        text((languageRussian?"ПУНКТЫ ":"ITEMS ")+std::to_string(selectedLocal+1)+"–"+
             std::to_string(std::min(categoryCount,appSettingsOffset+SettingsLayout::VisibleRows))+
             " / "+std::to_string(categoryCount),
             820,574,1,settingsSecondary,1032);
        text(languageRussian
                ?"L/R КАТЕГОРИЯ   ↑/↓ ВЫБОР   ←/→ ЗНАЧЕНИЕ   A ОТКРЫТЬ   B НАЗАД"
                :"L/R CATEGORY   UP/DOWN SELECT   LEFT/RIGHT CHANGE   A OPEN   B BACK",
            426,620,1,settingsAccent,1036);
    }
    if(gSurfaceManager.contains(SurfaceId::Diagnostics)) {
        refreshDiagnosticsSnapshot();
        const auto iconStats=gIconCache.stats();
        const auto backgroundStats=gWorkspaceBackgroundCache.stats();
        const auto fontStats=gFontRenderer.lastFrameStats();
        const bool localNetworkFresh=quickSettingsSnapshotLoaded&&quickSettingsSnapshotTick!=0&&
            static_cast<Uint32>(SDL_GetTicks()-quickSettingsSnapshotTick)<=15000;
        bool ready=false,complete=false,truncated=false,nsAvailable=false,catalogueStale=false;
        std::uint32_t nsError=0;
        size_t games=0,nros=0;
        readCatalogueState(ready,complete,truncated,&nsAvailable,&nsError,
                           &games,&nros,&catalogueStale);

        const auto& layout=desknx::ui::DiagnosticsLayout{};
        const auto& diagnosticsTokens=gUiComponents.themeTokens();
        const Color diagnosticsPrimary{diagnosticsTokens.textPrimary.r,diagnosticsTokens.textPrimary.g,
            diagnosticsTokens.textPrimary.b,diagnosticsTokens.textPrimary.a};
        const Color diagnosticsSecondary{diagnosticsTokens.textSecondary.r,
            diagnosticsTokens.textSecondary.g,diagnosticsTokens.textSecondary.b,
            diagnosticsTokens.textSecondary.a};
        const Color diagnosticsAccent{diagnosticsTokens.accent.r,diagnosticsTokens.accent.g,
            diagnosticsTokens.accent.b,diagnosticsTokens.accent.a};
        const Color okColor{diagnosticsTokens.success.r,diagnosticsTokens.success.g,
            diagnosticsTokens.success.b,diagnosticsTokens.success.a};
        const Color warnColor{diagnosticsTokens.warning.r,diagnosticsTokens.warning.g,
            diagnosticsTokens.warning.b,diagnosticsTokens.warning.a};
        const Color badColor{diagnosticsTokens.danger.r,diagnosticsTokens.danger.g,
            diagnosticsTokens.danger.b,diagnosticsTokens.danger.a};
        const auto diagnosticsMetricChrome=themeChrome(
            desknx::ui::ThemeChromeRole::WidgetMetricSurface);
        auto diagnosticsCard=[&](int x,int y,int width,int height) {
            const SDL_Rect bounds{x,y,width,height};
            if(!gUiComponents.chromeSurface(bounds,diagnosticsMetricChrome,surfaceOpacity))
                softCard(x,y,width,height,
                    Color{diagnosticsMetricChrome.fill.r,diagnosticsMetricChrome.fill.g,
                          diagnosticsMetricChrome.fill.b,diagnosticsMetricChrome.fill.a},
                    Color{diagnosticsMetricChrome.edge.r,diagnosticsMetricChrome.edge.g,
                          diagnosticsMetricChrome.edge.b,diagnosticsMetricChrome.edge.a});
        };
        modalCard(layout.surface.x,layout.surface.y,layout.surface.width,layout.surface.height,
            Color{17,24,36,255},Color{255,255,255,35});
        textRole((languageRussian?"ДИАГНОСТИКА СИСТЕМЫ":"RUNTIME DIAGNOSTICS"),158,72,desknx::ui::TextRole::Heading,diagnosticsPrimary,820);
        const auto diagnosticsBackChrome=themeChrome(
            desknx::ui::ThemeChromeRole::SettingsBackButton);
        const auto diagnosticsRefreshChrome=themeChrome(
            desknx::ui::ThemeChromeRole::LibraryToolbarChip);
        const SDL_Rect diagnosticsBackBounds{layout.backButton.x,layout.backButton.y,
            layout.backButton.width,layout.backButton.height};
        const SDL_Rect diagnosticsRefreshBounds{layout.refreshButton.x,layout.refreshButton.y,
            layout.refreshButton.width,layout.refreshButton.height};
        (void)gUiComponents.chromeSurface(
            diagnosticsBackBounds,diagnosticsBackChrome,surfaceOpacity);
        (void)gUiComponents.chromeSurface(
            diagnosticsRefreshBounds,diagnosticsRefreshChrome,surfaceOpacity);
        textRole((languageRussian?"B НАЗАД":"B BACK"),layout.backButton.x+10,layout.backButton.y+12,
            desknx::ui::TextRole::Body,
            Color{diagnosticsBackChrome.primaryText.r,
                  diagnosticsBackChrome.primaryText.g,
                  diagnosticsBackChrome.primaryText.b,
                  diagnosticsBackChrome.primaryText.a},
            layout.backButton.x+layout.backButton.width-6);
        textRole((languageRussian?"X / A ОБНОВИТЬ":"X / A REFRESH"),layout.refreshButton.x+18,layout.refreshButton.y+12,
            desknx::ui::TextRole::Body,
            Color{diagnosticsRefreshChrome.primaryText.r,
                  diagnosticsRefreshChrome.primaryText.g,
                  diagnosticsRefreshChrome.primaryText.b,
                  diagnosticsRefreshChrome.primaryText.a},
            layout.refreshButton.x+layout.refreshButton.width-6);
        // Storage and catalogue/cache health.
        diagnosticsCard(152,126,452,132);
        text((languageRussian?"SD-КАРТА":"SD CARD"),176,146,2,WHITE,580);
        text(sdMounted?(storageStatsAvailable
                ?(storageStatsFresh?"MOUNTED / READABLE":"MOUNTED / STATS STALE")
                :"MOUNTED / SPACE UNKNOWN"):"NOT MOUNTED",
             176,178,1,sdMounted?okColor:badColor,580);
        if(storageStatsAvailable) {
            char storageText[96]{};
            std::snprintf(storageText,sizeof(storageText),"FREE %.1f GB  /  TOTAL %.1f GB",
                static_cast<double>(sdFreeBytes)/(1024.0*1024.0*1024.0),
                static_cast<double>(sdTotalBytes)/(1024.0*1024.0*1024.0));
            text(storageText,176,202,1,diagnosticsSecondary,580);
        }
        char cacheText[96]{};
        std::snprintf(cacheText,sizeof(cacheText),"CACHE FILES %zu  /  %.2f MB",
            diagnosticsCacheFiles,
            static_cast<double>(diagnosticsCacheBytes)/(1024.0*1024.0));
        text(cacheText,176,226,1,diagnosticsAccent,580);

        diagnosticsCard(628,126,452,132);
        text((languageRussian?"ЛОКАЛЬНАЯ СЕТЬ":"LOCAL NETWORK"),652,146,2,WHITE,1050);
        text(localNetworkFresh?quickNetworkStatus:
             (languageRussian?"НЕТ СВЕЖЕГО СНИМКА":"NO FRESH SNAPSHOT"),
             652,178,1,localNetworkFresh?(quickInternetConnected?okColor:warnColor):MUTED,1050);
        char networkText[96]{};
        std::snprintf(networkText,sizeof(networkText),"WI-FI %s  /  INTERNET %s",
            quickWifiAvailable?(quickWifiEnabled?"ON":"OFF"):"N/A",
            quickInternetAvailable?(quickInternetConnected?"CONNECTED":"DISCONNECTED"):"UNKNOWN");
        text(localNetworkFresh?networkText:(languageRussian?"СОСТОЯНИЕ НЕИЗВЕСТНО":"STATE UNKNOWN"),
             652,202,1,diagnosticsSecondary,1050);
        text(quickSettingsSnapshotLoaded?quickNetworkStatus:
             (languageRussian?"СЕТЬ НЕДОСТУПНА":"NETWORK UNAVAILABLE"),652,226,1,diagnosticsAccent,1050);

        diagnosticsCard(152,278,452,132);
        text((languageRussian?"КАТАЛОГ ПРИЛОЖЕНИЙ":"APPLICATION CATALOGUE"),176,298,2,WHITE,580);
        char catalogueText[112]{};
        std::snprintf(catalogueText,sizeof(catalogueText),
            "%s  /  %s  /  %zu GAMES  /  %zu HOMEBREW",
            ready?"READY":"SEEDING",complete?"COMPLETE":"SCANNING",games,nros);
        text(catalogueText,176,330,1,nsAvailable?okColor:warnColor,580);
        char nsText[64]{};
        std::snprintf(nsText,sizeof(nsText),"NS %s  /  RC 0X%08X  /  TRUNCATED %s",
            nsAvailable?"ONLINE":"OFFLINE",static_cast<unsigned int>(nsError),
            truncated?"YES":"NO");
        text(nsText,176,356,1,diagnosticsSecondary,580);
        text(catalogueStale?"LAST GOOD SNAPSHOT RETAINED - RESCAN REQUIRED":
                             "INCREMENTAL METADATA CACHE ACTIVE",
             176,382,1,catalogueStale?warnColor:BLUE,580);

        diagnosticsCard(628,278,452,160);
        text((languageRussian?"КЭШ ИЗОБРАЖЕНИЙ / GPU":"IMAGE / GPU CACHE"),652,298,2,WHITE,1050);
        char gpuText[112]{};
        std::snprintf(gpuText,sizeof(gpuText),
            "%zu / 64 TEXTURES  /  %.1f / 32 MB",
            iconStats.residentTextures,
            static_cast<double>(iconStats.textureBytes)/(1024.0*1024.0));
        text(gpuText,652,330,1,okColor,1050);
        char queueText[112]{};
        std::snprintf(queueText,sizeof(queueText),
            "QUEUE %zu  /  DECODED %zu  /  FAILED %zu",
            iconStats.pendingRequests,iconStats.completedImages,iconStats.failedKeys);
        text(queueText,652,356,1,diagnosticsSecondary,1050);
        std::snprintf(queueText,sizeof(queueText),
            "DECODED %u  /  CPU PEAK %.2F MS  /  WAIT PEAK %.2F MS",
            iconStats.lastFrameDecoded,iconStats.lastFrameDecodeMs,
            iconStats.lastFrameQueueWaitMs);
        text(queueText,652,382,1,diagnosticsSecondary,1050);
        std::snprintf(queueText,sizeof(queueText),
            "UPLOAD %.2F MS  /  %u OK  /  %u FAILED  /  WORKER %s",
            iconStats.lastFrameUploadMs,iconStats.lastFrameUploads,
            iconStats.lastFrameUploadFailures,
            iconStats.workerRunning?"ON":"OFF");
        text(queueText,652,396,1,
             iconStats.workerRunning?okColor:warnColor,1050);
        std::snprintf(queueText,sizeof(queueText),
            "BG DECODE PEAK %.2F MS / WAIT %.2F / UPLOAD %.2F",
            backgroundStats.lastFrameDecodeMs,
            backgroundStats.lastFrameQueueWaitMs,
            backgroundStats.lastFrameUploadMs);
        text(queueText,652,410,1,diagnosticsSecondary,1050);
        std::snprintf(queueText,sizeof(queueText),
            "BG DESTROY %.2F MS / CLEAR %.2F / EVICT %u",
            backgroundStats.lastFrameTextureDestroyMs,
            backgroundStats.lastClearMs,
            backgroundStats.lastFrameEvictions);
        text(queueText,652,424,1,diagnosticsAccent,1050);

        diagnosticsCard(152,442,452,156);
        text((languageRussian?"ФОНОВЫЕ ЗАДАЧИ":"BACKGROUND TASKS"),176,462,2,WHITE,580);
        char workerText[112]{};
        std::snprintf(workerText,sizeof(workerText),
            "CATALOGUE %s  /  STORAGE %s",
            catalogueThread?"STARTED":"OFF",storageStatsThread?"RUNNING":"OFF");
        text(workerText,176,494,1,catalogueThread?okColor:warnColor,580);
        std::snprintf(workerText,sizeof(workerText),
            "STORAGE %s  /  PDM %s",
            storageStatsThread?"RUNNING":"OFF",playStatsThread?"RUNNING":"IDLE");
        text(workerText,176,518,1,diagnosticsPrimary,580);
#ifdef DESKNX_SYSTEM_APPLET
        std::snprintf(workerText,sizeof(workerText),
            "LAYOUT SAVE %s  /  IPC %s",
            layoutSaveThread?"RUNNING":"IDLE",heartbeatThread?"ACTIVE":"OFF");
        text(workerText,176,542,1,heartbeatThread?okColor:warnColor,580);
#else
        std::snprintf(workerText,sizeof(workerText),
            "LAYOUT SAVE %s  /  NATIVE NRO",
            layoutSaveThread?"RUNNING":"IDLE");
        text(workerText,176,542,1,diagnosticsSecondary,580);
#endif
        std::snprintf(workerText,sizeof(workerText),"SYSTEM TELEMETRY %s",
            gSystemTelemetryReady&&gSystemTelemetry.running()?"RUNNING":"UNAVAILABLE");
        text(workerText,176,566,1,
            gSystemTelemetryReady?okColor:warnColor,580);
        const auto joyconText=[](const JoyconBatteryState& state,const char* side) {
            if(!state.connected)return std::string(side)+" --";
            return std::string(side)+" "+
                std::to_string(std::max(0,std::min(100,state.level*25)))+"%"+
                (state.charging?" CHG":"");
        };
        const std::string powerText="BATTERY "+(battery>=0?
            std::to_string(battery)+"%":std::string("N/A"))+"  /  "+
            joyconText(joyconLeft,"L")+"  /  "+joyconText(joyconRight,"R");
        text(powerText,176,590,1,diagnosticsSecondary,580);

        diagnosticsCard(628,442,452,156);
        text((languageRussian?"ПРОИЗВОДИТЕЛЬНОСТЬ КАДРА":"FRAME PERFORMANCE"),652,462,2,WHITE,1050);
        char perfText[160]{};
        std::snprintf(perfText,sizeof(perfText),"FPS %.1f  /  FRAME %.2f MS AVG",
            runtimeFrameMetrics.fps,runtimeFrameMetrics.averageFrameMs);
        text(perfText,652,494,1,okColor,1050);
        std::snprintf(perfText,sizeof(perfText),"RENDER %.2f MS AVG  /  PEAK %.2F MS",
            runtimeFrameMetrics.averageRenderMs,runtimeFrameMetrics.maximumFrameMs);
        text(perfText,652,518,1,diagnosticsSecondary,1050);
        std::snprintf(perfText,sizeof(perfText),"INPUT %.2f MS  /  PRESENT WAIT %.2f MS",
            runtimeFrameMetrics.averageInputMs,runtimeFrameMetrics.averagePresentWaitMs);
        text(perfText,652,542,1,diagnosticsAccent,1050);
        std::snprintf(perfText,sizeof(perfText),"LAST SWITCH %.2F MS  /  PEAK %.2F MS  /  COUNT %llu",
            runtimeFrameMetrics.lastWorkspaceSwitchMs,
            runtimeFrameMetrics.maximumWorkspaceSwitchMs,
            static_cast<unsigned long long>(runtimeFrameMetrics.workspaceSwitches));
        text(perfText,652,566,1,warnColor,1050);
        std::snprintf(perfText,sizeof(perfText),"FRAME P95 %.2F MS  /  SLOW %llu",
            runtimeFrameMetrics.p95FrameMs,
            static_cast<unsigned long long>(runtimeFrameMetrics.slowFrames));
        text(perfText,652,590,1,diagnosticsSecondary,1050);
        std::snprintf(perfText,sizeof(perfText),
            "TEXT HIT %u / MISS %u / FALLBACK %u / NEW %u / Q %u / PENDING %zu / DROP %u",
            fontStats.cacheHits,fontStats.cacheMisses,fontStats.fallbackHits,
            fontStats.texturesCreated,fontStats.queuedRequests,
            fontStats.pendingRasterJobs,fontStats.staleJobsDiscarded);
        text(perfText,176,604,1,diagnosticsSecondary,1060);
        std::snprintf(perfText,sizeof(perfText),
            "PREP %.2F / OPEN %.2F TOTAL / PEAK %.2F (%u) / RASTER %.2F",
            fontStats.textPreparationMs,fontStats.fontOpenMs,
            fontStats.maximumFontOpenMs,fontStats.fontOpenOperations,
            fontStats.rasterizationMs);
        text(perfText,176,628,1,diagnosticsAccent,1060);
        std::snprintf(perfText,sizeof(perfText),
            "UPLOAD %.2F / DESTROY %.2F / CLEAR %.2F / EVICT %u / OLD %u / FAIL R%u U%u C%u / HOLD %u",
            fontStats.textureUploadMs,fontStats.textureDestroyMs,
            gFontRenderer.lastCacheClearMs(),fontStats.cacheEvictions,
            fontStats.obsoleteTexturesPruned,fontStats.rasterFailures,
            fontStats.uploadFailures,fontStats.copyFailures,
            fontStats.retryDeferred);
        text(perfText,176,652,1,diagnosticsSecondary,1060);
    }
    if(gSurfaceManager.contains(SurfaceId::MediaPicker)) {
        const auto title=languageRussian
            ?(mediaPickerType==MediaPickerType::Wallpaper?"ВЫБРАТЬ ОБОИ":
              mediaPickerType==MediaPickerType::WorkspaceBackground?"ВЫБРАТЬ ФОН РАБОЧЕГО СТОЛА":
              mediaPickerType==MediaPickerType::Font?"ВЫБРАТЬ ШРИФТ":
              mediaPickerType==MediaPickerType::GameIcon?"ВЫБРАТЬ ИКОНКУ ИГРЫ":"ВЫБРАТЬ НАБОР ИКОНОК")
            :(mediaPickerType==MediaPickerType::Wallpaper?"CHOOSE WALLPAPER":
              mediaPickerType==MediaPickerType::WorkspaceBackground?"CHOOSE DESKTOP BACKGROUND":
              mediaPickerType==MediaPickerType::Font?"CHOOSE FONT":
              mediaPickerType==MediaPickerType::GameIcon?"CHOOSE GAME ICON":"CHOOSE ICON PACK");
        modalCard(220,58,840,604,Color{17,24,36,255},Color{255,255,255,25});
        text(title,264,88,3,WHITE,1000);
        const bool browsingAlbum=mediaPickerDirectory.compare(
            0,std::string(ALBUM_ROOT).size(),ALBUM_ROOT)==0;
        text(browsingAlbum?(languageRussian?"АЛЬБОМ NINTENDO":"NINTENDO ALBUM"):
             (languageRussian?"МЕДИАТЕКА":"MEDIA LIBRARY"),266,128,1,diagnosticsSecondary,1000);
        if(mediaPickerType==MediaPickerType::WorkspaceBackground) {
            const auto album=desknx::ui::MediaPickerLayout::albumButton;
            const auto albumChrome=themeChrome(
                desknx::ui::ThemeChromeRole::LibraryToolbarChip,0,browsingAlbum);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{album.x,album.y,album.width,album.height},
                albumChrome,surfaceOpacity);
            textRole(browsingAlbum?(languageRussian?"МЕДИА":"MEDIA"):"ALBUM",
                album.x+18,album.y+10,desknx::ui::TextRole::Body,
                Color{albumChrome.primaryText.r,albumChrome.primaryText.g,
                      albumChrome.primaryText.b,albumChrome.primaryText.a},
                album.x+album.width-8);
        }
        const auto back=desknx::ui::MediaPickerLayout::backButton;
        const auto mediaBackChrome=themeChrome(
            desknx::ui::ThemeChromeRole::SettingsBackButton);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{back.x,back.y,back.width,back.height},
            mediaBackChrome,surfaceOpacity);
        textRole(languageRussian?"B НАЗАД":(languageRussian?"B НАЗАД":"B BACK"),
            back.x+12,back.y+10,desknx::ui::TextRole::Body,
            Color{mediaBackChrome.primaryText.r,mediaBackChrome.primaryText.g,
                  mediaBackChrome.primaryText.b,mediaBackChrome.primaryText.a},
            back.x+back.width-8);
        if(mediaPickerEntries.empty()) {
            text(languageRussian?"ПОДХОДЯЩИЕ ФАЙЛЫ НЕ НАЙДЕНЫ":"NO SUPPORTED FILES FOUND",
                286,220,2,WHITE,980);
            text(mediaPickerType==MediaPickerType::IconPack
                 ?(languageRussian?"СОЗДАЙТЕ ЗДЕСЬ ПАПКУ С НАБОРОМ ИКОНОК":
                                   "CREATE A FOLDER HERE FOR YOUR ICON PACK")
                 :(languageRussian?"СКОПИРУЙТЕ СЮДА JPG / PNG ИЛИ TTF / OTF":
                                   "COPY JPG / PNG OR TTF / OTF FILES INTO THIS FOLDER"),
                 286,256,1,diagnosticsSecondary,1000);
        }
        const int entryCount=static_cast<int>(mediaPickerEntries.size());
        mediaPickerIndex=entryCount>0?std::max(0,std::min(entryCount-1,mediaPickerIndex)):0;
        mediaPickerOffset=desknx::ui::MediaPickerLayout::offsetForSelection(
            mediaPickerIndex,mediaPickerOffset,entryCount);
        const int visible=desknx::ui::MediaPickerLayout::visibleCount(mediaPickerOffset,entryCount);
        for(int rowIndex=0;rowIndex<visible;++rowIndex) {
            const int index=mediaPickerOffset+rowIndex;
            const auto& entry=mediaPickerEntries[static_cast<std::size_t>(index)];
            const auto row=desknx::ui::MediaPickerLayout::row(rowIndex);
            const bool rowSelected=index==mediaPickerIndex;
            const auto rowChrome=themeChrome(
                desknx::ui::ThemeChromeRole::SettingsRow,0,rowSelected);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{row.x,row.y,row.width,row.height},rowChrome,surfaceOpacity);
            const char* entryType=entry.directory
                ?(languageRussian?"ПАПКА":"FOLDER")
                :(mediaPickerType==MediaPickerType::Font
                    ?(languageRussian?"ШРИФТ":"FONT"):(languageRussian?"ИЗОБРАЖЕНИЕ":"IMAGE"));
            textRole(entryType,row.x+18,row.y+10,desknx::ui::TextRole::Caption,
                Color{rowChrome.accent.r,rowChrome.accent.g,
                      rowChrome.accent.b,rowChrome.accent.a},row.x+108);
            textRole(entry.name,row.x+132,row.y+10,desknx::ui::TextRole::Body,
                Color{rowChrome.primaryText.r,rowChrome.primaryText.g,
                      rowChrome.primaryText.b,rowChrome.primaryText.a},
                row.x+row.width-14);
        }
        text((entryCount==0?"0":std::to_string(mediaPickerIndex+1))+" / "+
             std::to_string(entryCount)+(languageRussian?"    A ОТКРЫТЬ / ВЫБРАТЬ":
                                                   "    A OPEN / APPLY"),
             266,590,1,diagnosticsSecondary,650);
        text(mediaPickerType==MediaPickerType::WorkspaceBackground
             ?(languageRussian?"ВВЕРХ/ВНИЗ ВЫБОР   A ОТКРЫТЬ/ВЫБРАТЬ   X АЛЬБОМ   B НАЗАД":
                               "UP/DOWN SELECT   A OPEN/APPLY   X ALBUM   B BACK")
             :(languageRussian?"ВВЕРХ/ВНИЗ ВЫБОР   A ВЫБРАТЬ   B НАЗАД":
                               "UP/DOWN SELECT   A SELECT   B BACK"),
             682,590,1,diagnosticsAccent,1018);
    }
    if(gSurfaceManager.contains(SurfaceId::PowerMenu)) {
        using PowerLayout=desknx::ui::PowerMenuLayout;
        static const char* kPowerItems[]={"SLEEP","REBOOT","SHUTDOWN"};
        const auto surface=PowerLayout::surface;
        const auto back=PowerLayout::backButton;
        const auto execute=PowerLayout::executeButton;

        modalCard(surface.x,surface.y,surface.width,surface.height,
            Color{18,25,37,255},Color{255,255,255,24},true);
        textRole("POWER",454,238,desknx::ui::TextRole::Heading,diagnosticsPrimary,820);
        const auto powerBackChrome=themeChrome(
            desknx::ui::ThemeChromeRole::SettingsBackButton);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{back.x,back.y,back.width,back.height},
            powerBackChrome,surfaceOpacity);
        textRole("B",back.x+18,back.y+10,desknx::ui::TextRole::Body,
            Color{powerBackChrome.primaryText.r,powerBackChrome.primaryText.g,
                  powerBackChrome.primaryText.b,powerBackChrome.primaryText.a},
            back.x+back.width-4);
        for(int i=0;i<PowerLayout::RowCount;++i) {
            const auto row=PowerLayout::row(i);
            const bool selected=i==powerIndex;
            const auto rowChrome=themeChrome(
                desknx::ui::ThemeChromeRole::SettingsRow,0,selected);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{row.x,row.y+3,row.width,row.height-6},
                rowChrome,surfaceOpacity);
            textRole(kPowerItems[i],row.x+18,row.y+2,
                desknx::ui::TextRole::Body,
                Color{rowChrome.primaryText.r,rowChrome.primaryText.g,
                      rowChrome.primaryText.b,rowChrome.primaryText.a},
                row.x+368);
        }
        const auto executeChrome=themeChrome(
            desknx::ui::ThemeChromeRole::ToolsMenuCard,0,true);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{execute.x,execute.y,execute.width,execute.height},
            executeChrome,surfaceOpacity);
        textRole("EXECUTE",execute.x+40,execute.y+10,
            desknx::ui::TextRole::Body,
            Color{executeChrome.primaryText.r,executeChrome.primaryText.g,
                  executeChrome.primaryText.b,executeChrome.primaryText.a},
            execute.x+execute.width-20);
        text("SELECT AN ACTION FIRST",440,478,1,diagnosticsSecondary,820);
    }
    if(gSurfaceManager.contains(SurfaceId::UserPicker)) {
        using UserLayout=desknx::ui::UserPickerLayout;
        const auto surface=UserLayout::surface;
        const auto back=UserLayout::backButton;
        modalCard(surface.x,surface.y,surface.width,surface.height,
            Color{17,24,36,255},Color{255,255,255,32});
        textRole("SELECT PLAYER",374,142,desknx::ui::TextRole::Heading,diagnosticsPrimary,900);
        textBlock("The selected profile is used for games that request a player account.",
             376,180,desknx::ui::TextRole::Caption,diagnosticsSecondary,914);
        const auto userPickerBackChrome=themeChrome(
            desknx::ui::ThemeChromeRole::SettingsBackButton);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{back.x,back.y,back.width,back.height},
            userPickerBackChrome,surfaceOpacity);
        textRole((languageRussian?"B НАЗАД":"B BACK"),back.x+12,back.y+10,
            desknx::ui::TextRole::Body,
            Color{userPickerBackChrome.primaryText.r,
                  userPickerBackChrome.primaryText.g,
                  userPickerBackChrome.primaryText.b,
                  userPickerBackChrome.primaryText.a},
            back.x+back.width-8);
        if(consoleUsers.empty()) {
            text("NO NINTENDO ACCOUNT PROFILES FOUND",382,268,2,WHITE,906);
            text("Create a user in System Settings, then reopen this menu.",
                 382,306,1,diagnosticsSecondary,906);
        } else {
            for(size_t i=0;i<consoleUsers.size();++i) {
                const auto row=UserLayout::row(static_cast<int>(i));
                const bool active=uiHasSelectedUser&&
                    sameAccountUid(consoleUsers[i].uid,uiSelectedUser);
                const bool selectedRow=static_cast<int>(i)==userPickerIndex;
                const auto rowChrome=themeChrome(
                    desknx::ui::ThemeChromeRole::SettingsRow,0,selectedRow);
                (void)gUiComponents.chromeSurface(
                    SDL_Rect{row.x,row.y,row.width,40},rowChrome,surfaceOpacity);
                drawSystemIcon(desknx::ui::IconId::User,row.x+16,row.y+8,24,
                    active?Color{rowChrome.accent.r,rowChrome.accent.g,
                                rowChrome.accent.b,rowChrome.accent.a}:
                           Color{rowChrome.secondaryText.r,rowChrome.secondaryText.g,
                                rowChrome.secondaryText.b,rowChrome.secondaryText.a});
                textRole(consoleUsers[i].nickname,row.x+54,row.y+8,
                    desknx::ui::TextRole::Body,
                    Color{rowChrome.primaryText.r,rowChrome.primaryText.g,
                          rowChrome.primaryText.b,rowChrome.primaryText.a},
                    row.x+420);
                if(active)text("ACTIVE",row.x+446,row.y+14,1,GREEN,row.x+528);
            }
        }
        text("UP / DOWN SELECT     A USE PROFILE     B CLOSE",374,588,1,diagnosticsAccent,914);
    }

    if(gSurfaceManager.contains(SurfaceId::SteamGridDb)) {
        const auto sgdb=gSteamGridDbService.snapshot();

        modalCard(64,34,1152,652,Color{15,23,36,255},Color{255,255,255,38});
        const auto sgdbHeaderChrome=themeChrome(
            desknx::ui::ThemeChromeRole::LibraryHeader);
        const SDL_Rect sgdbHeaderBounds{88,48,1048,74};
        (void)gUiComponents.chromeSurface(
            sgdbHeaderBounds,sgdbHeaderChrome,surfaceOpacity);
        (void)gUiComponents.chromeAccentLine(sgdbHeaderBounds,sgdbHeaderChrome);
        textRole(languageRussian?"STEAMGRIDDB  /  ОБЛОЖКИ ИГР":"STEAMGRIDDB  /  GAME ARTWORK",
            108,62,desknx::ui::TextRole::Heading,
            Color{sgdbHeaderChrome.primaryText.r,sgdbHeaderChrome.primaryText.g,
                  sgdbHeaderChrome.primaryText.b,sgdbHeaderChrome.primaryText.a},900);
        text(steamGridDbCurrentTitle,110,105,2,MUTED,820);
        char sgdbIdText[48]{};
        std::snprintf(sgdbIdText,sizeof(sgdbIdText),"TITLE ID  %016llX",
            static_cast<unsigned long long>(steamGridDbCurrentTitleId));
        text(sgdbIdText,110,133,1,diagnosticsSecondary,650);
        const auto sgdbClose=desknx::ui::SteamGridDbLayout::closeButton;
        const auto sgdbBackChrome=themeChrome(
            desknx::ui::ThemeChromeRole::SettingsBackButton);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{sgdbClose.x,sgdbClose.y,sgdbClose.width,sgdbClose.height},
            sgdbBackChrome,surfaceOpacity);
        textRole(languageRussian?"B НАЗАД":(languageRussian?"B НАЗАД":"B BACK"),
            sgdbClose.x+12,sgdbClose.y+8,desknx::ui::TextRole::Body,
            Color{sgdbBackChrome.primaryText.r,sgdbBackChrome.primaryText.g,
                  sgdbBackChrome.primaryText.b,sgdbBackChrome.primaryText.a},
            sgdbClose.x+sgdbClose.width-8);

        if(steamGridDbPickerView==SteamGridDbPickerView::Matches) {
            text(languageRussian?"ВЫБЕРИТЕ ПОДХОДЯЩУЮ ИГРУ":"CHOOSE THE CORRECT GAME ENTRY",112,171,1,diagnosticsAccent,850);
            if(sgdb.status==desknx::steamgriddb::ServiceStatus::Searching) {
                const auto searchStateChrome=themeChrome(
                    desknx::ui::ThemeChromeRole::LibraryDetailSurface);
                (void)gUiComponents.chromeSurface(
                    SDL_Rect{132,235,1016,86},searchStateChrome,surfaceOpacity);
                textRole(languageRussian?"ПОИСК В STEAMGRIDDB...":"SEARCHING STEAMGRIDDB...",
                    164,260,desknx::ui::TextRole::Body,
                    Color{searchStateChrome.primaryText.r,searchStateChrome.primaryText.g,
                          searchStateChrome.primaryText.b,searchStateChrome.primaryText.a},1090);
            } else if(sgdb.games.empty()) {
                const auto emptyStateChrome=themeChrome(
                    desknx::ui::ThemeChromeRole::LibraryDetailSurface);
                (void)gUiComponents.chromeSurface(
                    SDL_Rect{132,235,1016,86},emptyStateChrome,surfaceOpacity);
                textRole(sgdb.message.empty()?(languageRussian?"СОВПАДЕНИЙ НЕТ":"NO MATCHES FOUND"):sgdb.message,
                    164,260,desknx::ui::TextRole::Body,
                    Color{emptyStateChrome.primaryText.r,emptyStateChrome.primaryText.g,
                          emptyStateChrome.primaryText.b,emptyStateChrome.primaryText.a},1100);
            } else {
                const int count=std::min(8,static_cast<int>(sgdb.games.size())-steamGridDbMatchOffset);
                for(int row=0;row<count;++row) {
                    const int index=steamGridDbMatchOffset+row;
                    const auto matchRow=desknx::ui::SteamGridDbLayout::matchRow(row);
                    const bool selected=index==steamGridDbMatchIndex;
                    const auto matchChrome=themeChrome(
                        desknx::ui::ThemeChromeRole::SettingsRow,0,selected);
                    (void)gUiComponents.chromeSurface(
                        SDL_Rect{matchRow.x,matchRow.y,matchRow.width,matchRow.height},
                        matchChrome,surfaceOpacity);
                    textRole(sgdb.games[static_cast<size_t>(index)].name,
                        matchRow.x+24,matchRow.y+8,desknx::ui::TextRole::Body,
                        Color{matchChrome.primaryText.r,matchChrome.primaryText.g,
                              matchChrome.primaryText.b,matchChrome.primaryText.a},
                        matchRow.x+754);
                    char score[24]{};
                    std::snprintf(score,sizeof(score),"%u%%",
                        static_cast<unsigned>(std::max(0.0f,std::min(1.0f,
                            sgdb.games[static_cast<size_t>(index)].matchScore))*100.0f));
                    textRole(score,1046,matchRow.y+8,
                        desknx::ui::TextRole::Body,
                        selected?Color{matchChrome.primaryText.r,matchChrome.primaryText.g,
                                       matchChrome.primaryText.b,matchChrome.primaryText.a}:
                                 Color{matchChrome.accent.r,matchChrome.accent.g,
                                       matchChrome.accent.b,matchChrome.accent.a},1126);
                }
            }
            text(sgdb.message,130,590,1,diagnosticsSecondary,780);
            const auto selectMatch=desknx::ui::SteamGridDbLayout::matchSelectButton;
            const auto selectMatchChrome=themeChrome(
                desknx::ui::ThemeChromeRole::ToolsMenuCard,0,true);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{selectMatch.x,selectMatch.y,selectMatch.width,selectMatch.height},
                selectMatchChrome,surfaceOpacity);
            textRole(languageRussian?"A ВЫБРАТЬ":"A SELECT",
                selectMatch.x+24,selectMatch.y+10,desknx::ui::TextRole::Body,
                Color{selectMatchChrome.primaryText.r,selectMatchChrome.primaryText.g,
                      selectMatchChrome.primaryText.b,selectMatchChrome.primaryText.a},
                selectMatch.x+selectMatch.width-10);
            const auto searchMatch=desknx::ui::SteamGridDbLayout::matchSearchButton;
            const auto searchMatchChrome=themeChrome(
                desknx::ui::ThemeChromeRole::LibraryToolbarChip);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{searchMatch.x,searchMatch.y,searchMatch.width,searchMatch.height},
                searchMatchChrome,surfaceOpacity);
            textRole(languageRussian?"Y ПОИСК":"Y SEARCH",
                searchMatch.x+18,searchMatch.y+10,desknx::ui::TextRole::Body,
                Color{searchMatchChrome.primaryText.r,searchMatchChrome.primaryText.g,
                      searchMatchChrome.primaryText.b,searchMatchChrome.primaryText.a},
                searchMatch.x+searchMatch.width-10);
            text(languageRussian?"ВВЕРХ/ВНИЗ  ВЫБРАТЬ ИГРУ":"UP / DOWN  SELECT MATCH",132,635,1,diagnosticsAccent,650);
        } else {
            text(steamGridDbOfflineFallback
                    ?(languageRussian?"ОФЛАЙН-БИБЛИОТЕКА  /  СОХРАНЁННЫЕ ОБЛОЖКИ":"OFFLINE LIBRARY  /  CACHED ARTWORK")
                    :(sgdb.message.empty()
                        ?(languageRussian?"ВЫБЕРИТЕ ТИП ИЗОБРАЖЕНИЯ":"CHOOSE ARTWORK TYPE AND IMAGE"):sgdb.message),
                112,164,1,steamGridDbOfflineFallback?GREEN:BLUE,900);
            for(int i=0;i<4;++i) {
                const auto tab=desknx::ui::SteamGridDbLayout::artworkTab(i);
                const auto kind=steamGridDbCacheKind(i);
                const bool cached=steamGridDbCacheSnapshot.titleId==steamGridDbCurrentTitleId&&
                    steamGridDbCacheSnapshot.hasArtwork(kind);
                const bool selectedTab=i==steamGridDbKindIndex;
                const auto tabChrome=themeChrome(
                    desknx::ui::ThemeChromeRole::LibraryToolbarChip,0,selectedTab);
                (void)gUiComponents.chromeSurface(
                    SDL_Rect{tab.x,tab.y,tab.width,tab.height},tabChrome,surfaceOpacity);
                textRole(steamGridDbKindLabel(i),tab.x+18,tab.y+10,
                    desknx::ui::TextRole::Body,
                    Color{tabChrome.primaryText.r,tabChrome.primaryText.g,
                          tabChrome.primaryText.b,tabChrome.primaryText.a},
                    tab.x+tab.width-18);
                if(cached) {
                    const auto& success=themeDesign.colors.success;
                    const int markerRadius=themeDesign.classicChrome?0:4;
                    roundRect(tab.x+tab.width-22,tab.y+17,8,8,markerRadius,
                        Color{success.r,success.g,success.b,success.a});
                }
            }
            const auto sgdbListChrome=themeChrome(
                desknx::ui::ThemeChromeRole::LibraryListSurface);
            if(!gUiComponents.chromeSurface(SDL_Rect{108,238,382,316},
                sgdbListChrome,surfaceOpacity))
                sidePanelCard(108,238,382,316,Color{22,31,45,255},Color{255,255,255,18});
            if(steamGridDbOfflineFallback) {
                textRole(languageRussian?"СОХРАНЁННЫЕ ФАЙЛЫ":"CACHED FILES",
                    132,254,desknx::ui::TextRole::Body,
                    Color{sgdbListChrome.accent.r,sgdbListChrome.accent.g,
                          sgdbListChrome.accent.b,sgdbListChrome.accent.a},465);
                for(int i=0;i<4;++i) {
                    const bool cached=steamGridDbCacheSnapshot.titleId==steamGridDbCurrentTitleId&&
                        steamGridDbCacheSnapshot.hasArtwork(steamGridDbCacheKind(i));
                    const auto row=desknx::ui::SteamGridDbLayout::cachedTypeRow(i);
                    const bool selectedCacheRow=i==steamGridDbKindIndex;
                    const auto cacheRowChrome=themeChrome(
                        desknx::ui::ThemeChromeRole::SettingsRow,0,selectedCacheRow);
                    (void)gUiComponents.chromeSurface(
                        SDL_Rect{row.x,row.y,row.width,row.height},
                        cacheRowChrome,surfaceOpacity);
                    textRole(steamGridDbKindLabel(i),row.x+22,row.y+8,
                        desknx::ui::TextRole::Body,
                        Color{cacheRowChrome.primaryText.r,cacheRowChrome.primaryText.g,
                              cacheRowChrome.primaryText.b,cacheRowChrome.primaryText.a},row.x+164);
                    const auto& cacheStatus=cached?themeDesign.colors.success:
                                                     themeDesign.colors.textSecondary;
                    textRole(cached?(languageRussian?"ЗАГРУЖЕНО":"DOWNLOADED"):
                        (languageRussian?"НЕТ В КЭШЕ":"NOT CACHED"),row.x+184,row.y+8,
                        desknx::ui::TextRole::Caption,
                        Color{cacheStatus.r,cacheStatus.g,cacheStatus.b,cacheStatus.a},
                        row.x+row.width-10);
                }
                text(languageRussian?"ВЫБЕРИТЕ ТИП ДЛЯ ИСПОЛЬЗОВАНИЯ СОХРАНЁННОГО ФАЙЛА":
                    "SELECT A TYPE TO USE ITS SAVED IMAGE",132,512,1,diagnosticsSecondary,480);
            } else if(sgdb.status==desknx::steamgriddb::ServiceStatus::LoadingAssets) {
                textRole(languageRussian?"ЗАГРУЗКА ОБЛОЖЕК...":"LOADING ARTWORK...",
                    138,365,desknx::ui::TextRole::Body,
                    Color{sgdbListChrome.primaryText.r,sgdbListChrome.primaryText.g,
                          sgdbListChrome.primaryText.b,sgdbListChrome.primaryText.a},460);
            } else if(sgdb.assets.empty()) {
                textRole(sgdb.message.empty()?(languageRussian?"ИЗОБРАЖЕНИЙ НЕТ":"NO ARTWORK FOUND"):sgdb.message,
                    132,354,desknx::ui::TextRole::Body,
                    Color{sgdbListChrome.secondaryText.r,sgdbListChrome.secondaryText.g,
                          sgdbListChrome.secondaryText.b,sgdbListChrome.secondaryText.a},466);
            } else {
                textRole(languageRussian?"ДОСТУПНЫЕ ИЗОБРАЖЕНИЯ":"AVAILABLE IMAGES",
                    132,254,desknx::ui::TextRole::Body,
                    Color{sgdbListChrome.accent.r,sgdbListChrome.accent.g,
                          sgdbListChrome.accent.b,sgdbListChrome.accent.a},465);
                const int count=std::min(desknx::ui::SteamGridDbLayout::AssetVisibleRows,
                    static_cast<int>(sgdb.assets.size())-steamGridDbAssetOffset);
                for(int rowIndex=0;rowIndex<count;++rowIndex) {
                    const int index=steamGridDbAssetOffset+rowIndex;
                    const auto& asset=sgdb.assets[static_cast<size_t>(index)];
                    const auto row=desknx::ui::SteamGridDbLayout::assetRow(rowIndex);
                    const bool selected=index==sgdb.selectedAsset;
                    const auto assetChrome=themeChrome(
                        desknx::ui::ThemeChromeRole::SettingsRow,0,selected);
                    (void)gUiComponents.chromeSurface(
                        SDL_Rect{row.x,row.y,row.width,row.height},assetChrome,surfaceOpacity);
                    char dimensions[48]{};
                    std::snprintf(dimensions,sizeof(dimensions),"%dx%d",asset.width,asset.height);
                    textRole(dimensions,row.x+17,row.y+8,desknx::ui::TextRole::Body,
                        Color{assetChrome.primaryText.r,assetChrome.primaryText.g,
                              assetChrome.primaryText.b,assetChrome.primaryText.a},row.x+104);
                    textRole(std::to_string(asset.score),row.x+260,row.y+8,
                        desknx::ui::TextRole::Body,
                        Color{assetChrome.accent.r,assetChrome.accent.g,
                              assetChrome.accent.b,assetChrome.accent.a},
                        row.x+row.width-10);
                }
                text(languageRussian?"ВВЕРХ/ВНИЗ  ПРОСМОТР":"UP / DOWN TO BROWSE",132,556,1,diagnosticsSecondary,470);
            }
            const auto sgdbPreviewChrome=themeChrome(
                desknx::ui::ThemeChromeRole::LibraryDetailSurface);
            if(!gUiComponents.chromeSurface(SDL_Rect{510,238,662,316},
                sgdbPreviewChrome,surfaceOpacity))
                sidePanelCard(510,238,662,316,Color{22,31,45,255},Color{255,255,255,18});
            if(steamGridDbPreviewTexture) {
                int width=0,height=0;
                if(SDL_QueryTexture(steamGridDbPreviewTexture,nullptr,nullptr,&width,&height)==0&&width>0&&height>0) {
                    const auto fit=desknx::artwork::containDestination(
                        530,254,622,284,width,height);
                    SDL_Rect target{fit.x,fit.y,fit.w,fit.h};
                    SDL_RenderCopy(renderer,steamGridDbPreviewTexture,nullptr,&target);
                }
            } else {
                textRole(languageRussian?"ПРЕДПРОСМОТР":"LARGE PREVIEW",714,362,
                    desknx::ui::TextRole::Subheading,
                    Color{sgdbPreviewChrome.secondaryText.r,sgdbPreviewChrome.secondaryText.g,
                          sgdbPreviewChrome.secondaryText.b,sgdbPreviewChrome.secondaryText.a},970);
                textRole(languageRussian?"ВЫБЕРИТЕ ИЗОБРАЖЕНИЕ":"SELECT AN IMAGE TO PREVIEW",
                    682,410,desknx::ui::TextRole::Body,
                    Color{sgdbPreviewChrome.secondaryText.r,sgdbPreviewChrome.secondaryText.g,
                          sgdbPreviewChrome.secondaryText.b,sgdbPreviewChrome.secondaryText.a},970);
            }
            if(!steamGridDbOfflineFallback&&sgdb.selectedAsset>=0&&
               sgdb.selectedAsset<static_cast<int>(sgdb.assets.size())) {
                const auto& asset=sgdb.assets[static_cast<size_t>(sgdb.selectedAsset)];
                text(std::to_string(asset.width)+" x "+std::to_string(asset.height)+
                    "   /   SCORE "+std::to_string(asset.score),530,526,1,diagnosticsAccent,1150);
            } else if(steamGridDbOfflineFallback) {
                text(languageRussian?"СОХРАНЕНО НА SD  /  ДОСТУПНО БЕЗ ИНТЕРНЕТА":
                    "SAVED ON SD CARD  /  AVAILABLE WITHOUT INTERNET",530,526,1,GREEN,1150);
            }
            const auto restore=desknx::ui::SteamGridDbLayout::restoreButton;
            const auto restoreChrome=themeChrome(
                desknx::ui::ThemeChromeRole::LibraryToolbarChip);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{restore.x,restore.y,restore.width,restore.height},
                restoreChrome,surfaceOpacity);
            textRole(languageRussian?"Y  СИСТЕМНАЯ":"Y  RESTORE SYSTEM",
                restore.x+16,restore.y+10,desknx::ui::TextRole::Body,
                Color{restoreChrome.primaryText.r,restoreChrome.primaryText.g,
                      restoreChrome.primaryText.b,restoreChrome.primaryText.a},
                restore.x+restore.width-8);
            const auto search=desknx::ui::SteamGridDbLayout::titleSearchButton;
            const auto searchChrome=themeChrome(
                desknx::ui::ThemeChromeRole::LibraryToolbarChip);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{search.x,search.y,search.width,search.height},
                searchChrome,surfaceOpacity);
            textRole(languageRussian?"X  ПОИСК":"X  SEARCH TITLE",
                search.x+14,search.y+10,desknx::ui::TextRole::Body,
                Color{searchChrome.primaryText.r,searchChrome.primaryText.g,
                      searchChrome.primaryText.b,searchChrome.primaryText.a},
                search.x+search.width-8);
            const auto apply=desknx::ui::SteamGridDbLayout::applyButton;
            const auto applyChrome=themeChrome(
                desknx::ui::ThemeChromeRole::ToolsMenuCard,0,true);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{apply.x,apply.y,apply.width,apply.height},
                applyChrome,surfaceOpacity);
            textRole(steamGridDbOfflineFallback
                    ?(languageRussian?"A  ИСПОЛЬЗОВАТЬ ИЗ КЭША":"A  USE CACHED TYPE")
                    :(languageRussian?"A  ПРИМЕНИТЬ":"A  APPLY SELECTED"),
                apply.x+22,apply.y+10,desknx::ui::TextRole::Body,
                Color{applyChrome.primaryText.r,applyChrome.primaryText.g,
                      applyChrome.primaryText.b,applyChrome.primaryText.a},
                apply.x+apply.width-10);
            text(languageRussian?"ВЛЕВО/ВПРАВО  ТИП  /  ВВЕРХ/ВНИЗ  ИЗОБРАЖЕНИЕ":
                "LEFT / RIGHT  ART TYPE     UP / DOWN  IMAGE",112,635,1,diagnosticsAccent,760);
        }
    }

    if(gSurfaceManager.contains(SurfaceId::QuickSettings)) {
        using QuickLayout=desknx::ui::QuickSettingsLayout;
        refreshQuickSettingsSnapshot();
        const auto surface=QuickLayout::surface;
        const auto back=QuickLayout::backButton;
        const auto& quickTokens=gUiComponents.themeTokens();
        const Color quickPrimary{quickTokens.textPrimary.r,quickTokens.textPrimary.g,
            quickTokens.textPrimary.b,quickTokens.textPrimary.a};
        const Color quickSecondary{quickTokens.textSecondary.r,quickTokens.textSecondary.g,
            quickTokens.textSecondary.b,quickTokens.textSecondary.a};
        const Color quickAccent{quickTokens.accent.r,quickTokens.accent.g,
            quickTokens.accent.b,quickTokens.accent.a};
        const Color quickSuccess{quickTokens.success.r,quickTokens.success.g,
            quickTokens.success.b,quickTokens.success.a};
        const Color quickWarning{quickTokens.warning.r,quickTokens.warning.g,
            quickTokens.warning.b,quickTokens.warning.a};
        modalCard(surface.x,surface.y,surface.width,surface.height,
            Color{16,26,40,255},Color{135,174,216,74});
        textRole(languageRussian?"БЫСТРЫЕ НАСТРОЙКИ":"QUICK SETTINGS",
            332,102,desknx::ui::TextRole::Subheading,quickPrimary,860);
        text(!quickSettingsSnapshotLoaded
                ?(languageRussian?"ЧТЕНИЕ СИСТЕМНОГО СОСТОЯНИЯ...":"READING SYSTEM STATUS...")
                :quickNetworkStatus,
            334,148,2,
            quickInternetConnected?quickSuccess:(quickAirplaneMode?quickWarning:quickSecondary),934);
        const auto quickBackChrome=themeChrome(
            desknx::ui::ThemeChromeRole::SettingsBackButton);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{back.x,back.y,back.width,back.height},
            quickBackChrome,surfaceOpacity);
        textRole(languageRussian?"B НАЗАД":"B BACK",back.x+13,back.y+8,
            desknx::ui::TextRole::Body,
            Color{quickBackChrome.primaryText.r,quickBackChrome.primaryText.g,
                  quickBackChrome.primaryText.b,quickBackChrome.primaryText.a},
            back.x+back.width-8);
        const std::string labels[]={languageRussian?"ВЫХОД ЗВУКА":"SOUND OUTPUT",
            languageRussian?"АВИАРЕЖИМ":"AIRPLANE MODE","WI-FI","BLUETOOTH",
            languageRussian?"ЯРКОСТЬ ЭКРАНА":"SCREEN BRIGHTNESS"};
        const std::string values[]={
            quickSoundAvailable?(quickSoundMuted?(languageRussian?"ВЫКЛ.":"MUTED"):(languageRussian?"ВКЛ.":"SOUND ON")):(languageRussian?"НЕДОСТУПНО":"UNAVAILABLE"),
            quickAirplaneAvailable?(quickAirplaneMode?(languageRussian?"ВКЛ.":"ON"):(languageRussian?"ВЫКЛ.":"OFF")):(languageRussian?"НЕДОСТУПНО":"UNAVAILABLE"),
            quickWifiAvailable?(quickWifiEnabled&&!quickAirplaneMode?(languageRussian?"ВКЛ.":"ON"):(languageRussian?"ВЫКЛ.":"OFF")):(languageRussian?"НЕДОСТУПНО":"UNAVAILABLE"),
            quickBluetoothAvailable?(quickBluetoothEnabled?(languageRussian?"ВКЛ.":"ON"):(languageRussian?"ВЫКЛ.":"OFF")):(languageRussian?"НЕДОСТУПНО":"UNAVAILABLE"),
            quickBrightnessAvailable?std::to_string(static_cast<int>(std::lround(
                std::max(0.0f,std::min(1.0f,quickBrightness))*100.0f)))+"%":(languageRussian?"НЕДОСТУПНО":"UNAVAILABLE")
        };
        for(int i=0;i<QuickLayout::RowCount;++i) {
            const auto row=QuickLayout::row(i);
            const int y=row.y;
            const bool selected=i==quickSettingsIndex;
            const auto rowChrome=themeChrome(
                desknx::ui::ThemeChromeRole::SettingsRow,0,selected);
            (void)gUiComponents.chromeSurface(
                SDL_Rect{row.x,row.y,row.width,row.height},
                rowChrome,surfaceOpacity);
            const Color rowPrimary{rowChrome.primaryText.r,rowChrome.primaryText.g,
                rowChrome.primaryText.b,rowChrome.primaryText.a};
            const Color rowSecondary{rowChrome.secondaryText.r,rowChrome.secondaryText.g,
                rowChrome.secondaryText.b,rowChrome.secondaryText.a};
            textRole(labels[i],row.x+22,y+4,desknx::ui::TextRole::Body,
                rowPrimary,680);
            const Color valueColor=selected?rowPrimary:
                (i==1&&quickAirplaneMode?Color{themeDesign.colors.warning.r,
                    themeDesign.colors.warning.g,themeDesign.colors.warning.b,
                    themeDesign.colors.warning.a}:
                 (i==0&&!quickSoundMuted?Color{themeDesign.colors.success.r,
                    themeDesign.colors.success.g,themeDesign.colors.success.b,
                    themeDesign.colors.success.a}:rowSecondary));
            textRole(values[i],row.x+22,y+30,desknx::ui::TextRole::Body,
                valueColor,748);
            if(i==4&&quickBrightnessAvailable) {
                const int percent=static_cast<int>(std::lround(quickBrightness*100.0f));
                const auto track=QuickLayout::brightnessTrack;
                const auto& inset=themeDesign.colors.surfaceInset;
                const auto& accent=themeDesign.colors.accent;
                const int radius=themeDesign.classicChrome?0:6;
                roundRect(track.x,track.y,track.width,track.height,radius,
                    Color{inset.r,inset.g,inset.b,inset.a});
                roundRect(track.x,track.y,std::max(1,percent*track.width/100),
                    track.height,radius,Color{accent.r,accent.g,accent.b,accent.a});
            } else if(i<4) {
                const bool enabled=(i==0&&!quickSoundMuted)||(i==1&&quickAirplaneMode)||
                    (i==2&&quickWifiEnabled&&!quickAirplaneMode)||
                    (i==3&&quickBluetoothEnabled);
                const auto& status=enabled?themeDesign.colors.success:
                                           themeDesign.colors.textTertiary;
                const int radius=themeDesign.classicChrome?0:9;
                roundRect(912,y+18,18,18,radius,
                    Color{status.r,status.g,status.b,status.a});
            }
        }
        textRole(languageRussian
                ?"A ПЕРЕКЛЮЧИТЬ   ←/→ ЯРКОСТЬ   ↑/↓ ВЫБОР"
                :"A TOGGLE   LEFT/RIGHT BRIGHTNESS   UP/DOWN SELECT",
             334,556,desknx::ui::TextRole::Caption,quickAccent,930);
        textRole(languageRussian
                ?"Bluetooth остаётся включённым в док-режиме для связи с контроллерами."
                :"Bluetooth stays enabled while docked to protect controller links.",
             334,586,desknx::ui::TextRole::Caption,quickSecondary,952);
    }

if(gSurfaceManager.contains(SurfaceId::ResetAppearanceConfirmation)) {
        using ResetLayout=desknx::ui::ResetAppearanceConfirmationLayout;
        const auto surface=ResetLayout::surface;
        const auto confirm=ResetLayout::confirmButton;
        const auto cancel=ResetLayout::cancelButton;
        modalCard(surface.x,surface.y,surface.width,surface.height,
            Color{23,25,34,255},Color{255,255,255,38},true);
        const auto& resetColors=themeDesign.colors;
        const Color resetPrimary{resetColors.textPrimary.r,resetColors.textPrimary.g,
            resetColors.textPrimary.b,resetColors.textPrimary.a};
        const Color resetSecondary{resetColors.textSecondary.r,resetColors.textSecondary.g,
            resetColors.textSecondary.b,resetColors.textSecondary.a};
        textRole(languageRussian?"СБРОСИТЬ ОФОРМЛЕНИЕ?":"RESET APPEARANCE?",
            surface.x+42,surface.y+28,desknx::ui::TextRole::Heading,
            resetPrimary,surface.x+surface.width-34);
        textBlock(languageRussian
            ?"Будут сброшены обои, шрифт, набор значков, тема, акцент и визуальные эффекты. Рабочие столы и их раскладка, установленные игры, история запусков, избранное и пользовательские файлы останутся без изменений."
            :"This resets wallpaper, font, icon pack, theme, accent and visual effects. Workspaces and layout, installed games, launch history, favorites and user files will remain unchanged.",
            surface.x+42,surface.y+88,desknx::ui::TextRole::Body,
            resetSecondary,surface.x+surface.width-34);
        const auto confirmChrome=themeChrome(
            desknx::ui::ThemeChromeRole::DialogDestructiveAction,0,
            resetAppearanceFocus==0);
        const auto cancelChrome=themeChrome(
            desknx::ui::ThemeChromeRole::SettingsBackButton,0,
            resetAppearanceFocus==1);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{confirm.x,confirm.y,confirm.width,confirm.height},
            confirmChrome,surfaceOpacity);
        textRole(languageRussian?"СБРОСИТЬ":"RESET",confirm.x+20,confirm.y+8,
            desknx::ui::TextRole::Body,
            Color{confirmChrome.primaryText.r,confirmChrome.primaryText.g,
                  confirmChrome.primaryText.b,confirmChrome.primaryText.a},
            confirm.x+confirm.width-10);
        (void)gUiComponents.chromeSurface(
            SDL_Rect{cancel.x,cancel.y,cancel.width,cancel.height},
            cancelChrome,surfaceOpacity);
        textRole(languageRussian?"ОТМЕНА":"CANCEL",cancel.x+24,cancel.y+8,
            desknx::ui::TextRole::Body,
            Color{cancelChrome.primaryText.r,cancelChrome.primaryText.g,
                  cancelChrome.primaryText.b,cancelChrome.primaryText.a},
            cancel.x+cancel.width-12);
        text(languageRussian?"A ВЫБРАТЬ    B НАЗАД":"A SELECT    B BACK",
            surface.x+42,surface.y+282,1,BLUE,surface.x+surface.width-28);
    }
        if(motionEffects&&uiTransitionStart!=0) {
        const Uint32 elapsed=SDL_GetTicks()-uiTransitionStart;
        const Uint32 transitionDuration=gMotionController.resolveDuration(150);
        if(transitionDuration>0&&elapsed<transitionDuration) {
            const Uint8 alpha=desknx::ui::motion::fadeAlpha(
                elapsed,transitionDuration,70);
            rect(0,0,SW,SH,Color{0,0,0,alpha});
        } else {
            uiTransitionStart=0;
        }
    }
    gFontRenderer.endFrame();
    gVisualEngine.endFrame();
    diagnoseAndRestoreRendererFrameState("before_present");
    const Uint64 presentStarted=SDL_GetPerformanceCounter();
    SDL_RenderPresent(renderer);
    const Uint64 presentFinished=SDL_GetPerformanceCounter();
    const Uint64 presentFrequency=SDL_GetPerformanceFrequency();
    gLastPresentWaitMs=presentFrequency>0
        ?static_cast<double>(presentFinished-presentStarted)*1000.0/
            static_cast<double>(presentFrequency):0.0;
    if(workspaceSwitchPending&&presentFrequency>0) {
        const double switchMs=static_cast<double>(
            presentFinished-workspaceSwitchStartedAt)*1000.0/
            static_cast<double>(presentFrequency);
        workspaceSwitchPending=false;
        runtimeFrameMetrics.lastWorkspaceSwitchMs=switchMs;
        runtimeFrameMetrics.maximumWorkspaceSwitchMs=std::max(
            runtimeFrameMetrics.maximumWorkspaceSwitchMs,switchMs);
        gRuntimeMetrics.record(desknx::runtime::Metric::WorkspaceSwitch,switchMs);
        ++runtimeFrameMetrics.workspaceSwitches;
        const std::size_t tileCount=desks.empty()?0:desks[static_cast<std::size_t>(
            std::max(0,std::min(deskIndex,static_cast<int>(desks.size())-1)))].tiles.size();
        desknx::diag::Write("performance","workspace_switch",
            "latency_ms=%.3f desk=%d tiles=%zu",switchMs,deskIndex,tileCount);
    }
}
bool saveNow(){++layoutMutationRevision;return enqueueLayoutSave(false);}
bool finishTileDrag(const char* message="POSITION SAVED") {
    dragging=false;
    touchDragging=false;
    touchPressActive=false;
    touchPressFingerId=0;
    touchDragOffsetX=touchDragOffsetY=0;
    touchDragTabStart=-1;
    const bool saved=saveNow();
    if(saved&&message&&*message)setStatus(message);
    return saved;
}

void cancelTouchCapturesForFocusLoss() {
    // A tile may already have moved in memory during the drag. Commit the
    // current, collision-checked location rather than rolling it back silently.
    if(touchDragging&&dragging) {
        (void)finishTileDrag(nullptr);
    } else {
        touchPressActive=false;
        touchPressFingerId=0;
        touchDragOffsetX=touchDragOffsetY=0;
        touchDragTabStart=-1;
        touchDragging=false;
    }

    catalogueTouchActive=false;
    catalogueTouchMoved=false;
    catalogueTouchFingerId=0;
    catalogueTouchStartY=0;
    catalogueTouchRow=0;
    lastCatalogueTap=-1;

    modalListTouchTracking=false;
    modalListTouchMoved=false;
    modalListTouchFingerId=0;
    modalListTouchStartX=modalListTouchStartY=modalListTouchStartIndex=0;
    modalListTouchMode=ModalListTouchMode::None;

    settingsTouchTracking=false;
    settingsTouchMoved=false;
    settingsTouchFingerId=0;
    settingsTouchStartX=settingsTouchStartY=settingsTouchStartLocal=0;
    settingsTouchSetting=-1;
    settingsTouchMode=SettingsTouchMode::None;

    steamGridDbTouchTracking=false;
    steamGridDbTouchDragged=false;
    steamGridDbTouchFingerId=0;
    steamGridDbTouchStartX=steamGridDbTouchStartY=0;

    // Immediate one-tap controls do not have a local gesture tracker. Retire
    // the global pointer owner as part of the same focus/background cleanup.
    gUiPointerCapture.cancel();

    // Avoid interpreting a post-resume tap as the second half of a double tap
    // or a dock rename gesture. The first deliberate tap after resume is fresh.
    lastHomeTapX=lastHomeTapY=lastHomeTapDesk=-1;
    lastHomeTapTick=0;
    lastWorkspaceTabTap=-1;
    gInputFocusResetPending=true;
}
void updateCursor(int dx,int dy) {
    if(desks.empty() || (dx==0 && dy==0)) return;
    const Workspace& desk=desks[static_cast<size_t>(deskIndex)];
    desknx::homenx::WorkspaceProjection projection{};
    if(!desknx::homenx::projectWorkspace(desk,projection,nullptr)) {
        // Keep navigation recoverable if an old or manually edited layout is
        // malformed; never index a projection that failed validation.
        selectedX=std::max(0,std::min(COLS-1,selectedX+dx));
        selectedY=std::max(0,std::min(ROWS-1,selectedY+dy));
        return;
    }
    desknx::homenx::Direction direction=desknx::homenx::Direction::Right;
    if(dx<0) direction=desknx::homenx::Direction::Left;
    else if(dx>0) direction=desknx::homenx::Direction::Right;
    else if(dy<0) direction=desknx::homenx::Direction::Up;
    else direction=desknx::homenx::Direction::Down;
    const auto next=desknx::homenx::focusNeighbour(
        projection,selectedX,selectedY,direction);
    if(next.valid()) {
        selectedX=next.x;
        selectedY=next.y;
    } else {
        // Empty cells are not focus stops. Keep focus on the current tile
        // when no tile exists in the requested direction.
        const auto current=desknx::homenx::primaryOf(projection,selectedX,selectedY);
        if(current.valid()) {
            selectedX=current.x;
            selectedY=current.y;
        }
    }
}
bool moveTile(int dx,int dy) {
    Workspace& d=desks[static_cast<size_t>(deskIndex)];
    if(!desknx::workspace_ops::moveSelectedTile(d,selectedX,selectedY,dx,dy)) {
        if(itemAt(d,selectedX,selectedY)>=0)
            setStatus("MOVE BLOCKED: NO VALID DESTINATION");
        return false;
    }
    layoutUserModified=true;
    return true;
}
bool moveToDesk(int target) {
    if(target<0||target>=static_cast<int>(desks.size())||target==deskIndex)return false;
    const std::string targetName=desks[static_cast<size_t>(target)].name;
    if(!desknx::workspace_ops::moveSelectedTileToWorkspace(
           desks,deskIndex,selectedX,selectedY,target)) {
        setStatus("TARGET WORKSPACE IS FULL");
        return false;
    }
    layoutUserModified=true;
    setStatus("MOVED TO "+targetName);
    return true;
}
bool moveAcrossDesk(int step) {
    if(desks.size()<2)return false;
    const int next=(deskIndex+step+static_cast<int>(desks.size()))%static_cast<int>(desks.size());
    return moveToDesk(next);
}
void resizeTile(bool bigger) {
    Workspace& d=desks[static_cast<size_t>(deskIndex)];
    if(!desknx::workspace_ops::resizeSelectedTile(d,selectedX,selectedY,bigger)) {
        setStatus(itemAt(d,selectedX,selectedY)<0?
                  "SELECT A TILE FIRST":"RESIZE BLOCKED OR SIZE LIMIT REACHED");
        return;
    }
    layoutUserModified=true;
    saveNow();
}

bool isWidgetKind(Kind kind) {
    switch(kind) {
        case Kind::Clock: case Kind::Battery: case Kind::System:
        case Kind::Recent: case Kind::Storage: case Kind::Calendar:
        case Kind::Favorites: case Kind::GameLibrary:
        case Kind::QuickSettings: case Kind::NetworkStatus:
        case Kind::ControllerStatus:
            return true;
        default:return false;
    }
}
Tile* selectedWidgetTile() {
    if(desks.empty()||deskIndex<0||deskIndex>=static_cast<int>(desks.size()))return nullptr;
    Workspace& desk=desks[static_cast<size_t>(deskIndex)];
    const int index=itemAt(desk,selectedX,selectedY);
    if(index<0||index>=static_cast<int>(desk.tiles.size()))return nullptr;
    Tile& tile=desk.tiles[static_cast<size_t>(index)];
    return isWidgetKind(tile.kind)?&tile:nullptr;
}
void openWidgetEditor() {
    Tile* tile=selectedWidgetTile();
    if(!tile){setStatus("SELECT A WIDGET FIRST",2000);return;}
    widgetEditorKind=tile->kind;
    widgetEditorRow=0;
    widgetEditorOpen=true;
}
void closeWidgetEditor() {
    widgetEditorOpen=false;
}
int widgetEditorRowCount(Kind kind) {
    return kind==Kind::GameLibrary?8:7;
}
std::string widgetEditorStyleLabel(Kind kind,int style) {
    static const char* clock[]={"DIGITAL 24H","DIGITAL 12H","ANALOG"};
    static const char* generic[]={"STANDARD","MINIMAL","DETAILED"};
    switch(kind) {
        case Kind::Clock:return clock[std::max(0,std::min(2,style))];
        case Kind::Battery:return generic[std::max(0,std::min(2,style))];
        case Kind::System:return style==0?"OVERVIEW":style==1?"THERMAL":"FREQUENCIES";
        case Kind::Recent:return style==0?"LIST":style==1?"COVERS":"COMPACT";
        case Kind::Storage:return style==0?"FREE SPACE":style==1?"SPACE USAGE":"CAPACITY";
        case Kind::Calendar:return style==0?"MONTH":style==1?"DAY CARD":"AGENDA";
        case Kind::Favorites:return style==0?"LIST":style==1?"COVER STRIP":"COMPACT";
        case Kind::GameLibrary:return style==0?"LIST":style==1?"COVER STRIP":"COMPACT";
        case Kind::QuickSettings:return style==0?"TOGGLE GRID":style==1?"COMPACT GRID":"STATUS GRID";
        case Kind::NetworkStatus:return style==0?"CONNECTION STATUS":style==1?"SIGNAL FIRST":"DETAILS";
        case Kind::ControllerStatus:return style==0?"SUMMARY":style==1?"PLAYER LIST":"DEVICE DETAILS";
        default:return generic[std::max(0,std::min(2,style))];
    }
}
std::string widgetEditorDataLabel(unsigned bit) {
    switch(widgetEditorKind) {
        case Kind::Clock: return bit==0?"SECONDS":"SHOW DATE";
        case Kind::Battery: return bit==0?"CHARGE BAR":"JOY-CON LEVELS";
        case Kind::System: return bit==0?"TEMPERATURES":"CPU / GPU CLOCKS";
        case Kind::Recent: return bit==0?"MORE ENTRIES":"GAME COVERS";
        case Kind::Storage: return bit==0?"FREE OR USED":"USAGE BAR";
        case Kind::Calendar: return bit==0?"SHOW WEEKDAY":"SHOW TIME";
        case Kind::Favorites: return bit==0?"SHOW COVER ICONS":"SAVED COUNT";
        case Kind::GameLibrary:
            return bit==0?"RECENT FIRST":bit==1?"SHOW COVER ICONS":"RANDOM GAME ON OPEN";
        case Kind::QuickSettings: return bit==0?"SHOW BRIGHTNESS":"SHOW NETWORK STATE";
        case Kind::NetworkStatus: return bit==0?"SHOW WI-FI SIGNAL":"SHOW LINK / AIRPLANE STATE";
        case Kind::ControllerStatus: return bit==0?"SHOW PLAYER NUMBERS":"SHOW HANDHELD STATUS";
        default:return bit==0?"DATA A":"DATA B";
    }
}
bool resizeWidgetTo(int width,int height) {
    Workspace& desk=desks[static_cast<size_t>(deskIndex)];
    const int index=itemAt(desk,selectedX,selectedY);
    if(index<0)return false;
    Tile& tile=desk.tiles[static_cast<size_t>(index)];
    Tile proposed=tile;
    proposed.w=width;
    proposed.h=height;
    if(!desknx::model::placeable(desk,proposed,tile.x,tile.y,index)) {
        setStatus("WIDGET SIZE DOES NOT FIT HERE",2200);
        return false;
    }
    tile.w=width;
    tile.h=height;
    layoutUserModified=true;
    saveNow();
    return true;
}
void adjustWidgetEditor(int direction) {
    Tile* tile=selectedWidgetTile();
    if(!tile){closeWidgetEditor();return;}
    auto config=widgetConfig(*tile);
    if(direction==0)direction=1;
    const int optionCount=tile->kind==Kind::GameLibrary?3:2;
    const int refreshRow=2+optionCount;
    const int itemCountRow=refreshRow+1;
    const int finishRow=itemCountRow+1;
    switch(widgetEditorRow) {
        case 0: {
            static constexpr int sizes[][2]={{1,1},{2,1},{3,1},{2,2},{3,2},{2,3}};
            int current=0;
            for(int i=0;i<6;++i)if(tile->w==sizes[i][0]&&tile->h==sizes[i][1])current=i;
            for(int step=0;step<6;++step) {
                current=(current+direction+6)%6;
                if(resizeWidgetTo(sizes[current][0],sizes[current][1]))return;
            }
            break;
        }
        case 1:
            config.style=(config.style+direction+3)%3;
            break;
        default:
            if(widgetEditorRow>=2&&widgetEditorRow<2+optionCount) {
                desknx::widgets::toggle(config,
                    static_cast<unsigned>(widgetEditorRow-2));
            } else if(widgetEditorRow==refreshRow) {
                static constexpr int rates[]={5,15,30,60,180};
                int index=0;
                for(int i=0;i<5;++i)if(rates[i]==config.refreshSeconds)index=i;
                index=(index+direction+5)%5;
                config.refreshSeconds=rates[index];
            } else if(widgetEditorRow==itemCountRow) {
                static constexpr int counts[]={2,3,4,6};
                int index=0;
                for(int i=0;i<4;++i)if(counts[i]==config.itemCount)index=i;
                index=(index+direction+4)%4;
                config.itemCount=counts[index];
            } else if(widgetEditorRow==finishRow) {
                closeWidgetEditor();
                return;
            } else return;
            break;
    }
    tile->data=desknx::widgets::serialize(config);
    layoutUserModified=true;
    saveNow();
}
void removeTile() {
    Workspace& d=desks[static_cast<size_t>(deskIndex)];
    const int i=itemAt(d,selectedX,selectedY);
    if(i<0){setStatus("EMPTY CELL");return;}
    const std::string name=d.tiles[static_cast<size_t>(i)].title;
    d.tiles.erase(d.tiles.begin()+i);
    layoutUserModified=true;
    dragging=false;
    touchDragging=false;
    touchPressActive=false;
    touchPressFingerId=0;
    touchDragTabStart=-1;
    touchDragOffsetX=touchDragOffsetY=0;
    if(saveNow())setStatus("REMOVED: "+name);
}
void closeList();
void addSelected() {
    const auto& available=visibleCatalogueSnapshot();bool ready=false,complete=false,truncated=false;
    readCatalogueState(ready,complete,truncated);
    if(available.empty()){setStatus(complete?"NO APPS FOUND":"CATALOGUE IS STILL SCANNING",2200);return;}
    if(listIndex<0||static_cast<size_t>(listIndex)>=available.size())listIndex=0;
    Workspace& d=desks[static_cast<size_t>(deskIndex)];
    const Candidate& c=available[static_cast<size_t>(listIndex)];
    for(const auto& existing:d.tiles) {
        if(existing.kind==c.kind && existing.data==c.data) {
            // Focus the existing shortcut instead of jumping to an unrelated
            // empty cell. Close the library so the user can immediately see it.
            selectedX=existing.x;
            selectedY=existing.y;
            editing=true;
            closeList();
            lastCatalogueTap=-1;
            setStatus("ALREADY ON THIS WORKSPACE: "+c.title,2200);
            return;
        }
    }
    Tile t{c.kind,c.title,c.data,selectedX,selectedY,c.w,c.h,c.color};
    if(!placeable(d,t,t.x,t.y) && !firstFree(d,t,t.x,t.y)) {
        setStatus("WORKSPACE FULL - REMOVE A TILE BEFORE ADDING APPS",3500);
        return;
    }
    d.tiles.push_back(t);editing=true;
    layoutUserModified=true;
    std::string addStatus;
    Tile placeholder{Kind::Game,"","",0,0,1,1,0};
    int freeX=0,freeY=0;
    if(firstFree(d,placeholder,freeX,freeY)) {
        selectedX=freeX;selectedY=freeY;
        addStatus="ADDED: "+t.title+"  -  SELECT ANOTHER OR PRESS B";
    } else {
        selectedX=t.x;selectedY=t.y;closeList();
        addStatus="DESKTOP FULL - ITEM ADDED";
    }
    if(saveNow())setStatus(addStatus,2600);
}
int playStatsThreadMain(void* context) {
    SDL_SetThreadPriority(SDL_THREAD_PRIORITY_LOW);
    const char* title=static_cast<const char*>(context);
    PdmQuerySnapshot snapshot{};
    if(title)std::snprintf(snapshot.titleId,sizeof(snapshot.titleId),"%s",title);
    const u64 titleId=title?std::strtoull(title,nullptr,16):0;
    std::free(context);
    PdmPlayStatistics stats{};
    const Result initRc=pdmqryInitialize();
    Result queryRc=initRc;
    if(titleId!=0&&R_SUCCEEDED(initRc)) {
        queryRc=pdmqryQueryPlayStatisticsByApplicationId(titleId,false,&stats);
        pdmqryExit();
    }
    snapshot.initRc=static_cast<uint32_t>(initRc);
    snapshot.queryRc=static_cast<uint32_t>(queryRc);
    snapshot.available=titleId!=0&&R_SUCCEEDED(queryRc);
    if(snapshot.available) {
        snapshot.playtimeSeconds=stats.playtime/1000000000ULL;
        snapshot.lastPlayed=stats.last_timestamp_user;
        snapshot.launchCount=stats.total_launches;
    }
    if(playStatsMutex)SDL_LockMutex(playStatsMutex);
    playStatsResult=snapshot;
    if(playStatsMutex)SDL_UnlockMutex(playStatsMutex);
    SDL_AtomicSet(&playStatsDone,1);
    return 0;
}
void applyPlayStatsResult(const PdmQuerySnapshot& snapshot) {
    const std::string id=snapshot.titleId;
    if(id.empty())return;
    if(catalogueMutex)SDL_LockMutex(catalogueMutex);
    auto update=[&](Candidate& item) {
        if(item.kind!=Kind::Game||item.data!=id)return;
        item.playStatsQueried=true;
        item.playStatsAvailable=snapshot.available;
        if(snapshot.available) {
            item.playtimeSeconds=snapshot.playtimeSeconds;
            item.lastPlayed=snapshot.lastPlayed;
            item.launchCount=snapshot.launchCount;
        }
    };
    for(auto& item:catalogue)update(item);
    if(catalogueMutex)SDL_UnlockMutex(catalogueMutex);
    for(auto& item:visibleCatalogueCache)update(item);
    desknx::diag::Write("catalogue","play_stats",
        "title_id=%s init_rc=0x%08X query_rc=0x%08X available=%d",
        snapshot.titleId,snapshot.initRc,snapshot.queryRc,snapshot.available?1:0);
}
void loadPlayStatsForSelection() {
    const auto& available=visibleCatalogueSnapshot();
    if(listIndex<0||static_cast<size_t>(listIndex)>=available.size())return;
    const Candidate& selected=available[static_cast<size_t>(listIndex)];
    if(selected.kind!=Kind::Game||selected.playStatsQueried||
       !desknx::model::isTitleId(selected.data))return;
    // Debounce selection; the UI never waits for PDM IPC during navigation.
    pendingPlayStatsTitle=selected.data;
    pendingPlayStatsDue=SDL_GetTicks()+300;
    playStatsPending=true;
}
void pumpPlayStatsQuery() {
    if(playStatsThread&&SDL_AtomicGet(&playStatsDone)) {
        SDL_WaitThread(playStatsThread,nullptr);
        playStatsThread=nullptr;
        PdmQuerySnapshot result{};
        if(playStatsMutex)SDL_LockMutex(playStatsMutex);
        result=playStatsResult;
        if(playStatsMutex)SDL_UnlockMutex(playStatsMutex);
        applyPlayStatsResult(result);
    }
    if(playStatsThread||!playStatsPending||
       SDL_GetTicks()<pendingPlayStatsDue||pendingPlayStatsTitle.empty())return;
    char* request=static_cast<char*>(std::malloc(17));
    if(!request) {playStatsPending=false;return;}
    std::snprintf(request,17,"%s",pendingPlayStatsTitle.c_str());
    playStatsPending=false;
    SDL_AtomicSet(&playStatsDone,0);
    playStatsThread=SDL_CreateThread(playStatsThreadMain,"DeskNX play statistics",request);
    if(!playStatsThread) {
        std::free(request);
        setStatus("PLAY STATISTICS UNAVAILABLE",1800);
    }
}
void openList(){
    // Normal add flow opens on Games. The widget picker sets its own filter.
    if(!widgetPickerMode && catalogueFilter!=desknx::catalog_view::FilterMode::Games) {
        catalogueFilter=desknx::catalog_view::FilterMode::Games;
        ++catalogueViewRevision;
    }
    // Opening the catalogue is also useful when a workspace is full: the user
    // can inspect/filter the library before deciding what to remove. addSelected
    // performs the definitive capacity check when an app is actually added.
    listOpen=true;
    listIndex=0;
    listOffset=0;
    lastCatalogueTap=-1;
    loadPlayStatsForSelection();
}
void closeList() {
    listOpen=false;
    catalogueTouchActive=false;
    catalogueTouchMoved=false;
    catalogueTouchFingerId=0;
    if(widgetPickerMode||gameLibraryMode) {
        catalogueFilter=widgetPickerPreviousFilter;
        catalogueSort=widgetPickerPreviousSort;
        catalogueQuery=widgetPickerPreviousQuery;
        widgetPickerMode=false;
        gameLibraryMode=false;
        ++catalogueViewRevision;
        listIndex=0;
        listOffset=0;
    }
}
void openGameLibraryCatalogue() {
    widgetPickerPreviousFilter=catalogueFilter;
    widgetPickerPreviousSort=catalogueSort;
    widgetPickerPreviousQuery=catalogueQuery;
    gameLibraryMode=true;
    catalogueFilter=desknx::catalog_view::FilterMode::Games;
    catalogueSort=desknx::catalog_view::SortMode::Name;
    catalogueQuery.clear();
    ++catalogueViewRevision;
    listIndex=0;
    listOffset=0;
    openList();
    setStatus("GAME LIBRARY",1800);
}

void renameSelectedGame() {
    const auto& available=visibleCatalogueSnapshot();
    if(available.empty()||listIndex<0||static_cast<size_t>(listIndex)>=available.size())return;
    const Candidate selected=available[static_cast<size_t>(listIndex)];
    if(selected.kind!=Kind::Game){setStatus("SELECT A GAME TO RENAME",2200);return;}
    SwkbdConfig config{};
    const Result createRc=swkbdCreate(&config,0);
    if(R_FAILED(createRc)){setStatus("KEYBOARD UNAVAILABLE",2500);return;}
    swkbdConfigMakePresetDefault(&config);
    swkbdConfigSetHeaderText(&config,languageRussian?"Переименовать игру":"Rename game");
    swkbdConfigSetInitialText(&config,selected.title.c_str());
    char output[128]{};
    std::snprintf(output,sizeof(output),"%s",selected.title.c_str());
    const Result rc=showKeyboard(&config,output,sizeof(output));
    swkbdClose(&config);
    if(R_FAILED(rc))return;
    std::string name=output;
    const size_t first=name.find_first_not_of(" \t\r\n");
    if(first==std::string::npos){setStatus("GAME NAME CANNOT BE EMPTY",2200);return;}
    const size_t last=name.find_last_not_of(" \t\r\n");
    name=name.substr(first,last-first+1);
    if(name.size()>124||name.find('\t')!=std::string::npos||
       name.find('\n')!=std::string::npos||name.find('\r')!=std::string::npos) {
        setStatus("GAME NAME TOO LONG (124 UTF-8 BYTES MAX)",3000);return;
    }
    const auto old=gameNameOverrides.find(selected.data);
    const bool hadOld=old!=gameNameOverrides.end();
    const std::string oldName=hadOld?old->second:std::string{};
    if(name==selected.title)return;
    gameNameOverrides[selected.data]=name;
    if(!saveGameNameOverrides()) {
        if(hadOld)gameNameOverrides[selected.data]=oldName;
        else gameNameOverrides.erase(selected.data);
        return;
    }
    for(auto& desk:desks)for(auto& tile:desk.tiles)
        if(tile.kind==Kind::Game&&tile.data==selected.data)tile.title=name;
    ++catalogueViewRevision;
    layoutUserModified=true;
    (void)saveNow();
    setStatus("GAME RENAMED",2200);
}


void newDesk() {
    if(dragging || touchDragging) {
        setStatus("DROP THE MOVING TILE BEFORE CREATING A WORKSPACE");
        return;
    }
    if(desks.size()>=MAX_DESKS){setStatus("MAXIMUM OF 12 WORKSPACES");return;}
    int suffix=1;
    std::string name;
    bool exists=true;
    while(exists) {
        name="Workspace "+std::to_string(suffix++);
        exists=false;
        for(const auto& desk:desks) if(desk.name==name){exists=true;break;}
    }
    desks.push_back(Workspace{name,{}});
    markWorkspaceSwitchBegin();
    deskIndex=static_cast<int>(desks.size())-1;
    layoutUserModified=true;
    selectedX=selectedY=0;editing=true;
    if(saveNow())setStatus("NEW WORKSPACE CREATED - PRESS Y TO ADD ITEMS");
}
void renameDesk() {
    if(dragging || touchDragging) {
        setStatus("DROP THE MOVING TILE BEFORE RENAMING");
        return;
    }
    const Uint64 keyboardStarted=SDL_GetTicks64();
    SwkbdConfig kbd{};
    const Result keyboardCreateRc=swkbdCreate(&kbd,0);
    desknx::diag::Write("keyboard","rename_create","rc=0x%08X elapsed_ms=%llu",
        static_cast<unsigned int>(keyboardCreateRc),static_cast<unsigned long long>(SDL_GetTicks64()-keyboardStarted));
    if(R_FAILED(keyboardCreateRc)){setStatus("KEYBOARD UNAVAILABLE");return;}
    swkbdConfigMakePresetDefault(&kbd);
    swkbdConfigSetHeaderText(&kbd,languageRussian?"Переименовать рабочий стол":"Rename workspace");
    swkbdConfigSetInitialText(&kbd,desks[static_cast<size_t>(deskIndex)].name.c_str());
    // DESKNX3 stores up to 31 UTF-8 codepoints (124 bytes). The larger
    // input buffer permits 31 four-byte characters without truncation.
    char result[128]{};
    const Result rc=showKeyboard(&kbd,result,sizeof(result));
    swkbdClose(&kbd);
    if(R_FAILED(rc)||!result[0])return;
    std::string name=result;
    const size_t first=name.find_first_not_of(" \t\r\n");
    if(first==std::string::npos) {
        setStatus("WORKSPACE NAME CANNOT BE EMPTY");
        return;
    }
    const size_t last=name.find_last_not_of(" \t\r\n");
    name=name.substr(first,last-first+1);
    if(!desknx::workspace_ops::isValidWorkspaceName(name)) {
        setStatus("NAME LIMIT: 31 CHARACTERS / 124 UTF-8 BYTES");
        return;
    }
    for(size_t i=0;i<desks.size();++i) {
        if(i!=static_cast<size_t>(deskIndex)&&desks[i].name==name) {
            setStatus("WORKSPACE NAME ALREADY EXISTS");
            return;
        }
    }
    if(desks[static_cast<size_t>(deskIndex)].name==name)return;
    desks[static_cast<size_t>(deskIndex)].name=name;
    layoutUserModified=true;
    if(saveNow())setStatus("WORKSPACE RENAMED");
}
void cancelDeleteWorkspace() { deletePrompt=false; }
void confirmDeleteWorkspace() {
    if(deskIndex<0||deskIndex>=static_cast<int>(desks.size())) {
        deletePrompt=false; return;
    }
    if(!desknx::workspace_ops::deleteWorkspace(desks,deskIndex,deskIndex)) {
        deletePrompt=false; setStatus("AT LEAST ONE WORKSPACE IS REQUIRED"); return;
    }
    deletePrompt=false; layoutUserModified=true; selectedX=selectedY=0;
    dragging=false;touchDragging=false;touchPressActive=false;touchPressFingerId=0;
    touchDragOffsetX=touchDragOffsetY=0;touchDragTabStart=-1;
    if(saveNow())setStatus("WORKSPACE DELETED");
}
void deleteDesk() {
    if(dragging || touchDragging) {
        setStatus("DROP THE MOVING TILE BEFORE DELETING A WORKSPACE");
        return;
    }
    if(desks.size()<=1){setStatus("AT LEAST ONE WORKSPACE IS REQUIRED");return;}
    workspaceDeleteFocus=desknx::ui::WorkspaceDeleteConfirmationInitialFocus;
    deletePrompt=true;
}
void openWorkspacePicker(bool moveTile) {
    if(moveTile) {
        const Workspace& current=desks[static_cast<size_t>(deskIndex)];
        if(!editing || itemAt(current,selectedX,selectedY)<0) {
            setStatus("SELECT A TILE IN EDIT MODE FIRST");
            return;
        }
    }
    workspacePickerMoveTile=moveTile;
    workspacePickerIndex=deskIndex;
    workspacePickerOffset=desknx::ui::WorkspacePickerLayout::offsetForSelection(
        workspacePickerIndex,workspacePickerOffset,static_cast<int>(desks.size()));
    workspacePicker=true;
}
void selectWorkspace(int target) {
    if(target<0||target>=static_cast<int>(desks.size()))return;
    const std::string targetName=desks[static_cast<size_t>(target)].name;
    if(workspacePickerMoveTile) {
        if(target==deskIndex) {
            setStatus("CHOOSE A DIFFERENT WORKSPACE");
            return;
        }
        if(!moveToDesk(target))return;
        workspacePicker=false;
        if(saveNow())setStatus("MOVED TO "+targetName);
        return;
    }
    workspacePicker=false;
    if(target==deskIndex) {
        setStatus("ALREADY ON "+targetName);
        return;
    }
    markWorkspaceSwitchBegin();
    deskIndex=target;
    scheduleActiveWorkspaceSave();
    setStatus(targetName);
}
bool canMoveSelectedTileToWorkspace() {
    if(!editing||deskIndex<0||deskIndex>=static_cast<int>(desks.size()))return false;
    const Workspace& current=desks[static_cast<std::size_t>(deskIndex)];
    return itemAt(current,selectedX,selectedY)>=0;
}
void activateWorkspaceMenuAction(desknx::ui::WorkspaceMenuAction action) {
    using Action=desknx::ui::WorkspaceMenuAction;
    if(action==Action::None)return;
    if(action==Action::MoveSelectedTile&&!canMoveSelectedTileToWorkspace()) {
        setStatus(languageRussian?"СНАЧАЛА ВЫБЕРИТЕ ПЛИТКУ В РЕЖИМЕ РЕДАКТИРОВАНИЯ":"SELECT A TILE IN EDIT MODE FIRST");
        return;
    }
    workspaceMenu=false;
    switch(action) {
        case Action::OpenWorkspace:openWorkspacePicker(false);break;
        case Action::MoveSelectedTile:openWorkspacePicker(true);break;
        case Action::CustomizeWorkspace:workspaceSettingsMenu=true;workspaceSettingsIndex=0;break;
        case Action::RenameWorkspace:renameDesk();break;
        case Action::DeleteWorkspace:deleteDesk();break;
        case Action::Cancel:break;
        case Action::None:break;
    }
}
bool sameAccountUid(const AccountUid& a,const AccountUid& b) {
    return a.uid[0]==b.uid[0]&&a.uid[1]==b.uid[1];
}

bool initializeAccountService() {
    if(accountServiceReady) return true;
#ifdef DESKNX_SYSTEM_APPLET
    const Result rc=accountInitialize(AccountServiceType_System);
#else
    const Result rc=accountInitialize(AccountServiceType_Application);
#endif
    accountServiceReady=R_SUCCEEDED(rc);
    desknx::diag::Write("account","service_init",
                        "rc=0x%08X ready=%d",
                        static_cast<unsigned int>(rc),accountServiceReady?1:0);
    return accountServiceReady;
}

void loadConsoleUsers() {
    consoleUsers.clear();
    if(!initializeAccountService()) {
        consoleUsersLoaded=false;
        selectedUserLabel="SELECT PLAYER";
        return;
    }
    consoleUsersLoaded=true;
    AccountUid users[8]{};
    s32 actual=0;
    const Result listRc=accountListAllUsers(users,8,&actual);
    if(R_FAILED(listRc)||actual<=0) {
        consoleUsersLoaded=false; // Retry only when the user opens the profile picker.
        selectedUserLabel="SELECT PLAYER";
        desknx::diag::Write("account","list_users_failed",
                            "rc=0x%08X count=%d",
                            static_cast<unsigned int>(listRc),actual);
        return;
    }
    const s32 count=std::min<s32>(actual,8);
    for(s32 i=0;i<count;++i) {
        if(!accountUidIsValid(&users[i])) continue;
        ConsoleUserProfile entry{};
        entry.uid=users[i];
        entry.nickname="Player "+std::to_string(i+1);
        AccountProfile profile{};
        if(R_SUCCEEDED(accountGetProfile(&profile,users[i]))) {
            AccountProfileBase base{};
            AccountUserData data{};
            if(R_SUCCEEDED(accountProfileGet(&profile,&data,&base))) {
                if(base.nickname[0]!='\0') entry.nickname=base.nickname;
            }
            accountProfileClose(&profile);
        }
        consoleUsers.push_back(std::move(entry));
    }
#ifdef DESKNX_SYSTEM_APPLET
    if(g_backendHasUser&&accountUidIsValid(&g_backendUser)) {
        uiSelectedUser=g_backendUser;
        uiHasSelectedUser=true;
    }
#endif
    if(!uiHasSelectedUser) {
        AccountUid preselected{};
        if(R_SUCCEEDED(accountGetPreselectedUser(&preselected))&&
           accountUidIsValid(&preselected)) {
            uiSelectedUser=preselected;
            uiHasSelectedUser=true;
        }
#ifdef DESKNX_SYSTEM_APPLET
        else if(!consoleUsers.empty()) {
            // The HOME backend selects a valid account before opening the
            // menu; the first-user fallback is only for backend recovery.
            uiSelectedUser=consoleUsers.front().uid;
            uiHasSelectedUser=true;
        }
#endif
    }
#ifdef DESKNX_SYSTEM_APPLET
    if(!g_backendHasUser&&uiHasSelectedUser) {
        g_backendUser=uiSelectedUser;
        g_backendHasUser=true;
    }
#endif
#ifdef DESKNX_SYSTEM_APPLET
    selectedUserLabel="SELECT PLAYER";
#else
    // Do not display an arbitrary first account as selected: standalone
    // launches only inherit the profile selected by Horizon.
    selectedUserLabel="SYSTEM PLAYER";
#endif
    for(const auto& user:consoleUsers) {
        if(uiHasSelectedUser&&sameAccountUid(user.uid,uiSelectedUser)) {
            selectedUserLabel=user.nickname;
            break;
        }
    }
    desknx::diag::Write("account","profiles_loaded","count=%zu active_valid=%d",
                        consoleUsers.size(),uiHasSelectedUser?1:0);
}

void selectConsoleUser(int index) {
    if(index<0||index>=static_cast<int>(consoleUsers.size())) return;
    const ConsoleUserProfile selected=consoleUsers[static_cast<size_t>(index)];
    if(!accountUidIsValid(&selected.uid)) {
        setStatus("INVALID USER PROFILE",3000);
        return;
    }
#ifdef DESKNX_SYSTEM_APPLET
    const Result rc=sendIpc([&]{return desknx::ipc::SendSelectUser(selected.uid);});
    if(R_FAILED(rc)) {
        setStatus("USER SELECTION FAILED",3500);
        desknx::diag::Write("account","select_user_failed","rc=0x%08X",
                            static_cast<unsigned int>(rc));
        return;
    }
    g_backendUser=selected.uid;
    g_backendHasUser=true;
#endif
    uiSelectedUser=selected.uid;
    uiHasSelectedUser=true;
    selectedUserLabel=selected.nickname;
    userPickerOpen=false;
    setStatus("PLAYER: "+selected.nickname,3000);
    desknx::diag::Write("account","selected_user","selection_valid=1");
}

void openUserProfile() {
#ifndef DESKNX_SYSTEM_APPLET
    // The standalone NRO cannot pass an arbitrary AccountUid through the
    // public application-launch API. Keep the Horizon-preselected profile
    // visible, but do not offer a selector that would not affect game launch.
    setStatus(languageRussian?
        "ПРОФИЛЬ ИГРОКА ВЫБИРАЕТ СИСТЕМА":
        "PLAYER PROFILE IS CONTROLLED BY HORIZON",3500);
    return;
#else
    if(!consoleUsersLoaded||!accountServiceReady) loadConsoleUsers();
    if(consoleUsers.empty()) {
        setStatus("ACCOUNT PROFILES UNAVAILABLE",3500);
        return;
    }
    userPickerIndex=0;
    if(uiHasSelectedUser) {
        for(size_t i=0;i<consoleUsers.size();++i) {
            if(sameAccountUid(consoleUsers[i].uid,uiSelectedUser)) {
                userPickerIndex=static_cast<int>(i);
                break;
            }
        }
    }
    userPickerOpen=true;
#endif
}
void closeWorkspaceSettingsMenu() {
    workspaceSettingsMenu=false;
    if(workspaceSettingsReturnToLauncher) {
        workspaceSettingsReturnToLauncher=false;
        appSettingsMenu=true;
    }
}

void activateWorkspaceAppearance(int action,int direction=1) {
    if(deskIndex<0||deskIndex>=static_cast<int>(desks.size()))return;
    Workspace& desk=desks[static_cast<size_t>(deskIndex)];
    switch(action) {
        case 0: openMediaPicker(MediaPickerType::WorkspaceBackground); return;
        case 1: desk.backgroundFit=(desk.backgroundFit+direction+3)%3; break;
        case 2: desk.artworkMode=(desk.artworkMode+direction+3)%3; break;
        case 3: {
            static const int steps[]={0,96,160,196,232};
            int position=3;
            for(int i=0;i<5;++i)if(steps[i]==desk.labelOpacity){position=i;break;}
            position=(position+direction+5)%5;
            desk.labelOpacity=steps[position];
            break;
        }
        case 4: {
            const int count=static_cast<int>(COLORS.size())+1;
            const int current=desk.accentColor+1;
            desk.accentColor=(current+direction+count)%count-1;
            break;
        }
        case 5:
            workspaceAppearanceResetFocus=desknx::ui::WorkspaceAppearanceResetConfirmationLayout::initialFocus;
            workspaceAppearanceResetPrompt=true;
            return;
        case 6: closeWorkspaceSettingsMenu();return;
        default:return;
    }
    layoutUserModified=true;
    if(saveNow())setStatus(languageRussian?"ОФОРМЛЕНИЕ СОХРАНЕНО":"DESKTOP APPEARANCE SAVED");
}
void applyWorkspaceAppearanceReset() {
    if(deskIndex<0||deskIndex>=static_cast<int>(desks.size()))return;
    Workspace& desk=desks[static_cast<std::size_t>(deskIndex)];
    desk.backgroundPath.clear();desk.backgroundFit=0;desk.artworkMode=0;
    desk.labelOpacity=196;desk.accentColor=-1;
    workspaceAppearanceResetPrompt=false;
    layoutUserModified=true;
    if(saveNow())setStatus(languageRussian?"ОФОРМЛЕНИЕ РАБОЧЕГО СТОЛА СБРОШЕНО":"WORKSPACE APPEARANCE RESET");
}

void adjustAppSettingsRow(int action,int direction) {
    switch(action) {
        case 3: cycleTheme(direction); return;
        case 4: cycleAccent(direction); return;
        case 12:
            iconStyle=(iconStyle+direction+3)%3;
            break;
        case 14: case 15:
            setStatus(languageRussian?"СТИЛЬ ОПРЕДЕЛЯЕТСЯ ТЕМОЙ":"STYLE IS DEFINED BY THEME");
            return;
        case 16: {
            if(!gUiComponents.designSystem().glassSurfaces) {
                setStatus(languageRussian
                    ? "В WINDOWS 98 ПРОЗРАЧНОСТЬ НЕ ИСПОЛЬЗУЕТСЯ"
                    : "WINDOWS 98 USES OPAQUE CLASSIC SURFACES");
                return;
            }
            const int levels[]={64,112,160,208,255};
            int pos=0;
            while(pos<5&&levels[pos]!=surfaceOpacity)++pos;
            if(pos>=5)pos=4;
            surfaceOpacity=levels[(pos+direction+5)%5];
            break;
        }
        case 17:
            selectionStyle=(selectionStyle+direction+4)%4;
            break;
        case 18:
            changeMotionMode(direction);
            break;
        default:
            return;
    }
    applyThemePalette();
    scheduleLauncherSettingsSave();
}

void applyAppearanceReset() {
    const bool fontLoadInProgress=gFontRenderer.isLoadingCustomFont();
    bool fontResetSucceeded=false;
    wallpaperPath.clear();
    if(!fontLoadInProgress) {
        fontResetSucceeded=gFontRenderer.setCustomFont("");
        if(fontResetSucceeded)fontPath.clear();
    }
    iconPackPath.clear();
    themeIndex=0;accentColorIndex=-1;iconStyle=0;
    headerStyle=0;dockStyle=0;surfaceOpacity=255;
    selectionStyle=0;motionEffects=false;
    gMotionController.setMode(desknx::ui::MotionMode::Reduced);
    (void)loadWallpaperTexture("");
    gIconCache.setCustomIconPackDir("");
    applyThemePalette();
    scheduleLauncherSettingsSave(0);
    if(fontLoadInProgress)
        setStatus(languageRussian
            ?"ОФОРМЛЕНИЕ СБРОШЕНО; ДОЖДИТЕСЬ ЗАГРУЗКИ ШРИФТА И ПОВТОРИТЕ СБРОС"
            :"APPEARANCE RESET; WAIT FOR FONT LOAD AND REPEAT TO RESET FONT",5000);
    else if(!fontResetSucceeded)
        setStatus(languageRussian
            ?"ОФОРМЛЕНИЕ СБРОШЕНО; НЕ УДАЛОСЬ СБРОСИТЬ ШРИФТ"
            :"APPEARANCE RESET; FONT RESET FAILED",5000);
    else
        setStatus(languageRussian?"ОФОРМЛЕНИЕ СБРОШЕНО":"APPEARANCE RESET");
}

void selectAppSettingsCategory(int category) {
    const int safeCategory=std::max(0,std::min(
        desknx::ui::SettingsCategoryLayout::CategoryCount-1,category));
    appSettingsCategory=safeCategory;
    appSettingsIndex=desknx::ui::SettingsCategoryLayout::settingIndex(
        appSettingsCategory,0);
    appSettingsOffset=0;
}

void activateAppSettings(int action) {
    if(action==6||action==7||action==19)appSettingsMenu=false;
    switch(action) {
        case 0: openMediaPicker(MediaPickerType::Wallpaper); break;
        case 1: openMediaPicker(MediaPickerType::Font); break;
        case 2: openMediaPicker(MediaPickerType::IconPack); break;
        case 3: cycleTheme(1); break;
        case 4: cycleAccent(1); break;
        case 5: editSteamGridDbApiKey(); break;
        case 6:
            widgetPickerPreviousFilter=catalogueFilter;
            widgetPickerPreviousSort=catalogueSort;
            widgetPickerPreviousQuery=catalogueQuery;
            widgetPickerMode=true;
            editing=true;
            catalogueFilter=desknx::catalog_view::FilterMode::Widgets;
            catalogueQuery.clear();
            ++catalogueViewRevision;
            openList();
            setStatus("CHOOSE A WIDGET TO ADD");
            break;
        case 7:
            workspaceMenu=true;
            workspaceMenuIndex=0;
            break;
        case 8:
            editing=!editing;
            if(!editing&&dragging){dragging=false;saveNow();}
            setStatus(editing?"EDIT MODE ENABLED":"EDIT MODE CLOSED");
            break;
        case 9: restartCatalogueScan(); break;
        case 10:
            resetAppearanceFocus=1;
            resetAppearancePrompt=true;
            break;
        case 11:
            languageRussian=!languageRussian;
            scheduleLauncherSettingsSave(0);
            setStatus(languageRussian?"ЯЗЫК: РУССКИЙ":"LANGUAGE: ENGLISH");
            break;
        case 12:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18: {
            switch(action) {
                case 12: iconStyle=(iconStyle+1)%3; break;
                case 14: case 15:
                    setStatus(languageRussian?"СТИЛЬ ОПРЕДЕЛЯЕТСЯ ТЕМОЙ":"STYLE IS DEFINED BY THEME");
                    break;
                case 16: {
                    if(!gUiComponents.designSystem().glassSurfaces) {
                        setStatus(languageRussian?"В WINDOWS 98 ПРОЗРАЧНОСТЬ НЕ ИСПОЛЬЗУЕТСЯ":
                            "WINDOWS 98 USES OPAQUE CLASSIC SURFACES");
                        break;
                    }
                    const int levels[]={64,112,160,208,255};
                    int pos=0;while(pos<4&&levels[pos]!=surfaceOpacity)++pos;
                    surfaceOpacity=levels[(pos+1)%5];
                    break;
                }
                case 17: selectionStyle=(selectionStyle+1)%4; break;
                case 18: changeMotionMode(1); break;
                default: break;
            }
            applyThemePalette();
            scheduleLauncherSettingsSave(0);
            break;
        }
        case 13:
            diagnosticsOpen=true;
            refreshDiagnosticsSnapshot(true);
            break;
        case 19:
            workspaceSettingsReturnToLauncher=true;
            workspaceSettingsMenu=true;
            workspaceSettingsIndex=0;
            setStatus(languageRussian
                ?"НАСТРОЙКИ ТЕКУЩЕГО РАБОЧЕГО СТОЛА"
                :"CURRENT WORKSPACE SETTINGS");
            break;
        default: break;
    }
}
void launch(const Tile& t);
void activateWidget(const Tile& t) {
    desknx::diag::Write("widgets","activate_begin",
        "kind=%s title=%s width=%d height=%d",
        typeName(t.kind).c_str(),t.title.c_str(),t.w,t.h);
    switch(t.kind) {
        case Kind::Battery:
            refreshBattery();
            diagnosticsOpen=true;
            refreshDiagnosticsSnapshot(true);
            break;
        case Kind::Storage:
            diagnosticsOpen=true;
            refreshDiagnosticsSnapshot(true);
            break;
        case Kind::Calendar:
            if(widgetConfig(t).style==1)editCalendarNote();
            else setStatus(clockText(true),3000);
            break;
        case Kind::System:
            refreshSystemMonitor();
            diagnosticsOpen=true;
            refreshDiagnosticsSnapshot(true);
            break;
        case Kind::Clock:
            setStatus(clockText(true),3500);
            break;
        case Kind::QuickSettings:
        case Kind::NetworkStatus:
            openQuickSettings();
            break;
        case Kind::Recent:
            if(recentLaunches.empty())setStatus("NO RECENT LAUNCHES YET");
            else {recentIndex=0;recentOpen=true;}
            break;
        case Kind::Favorites:
            openFavorites();
            break;
        case Kind::GameLibrary: {
            const auto config=widgetConfig(t);
            if(desknx::widgets::enabled(config,2)) {
                const auto all=catalogueSnapshot();
                const std::size_t gameCount=static_cast<std::size_t>(
                    std::count_if(all.begin(),all.end(),[](const Candidate& item) {
                        return item.kind==Kind::Game;
                    }));
                const auto games=gameLibraryTiles(gameCount,
                    desknx::widgets::enabled(config,0));
                if(games.empty()) {
                    setStatus(languageRussian?"НЕТ УСТАНОВЛЕННЫХ ИГР":
                        "NO INSTALLED GAMES");
                } else {
                    static std::uint32_t randomState=0xA341316Cu;
                    randomState^=static_cast<std::uint32_t>(SDL_GetTicks64());
                    randomState^=randomState<<13;
                    randomState^=randomState>>17;
                    randomState^=randomState<<5;
                    const Tile selected=games[randomState%games.size()];
                    setStatus(std::string(languageRussian?"СЛУЧАЙНАЯ ИГРА: ":"RANDOM GAME: ")+
                        selected.title,2200);
                    launch(selected);
                }
            } else {
                openGameLibraryCatalogue();
            }
            break;
        }
        default:
            setStatus("WIDGET ACTION UNAVAILABLE");
            break;
    }
    desknx::diag::Write("widgets","activate_end","kind=%s modal=%d",
        typeName(t.kind).c_str(),gSurfaceManager.hasBlockingSurface()?1:0);
}

void launch(const Tile& t) {
    desknx::diag::Write("launch", "requested", "kind=%s",
        t.kind == Kind::Game ? "game" : t.kind == Kind::Nro ? "homebrew" : "widget");
    if (t.kind == Kind::Unsupported) {
        setStatus("UNSUPPORTED TILE TYPE: " + t.unknownTypeCode, 3500);
        return;
    }
    if(t.kind!=Kind::Game && t.kind!=Kind::Nro) {
        // Widgets are UI components, never application launch targets. Keep
        // them out of the HOME/NS/chain-load path that owns game and NRO launches.
        activateWidget(t);
        return;
    }
    drainLauncherSettingsSave();
    if(t.kind==Kind::Game) {
        if(!desknx::model::isTitleId(t.data)){setStatus("INVALID TITLE ID");return;}
        const u64 id=std::strtoull(t.data.c_str(),nullptr,16);
        if(id==0){setStatus("INVALID TITLE ID");return;}
#ifdef DESKNX_SYSTEM_APPLET
        if(g_backendAppSuspended&&g_backendAppTitle==id) {
            if(!saveLayout())return;
            const Result resumeRc=sendIpc([]{
                return desknx::ipc::Send(desknx::ipc::Command::ReturnToGame);
            });
            if(R_FAILED(resumeRc)) {
                setStatus("RETURN TO GAME FAILED",3500);
                return;
            }
            appletRequestExitToSelf();
            running=false;
            return;
        }
        // Persist the user's workspace before sending a launch request that
        // closes this HOME applet. Never discard unsaved edits on the way out.
        if(!saveLayout())return;
        // Use the profile selected in the launcher. Respect NACP's explicit
        // "no user" value; unknown metadata keeps the safe legacy behavior and
        // receives the selected profile.
        const AccountUid uid=(g_backendHasUser&&accountUidIsValid(&g_backendUser))
            ?g_backendUser:(uiHasSelectedUser?uiSelectedUser:AccountUid{});
        NsApplicationControlData launchControl{};
        u64 launchControlSize=0;
        const Result launchControlRc=desknx::slaunch::ReadControlData(
            id,launchControl,launchControlSize);
        const bool nacpPolicyAvailable=R_SUCCEEDED(launchControlRc);
        const bool nacpRequestsUser=!nacpPolicyAvailable||
            launchControl.nacp.startup_user_account!=0;
        const bool hasChosenUser=accountUidIsValid(&uid);
        // Respect games that intentionally own their player selector. For
        // titles requesting a Nintendo user, pass the selected DeskNX profile.
        const u64 flags=desknx::ipc::rules::LaunchFlagsForTitle(
            nacpPolicyAvailable,nacpRequestsUser,hasChosenUser);
        desknx::diag::Write("launch","player_policy",
            "title_id=%016llX nacp_rc=0x%08X startup_user=%u has_user=%d flags=0x%llX",
            static_cast<unsigned long long>(id),
            static_cast<unsigned int>(launchControlRc),
            R_SUCCEEDED(launchControlRc)?launchControl.nacp.startup_user_account:255,
            hasChosenUser?1:0,static_cast<unsigned long long>(flags));
        desknx::diag::Write("launch","player_policy_result",
            "nacp_known=%d nacp_requests_user=%d selected_uid_valid=%d preselection=%s",
            nacpPolicyAvailable?1:0,nacpRequestsUser?1:0,hasChosenUser?1:0,
            (flags&desknx::ipc::LaunchFlagNoPreuser)?"game_owned":
            ((flags&desknx::ipc::LaunchFlagHasUser)?"launcher_user":"backend_default"));
        desknx::diag::Write("launch", "game_ipc_begin", "title_id=%016llX",
                            static_cast<unsigned long long>(id));
        const Result rc=sendIpc([&]{return desknx::ipc::SendLaunchTitle(id,flags,uid);});
        desknx::diag::Write("launch", "game_ipc_end", "rc=0x%08X",
                            static_cast<unsigned int>(rc));
        if(R_FAILED(rc)) {
            char b[72]{};
            std::snprintf(b,sizeof(b),"SYSTEM BACKEND REQUEST FAILED: 0X%08X",static_cast<unsigned int>(rc));
            setStatus(b,4000);
            return;
        }
        recordRecentLaunch(t);
        drainAuxiliarySaves();
        appletRequestExitToSelf();
        running=false;
#else
        // Do not leave the process while a queued workspace snapshot is still
        // being written. This is a deliberate launch-time flush, not frame I/O.
        if(activeWorkspaceMarkerPending) (void)flushActiveWorkspaceSave();
        drainAsyncLayoutSaver();
        // NS was initialized once during launcher startup and is shared with the
        // catalogue worker. Do not initialize/exit the process-wide service
        // around a single launch request: doing so can invalidate the worker's
        // live session if the request is rejected and the launcher stays open.
        desknx::diag::Write("launch", "applet_launch_request_begin",
            "title_id=%016llX applet_type=%d user_policy=system_preselected",
            static_cast<unsigned long long>(id),
            static_cast<int>(appletGetAppletType()));
        // The public libnx API accepts an optional AppletStorage here, not an
        // AccountUid. User selection is only available through the HOME/system
        // backend; standalone applications use Horizon's preselected user.
        const Result rc=appletRequestLaunchApplication(id,nullptr);
        desknx::diag::Write("launch", "applet_launch_request_end",
            "title_id=%016llX rc=0x%08X",
            static_cast<unsigned long long>(id),static_cast<unsigned int>(rc));
        if(R_FAILED(rc)) {
            char b[64]{};
            std::snprintf(b,sizeof(b),"GAME LAUNCH FAILED: 0X%08X",
                          static_cast<unsigned int>(rc));
            setStatus(b,4000);
        } else {
            recordRecentLaunch(t);
            drainAuxiliarySaves();
            setStatus("LAUNCH REQUEST ACCEPTED");
        }
#endif
        return;
    }
    if(t.kind==Kind::Nro) {
        if(!isSafeNroPath(t.data)){setStatus("INVALID OR MISSING NRO PATH",3500);return;}
#ifdef DESKNX_SYSTEM_APPLET
        // Persist workspace changes before leaving HOME for the backend loader.
        if(!saveLayout())return;
        desknx::diag::Write("launch", "homebrew_ipc_begin", "path_valid=1");
        const Result rc=sendIpc([&]{return desknx::ipc::SendLaunchHomebrew(t.data.c_str(),"");});
        desknx::diag::Write("launch", "homebrew_ipc_end", "rc=0x%08X",
                            static_cast<unsigned int>(rc));
        if(R_FAILED(rc)) {
            char b[72]{};
            std::snprintf(b,sizeof(b),"HOMEBREW REQUEST FAILED: 0X%08X",static_cast<unsigned int>(rc));
            setStatus(b,4000);
            return;
        }
        recordRecentLaunch(t);
        drainAuxiliarySaves();
        appletRequestExitToSelf();
        running=false;
#else
        if(activeWorkspaceMarkerPending) (void)flushActiveWorkspaceSave();
        drainAsyncLayoutSaver();
        if(!envHasNextLoad()){
            desknx::diag::Write("launch", "homebrew_rejected", "reason=next_load_unavailable");
            setStatus("NRO CHAIN-LOAD UNAVAILABLE; USE HBMENU TAKEOVER",4500);return;
        }
        const Result nextLoadRc = envSetNextLoad(t.data.c_str(),"");
        desknx::diag::Write("launch", "homebrew_next_load", "rc=0x%08X",
                            static_cast<unsigned int>(nextLoadRc));
        if(R_FAILED(nextLoadRc)){setStatus("CANNOT PREPARE NEXT NRO");return;}
        recordRecentLaunch(t);
        drainAuxiliarySaves();
        appletRequestExitToSelf();
#endif
        return;
    }
    if(t.kind==Kind::Battery) {
        setStatus(battery>=0?"BATTERY: "+std::to_string(battery)+"%":"BATTERY STATUS UNAVAILABLE");
    } else if(t.kind==Kind::Storage) {
        setStatus(storageStatsAvailable?"SD STORAGE: "+std::to_string(sdFreeBytes/(1024u*1024u))+" MB FREE":"SD STORAGE UNAVAILABLE");
    } else if(t.kind==Kind::Calendar) {
        setStatus(clockText(true),3000);
    } else if(t.kind==Kind::System) {
        const u32 firmware=hosversionGet();
        char detail[128]{};
        std::snprintf(detail,sizeof(detail),"SYSTEM %.1f C  CPU %u MHz  GPU %u MHz",
            systemSocTemperatureAvailable?systemSocTemperature:0.0f,
            systemCpuClockAvailable?systemCpuClockHz/1000000u:0u,
            systemGpuClockAvailable?systemGpuClockHz/1000000u:0u);
        if(!systemSocTemperatureAvailable&& !systemCpuClockAvailable && !systemGpuClockAvailable)
            std::snprintf(detail,sizeof(detail),"SYSTEM FIRMWARE %u.%u.%u",
                HOSVER_MAJOR(firmware),HOSVER_MINOR(firmware),HOSVER_MICRO(firmware));
        setStatus(detail,3500);
    } else if(t.kind==Kind::Clock) {
        setStatus("LOCAL TIME: "+clockText(),2500);
    } else if(t.kind==Kind::Recent) {
        if(recentEntriesForModal().empty())setStatus("NO RECENT GAMES YET");
        else openRecentGames();
    } else if(t.kind==Kind::Favorites) {
        openFavorites();
    } else if(t.kind==Kind::GameLibrary) {
        openGameLibraryCatalogue();
    } else setStatus(lastLaunched);
}
void keyInput(u64 keys, bool fromRepeat) {
    using desknx::ui::SurfaceId;
    refreshSurfaceManager();
    cancelStaleModalTouchCaptures();
    // A live touch gesture owns focus until its initiating finger is released.
    // Keep this policy centralized: missing one modal's tracker here allows a
    // controller event to race a still-active pointer gesture.
    if(!desknx::input::controllerInputAllowed({
        touchPressActive, catalogueTouchActive, modalListTouchTracking,
        settingsTouchTracking, steamGridDbTouchTracking, gUiPointerCapture.active()
    }))return;
    if(gSurfaceManager.isTop(SurfaceId::QuickSettings)) {
        if(keys&HidNpadButton_B){closeQuickSettings();return;}
        if(keys&HidNpadButton_Up)quickSettingsIndex=(quickSettingsIndex+4)%5;
        if(keys&HidNpadButton_Down)quickSettingsIndex=(quickSettingsIndex+1)%5;
        if(quickSettingsIndex==4) {
            if(keys&HidNpadButton_Left)adjustQuickBrightness(-1);
            if(keys&HidNpadButton_Right)adjustQuickBrightness(1);
            if(keys&HidNpadButton_A)adjustQuickBrightness(1);
        } else if(keys&HidNpadButton_A)toggleQuickSetting(quickSettingsIndex);
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::WidgetEditor)) {
        if(keys&HidNpadButton_B){closeWidgetEditor();return;}
        const int rows=widgetEditorRowCount(widgetEditorKind);
        if(keys&HidNpadButton_Up)widgetEditorRow=(widgetEditorRow+rows-1)%rows;
        if(keys&HidNpadButton_Down)widgetEditorRow=(widgetEditorRow+1)%rows;
        if(keys&HidNpadButton_Left)adjustWidgetEditor(-1);
        if(keys&HidNpadButton_Right)adjustWidgetEditor(1);
        if(keys&HidNpadButton_A)adjustWidgetEditor(1);
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::Favorites)) {
        if(keys&HidNpadButton_B){favoritesOpen=false;return;}
        favoritesView=favoriteTiles();
        const int count=static_cast<int>(favoritesView.size());
        if(count<=0) {
            if(keys&HidNpadButton_A){favoritesOpen=false;openList();}
            return;
        }
        favoritesIndex=std::max(0,std::min(favoritesIndex,count-1));
        if(keys&HidNpadButton_Up)favoritesIndex=(favoritesIndex-1+count)%count;
        if(keys&HidNpadButton_Down)favoritesIndex=(favoritesIndex+1)%count;
        favoritesOffset=desknx::ui::ModalListLayout::offsetForSelection(
            favoritesIndex,favoritesOffset,count);
        if(keys&HidNpadButton_Minus) {
            const Tile selected=favoritesView[static_cast<std::size_t>(favoritesIndex)];
            (void)toggleFavorite(selected);
            favoritesView=favoriteTiles();
            const int remaining=static_cast<int>(favoritesView.size());
            favoritesIndex=remaining>0?std::min(favoritesIndex,remaining-1):0;
            favoritesOffset=desknx::ui::ModalListLayout::offsetForSelection(
                favoritesIndex,favoritesOffset,remaining);
            return;
        }
        if(keys&HidNpadButton_A&&favoritesIndex<count) {
            const Tile selected=favoritesView[static_cast<std::size_t>(favoritesIndex)];
            favoritesOpen=false;
            launch(selected);
        }
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::SteamGridDb)) {
        if(keys&HidNpadButton_B){steamGridDbClosePicker();return;}
        if(steamGridDbApplyPending)return;
        if(steamGridDbPickerView==SteamGridDbPickerView::Matches) {
            const auto state=gSteamGridDbService.snapshot();
            const int count=static_cast<int>(state.games.size());
            if(count>0&&(keys&HidNpadButton_Up)) {
                steamGridDbMatchIndex=(steamGridDbMatchIndex-1+count)%count;
                if(steamGridDbMatchIndex<steamGridDbMatchOffset)
                    steamGridDbMatchOffset=steamGridDbMatchIndex;
            }
            if(count>0&&(keys&HidNpadButton_Down)) {
                steamGridDbMatchIndex=(steamGridDbMatchIndex+1)%count;
                if(steamGridDbMatchIndex>=steamGridDbMatchOffset+
                   desknx::ui::SteamGridDbLayout::MatchVisibleRows)
                    steamGridDbMatchOffset=steamGridDbMatchIndex-
                        desknx::ui::SteamGridDbLayout::MatchVisibleRows+1;
            }
            if(keys&HidNpadButton_A)steamGridDbChooseMatch(steamGridDbMatchIndex);
            if(keys&HidNpadButton_Y)steamGridDbEditSearchTitle();
            if(keys&HidNpadButton_X)steamGridDbSearch(steamGridDbCurrentTitle);
        } else {
            if(keys&HidNpadButton_Left)steamGridDbChangeKind(-1);
            if(keys&HidNpadButton_Right)steamGridDbChangeKind(1);
            if(steamGridDbOfflineFallback) {
                if(keys&HidNpadButton_A)steamGridDbApplyCurrentCached();
            } else {
                if(keys&HidNpadButton_Up)steamGridDbMoveAsset(-1);
                if(keys&HidNpadButton_Down)steamGridDbMoveAsset(1);
                if(keys&HidNpadButton_A) {
                    const bool started=gSteamGridDbService.applySelected();
                    steamGridDbApplyPending=started;
                    if(!started)setStatus(languageRussian
                        ?"НЕ УДАЛОСЬ НАЧАТЬ ПРИМЕНЕНИЕ ОБЛОЖКИ"
                        :"COULD NOT START ARTWORK APPLY",2600);
                }
            }
            if(keys&HidNpadButton_Y)steamGridDbRestoreSystem();
            if(keys&HidNpadButton_X)steamGridDbEditSearchTitle();
        }
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::UserPicker)) {
        if(keys&HidNpadButton_B){userPickerOpen=false;return;}
        if(!consoleUsers.empty()) {
            if(keys&HidNpadButton_Up)
                userPickerIndex=(userPickerIndex-1+static_cast<int>(consoleUsers.size()))%
                    static_cast<int>(consoleUsers.size());
            if(keys&HidNpadButton_Down)
                userPickerIndex=(userPickerIndex+1)%static_cast<int>(consoleUsers.size());
            if(keys&HidNpadButton_A)selectConsoleUser(userPickerIndex);
        }
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::MediaPicker)) {
        if(keys&HidNpadButton_B){mediaPickerBack();return;}
        if((keys&HidNpadButton_X)&&
           mediaPickerType==MediaPickerType::WorkspaceBackground) {
            mediaPickerDirectory=mediaPickerDirectory.compare(
                0,std::string(ALBUM_ROOT).size(),ALBUM_ROOT)==0
                ?std::string(MEDIA_ROOT):std::string(ALBUM_ROOT);
            mediaPickerIndex=mediaPickerOffset=0;
            refreshMediaPicker();
            return;
        }
        if(!mediaPickerEntries.empty()) {
            if(keys&HidNpadButton_Up) {
                mediaPickerIndex=(mediaPickerIndex-1+static_cast<int>(mediaPickerEntries.size()))%
                    static_cast<int>(mediaPickerEntries.size());
                mediaPickerOffset=desknx::ui::MediaPickerLayout::offsetForSelection(
                    mediaPickerIndex,mediaPickerOffset,static_cast<int>(mediaPickerEntries.size()));
            }
            if(keys&HidNpadButton_Down) {
                mediaPickerIndex=(mediaPickerIndex+1)%static_cast<int>(mediaPickerEntries.size());
                mediaPickerOffset=desknx::ui::MediaPickerLayout::offsetForSelection(
                    mediaPickerIndex,mediaPickerOffset,static_cast<int>(mediaPickerEntries.size()));
            }
            if(keys&HidNpadButton_A)applyMediaPickerSelection(mediaPickerIndex);
        }
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::ResetAppearanceConfirmation)) {
        if(keys&HidNpadButton_B) {
            resetAppearancePrompt=false;
            return;
        }
        if(keys&HidNpadButton_Left||keys&HidNpadButton_Right)
            resetAppearanceFocus=1-resetAppearanceFocus;
        if(keys&HidNpadButton_A) {
            const bool confirm=resetAppearanceFocus==0;
            resetAppearancePrompt=false;
            if(confirm)applyAppearanceReset();
        }
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::LauncherSettings)) {
        if(keys&HidNpadButton_B){appSettingsMenu=false;return;}
        if(keys&HidNpadButton_L) {
            selectAppSettingsCategory((appSettingsCategory+
                desknx::ui::SettingsCategoryLayout::CategoryCount-1)%
                desknx::ui::SettingsCategoryLayout::CategoryCount);
            return;
        }
        if(keys&HidNpadButton_R) {
            selectAppSettingsCategory((appSettingsCategory+1)%
                desknx::ui::SettingsCategoryLayout::CategoryCount);
            return;
        }
        const int count=desknx::ui::SettingsCategoryLayout::itemCount(appSettingsCategory);
        int local=desknx::ui::SettingsCategoryLayout::localIndex(
            appSettingsCategory,appSettingsIndex);
        if(local<0)local=0;
        if(keys&HidNpadButton_Up)local=(local+count-1)%count;
        if(keys&HidNpadButton_Down)local=(local+1)%count;
        appSettingsIndex=desknx::ui::SettingsCategoryLayout::settingIndex(
            appSettingsCategory,local);
        appSettingsOffset=desknx::ui::SettingsCategoryLayout::offsetForSelection(
            local,appSettingsOffset,appSettingsCategory);
        if(keys&HidNpadButton_Left)adjustAppSettingsRow(appSettingsIndex,-1);
        if(keys&HidNpadButton_Right)adjustAppSettingsRow(appSettingsIndex,1);
        if(keys&HidNpadButton_A)activateAppSettings(appSettingsIndex);
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::Diagnostics)) {
        if(keys&HidNpadButton_B){diagnosticsOpen=false;return;}
        if(keys&(HidNpadButton_A|HidNpadButton_X))
            refreshDiagnosticsSnapshot(true);
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::ResetWorkspaceAppearanceConfirmation)) {
        if(keys&HidNpadButton_B){workspaceAppearanceResetPrompt=false;return;}
        if(keys&(HidNpadButton_Left|HidNpadButton_Right|HidNpadButton_Up|HidNpadButton_Down))
            workspaceAppearanceResetFocus=1-workspaceAppearanceResetFocus;
        if(keys&HidNpadButton_A) {
            const bool confirm=workspaceAppearanceResetFocus==0;
            workspaceAppearanceResetPrompt=false;
            if(confirm)applyWorkspaceAppearanceReset();
        }
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::WorkspaceSettings)) {
        if(keys&HidNpadButton_B){closeWorkspaceSettingsMenu();return;}
        if(keys&HidNpadButton_Up)workspaceSettingsIndex=
            (workspaceSettingsIndex+desknx::ui::WorkspaceAppearanceLayout::RowCount-1)%desknx::ui::WorkspaceAppearanceLayout::RowCount;
        if(keys&HidNpadButton_Down)workspaceSettingsIndex=
            (workspaceSettingsIndex+1)%desknx::ui::WorkspaceAppearanceLayout::RowCount;
        if(keys&HidNpadButton_Left&&workspaceSettingsIndex>=1&&workspaceSettingsIndex<=4)
            activateWorkspaceAppearance(workspaceSettingsIndex,-1);
        if(keys&HidNpadButton_Right&&workspaceSettingsIndex>=1&&workspaceSettingsIndex<=4)
            activateWorkspaceAppearance(workspaceSettingsIndex,1);
        if(keys&HidNpadButton_A)activateWorkspaceAppearance(workspaceSettingsIndex,1);
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::SystemMenu)) {
        if(keys&HidNpadButton_B){systemMenu=false;return;}
        if(systemMenuIndex<0||systemMenuIndex>=desknx::ui::ToolsMenuLayout::CardCount)
            systemMenuIndex=0;
        int row=systemMenuIndex/4;
        int column=systemMenuIndex%4;
        if(keys&HidNpadButton_Left)column=(column+3)%4;
        if(keys&HidNpadButton_Right)column=(column+1)%4;
        if(keys&HidNpadButton_Up||keys&HidNpadButton_Down)row=(row+1)%2;
        systemMenuIndex=row*4+column;
        if(keys&HidNpadButton_A) {
            const int action=systemMenuIndex;
            systemMenu=false;
            switch(action) {
                case 0: openList(); break;
                case 1: openRecentAll(); break;
                case 2: powerMenu=true;powerIndex=0;break;
                case 3:
                    editing=!editing;
                    if(!editing&&dragging){dragging=false;saveNow();}
                    setStatus(editing?"EDIT MODE ENABLED":"EDIT MODE CLOSED");
                    break;
                case 4: activateAppSettings(6); break;
                case 5: openQuickSettings(); break;
                case 6: openFavorites(); break;
                case 7:
                    diagnosticsOpen=true;
                    refreshDiagnosticsSnapshot(true);
                    break;
                default: break;
            }
        }
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::WorkspacePicker)) {
        const int count=static_cast<int>(desks.size());
        if(keys&HidNpadButton_B){workspacePicker=false;return;}
        if(count>0&&keys&HidNpadButton_Up)
            workspacePickerIndex=(workspacePickerIndex-1+count)%count;
        if(count>0&&keys&HidNpadButton_Down)
            workspacePickerIndex=(workspacePickerIndex+1)%count;
        workspacePickerOffset=desknx::ui::WorkspacePickerLayout::offsetForSelection(workspacePickerIndex,workspacePickerOffset,count);
        if(keys&HidNpadButton_A)selectWorkspace(workspacePickerIndex);
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::WorkspaceMenu)) {
        if(keys&HidNpadButton_B){workspaceMenu=false;return;}
        if(keys&HidNpadButton_Up)workspaceMenuIndex=
            (workspaceMenuIndex+desknx::ui::WorkspaceMenuLayout::ActionCount-1)%desknx::ui::WorkspaceMenuLayout::ActionCount;
        if(keys&HidNpadButton_Down)workspaceMenuIndex=
            (workspaceMenuIndex+1)%desknx::ui::WorkspaceMenuLayout::ActionCount;
        if(keys&HidNpadButton_A)
            activateWorkspaceMenuAction(static_cast<desknx::ui::WorkspaceMenuAction>(workspaceMenuIndex+1));
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::RecentGames)) {
        if(keys&HidNpadButton_B){recentOpen=false;recentGamesOnly=false;return;}
        const auto entries=recentEntriesForModal();
        if(entries.empty())return;
        recentIndex=std::max(0,std::min(recentIndex,static_cast<int>(entries.size())-1));
        if(keys&HidNpadButton_Up)
            recentIndex=(recentIndex-1+static_cast<int>(entries.size()))%static_cast<int>(entries.size());
        if(keys&HidNpadButton_Down)
            recentIndex=(recentIndex+1)%static_cast<int>(entries.size());
        recentOffset=desknx::ui::ModalListLayout::offsetForSelection(
            recentIndex,recentOffset,static_cast<int>(entries.size()));
        if(keys&HidNpadButton_A) {
            const HistoryEntry entry=entries[static_cast<size_t>(recentIndex)];
            recentOpen=false;
            recentGamesOnly=false;
            launch(Tile{entry.kind,entry.title,entry.data,0,0,1,1,0});
        }
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::PowerMenu)) {
        if(keys&HidNpadButton_B){powerMenu=false;return;}
        if(keys&HidNpadButton_Up)powerIndex=(powerIndex+2)%3;
        if(keys&HidNpadButton_Down)powerIndex=(powerIndex+1)%3;
        if(keys&HidNpadButton_A) {
            const auto kind=static_cast<desknx::ipc::PowerKind>(powerIndex);
            if(sdMounted) {
                if(activeWorkspaceMarkerPending) (void)flushActiveWorkspaceSave();
                drainAsyncLayoutSaver();
            }
#ifdef DESKNX_SYSTEM_APPLET
            const Result rc=sendIpc([&]{return desknx::ipc::SendPowerAction(kind);});
            powerMenu=false;
            if(R_FAILED(rc)){setStatus("SYSTEM BACKEND REQUEST FAILED",3000);return;}
            setStatus("POWER ACTION SENT TO SYSTEM",2500);
#else
            // Standalone: same semantics, executed locally. Sleep is refused
            // here on purpose: an NRO cannot keep the console asleep while it
            // is being killed by the sleep sequence (recovery principle 1).
            powerMenu=false;
            Result rc=-1;
            if(kind==desknx::ipc::PowerKind::Reboot) rc=appletRequestToReboot();
            else if(kind==desknx::ipc::PowerKind::Shutdown) rc=appletRequestToShutdown();
            else {setStatus("SLEEP NOT SUPPORTED HERE; PRESS THE POWER BUTTON",3000);return;}
            if(R_FAILED(rc)){char b[64]{};std::snprintf(b,sizeof(b),"POWER REQUEST FAILED: 0X%08X",static_cast<unsigned int>(rc));setStatus(b,4000);}
#endif
        }
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::DeleteConfirmation)) {
        if(keys&HidNpadButton_B){cancelDeleteWorkspace();return;}
        if(keys&(HidNpadButton_Left|HidNpadButton_Right|HidNpadButton_Up|HidNpadButton_Down))
            workspaceDeleteFocus=1-workspaceDeleteFocus;
        if(keys&HidNpadButton_A) {
            if(workspaceDeleteFocus==0)confirmDeleteWorkspace();
            else cancelDeleteWorkspace();
        }
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::Library)) {
        const auto& available=visibleCatalogueSnapshot();
        if(keys&HidNpadButton_B){closeList();return;}
        if(keys&HidNpadButton_ZL) {
            if(editing) {
                renameSelectedGame();
            } else if(!available.empty()&&listIndex>=0&&
                      listIndex<static_cast<int>(available.size())) {
                const Candidate& candidate=available[static_cast<size_t>(listIndex)];
                (void)toggleFavorite(Tile{candidate.kind,candidate.title,candidate.data,
                    0,0,1,1,candidate.color});
            }
            return;
        }
        if(keys&HidNpadButton_ZR){if(editing)steamGridDbOpenPicker();return;}
        if(keys&HidNpadButton_Y){searchCatalogue();return;}
        if(keys&HidNpadButton_X){cycleCatalogueSort();return;}
        if(keys&HidNpadButton_L){cycleCatalogueFilter(-1);return;}
        if(keys&HidNpadButton_R){cycleCatalogueFilter(1);return;}
        if(keys&HidNpadButton_Minus){catalogueQuery.clear();++catalogueViewRevision;listIndex=0;listOffset=0;setStatus("SEARCH CLEARED",1800);return;}
        if(keys&HidNpadButton_StickR){restartCatalogueScan();return;}
        if(available.empty())return;
        if(listIndex>=static_cast<int>(available.size()))listIndex=static_cast<int>(available.size())-1;
        if(keys&(HidNpadButton_Left|HidNpadButton_Right|
                 HidNpadButton_Up|HidNpadButton_Down)) {
            const int dx=(keys&HidNpadButton_Left)?-1:
                         ((keys&HidNpadButton_Right)?1:0);
            const int dy=(keys&HidNpadButton_Up)?-1:
                         ((keys&HidNpadButton_Down)?1:0);
            const int next=desknx::library_grid::move(
                listIndex,static_cast<int>(available.size()),dx,dy);
            if(next!=listIndex) {
                listIndex=next;
                listOffset=desknx::library_grid::offsetForSelection(
                    listIndex,static_cast<int>(available.size()));
                loadPlayStatsForSelection();
            }
        }
        if(keys&HidNpadButton_A)addSelected();
        return;
    }
    // While a tile is being moved, only movement, workspace destination,
    // drop and deliberate removal are accepted. Modals cannot steal the
    // partially-finished interaction.
    if(dragging) {
        if(keys&(HidNpadButton_A|HidNpadButton_B)) {
            finishTileDrag();
            return;
        }
        if(keys&HidNpadButton_L)moveAcrossDesk(-1);
        else if(keys&HidNpadButton_R)moveAcrossDesk(1);
        if(keys&HidNpadButton_Left)moveTile(-1,0);
        else if(keys&HidNpadButton_Right)moveTile(1,0);
        if(keys&HidNpadButton_Up)moveTile(0,-1);
        else if(keys&HidNpadButton_Down)moveTile(0,1);
        if(keys&HidNpadButton_Minus)removeTile();
        if(keys&HidNpadButton_X) {
            const bool saved=finishTileDrag(nullptr);
            editing=false;
            if(saved)setStatus("EDIT MODE CLOSED");
        }
        return;
    }
    if(keys&HidNpadButton_B) {
#ifdef DESKNX_SYSTEM_APPLET
        {
            const Result rc=sendIpc([]{return desknx::ipc::Send(desknx::ipc::Command::ReturnToGame);});
            if(R_FAILED(rc)){setStatus("SYSTEM BACKEND REQUEST FAILED",3000);return;}
            appletRequestExitToSelf();
            running=false;
            return;
        }
#else
        appletRequestExitToSelf();running=false;return;
#endif
    }
    if(keys&HidNpadButton_Plus)newDesk();
    if(keys&HidNpadButton_StickL) { systemMenu=true;systemMenuIndex=0;return; }
    if(keys&HidNpadButton_StickR) {
        // The right stick opens workspace actions in every mode. Destructive
        // operations must always be selected explicitly from the menu.
        workspaceMenu=true;
        workspaceMenuIndex=0;
    }
    if(keys&HidNpadButton_X){editing=!editing;if(!editing&&dragging){dragging=false;saveNow();}setStatus(editing?"EDIT MODE - EMPTY CELLS STAY EMPTY":"EDIT MODE CLOSED");}
    if(keys&HidNpadButton_Y){editing=true;openList();}
    if(keys&HidNpadButton_L) {
        if(dragging) moveAcrossDesk(-1);
        else {
            markWorkspaceSwitchBegin();
            deskIndex=(deskIndex-1+static_cast<int>(desks.size()))%static_cast<int>(desks.size());
            scheduleActiveWorkspaceSave();
            setStatus(desks[static_cast<size_t>(deskIndex)].name);
        }
    } else if(keys&HidNpadButton_R) {
        if(dragging) moveAcrossDesk(1);
        else {
            markWorkspaceSwitchBegin();
            deskIndex=(deskIndex+1)%static_cast<int>(desks.size());
            scheduleActiveWorkspaceSave();
            setStatus(desks[static_cast<size_t>(deskIndex)].name);
        }
    }
    if(keys&HidNpadButton_Left){if(dragging)moveTile(-1,0);else updateCursor(-1,0);}
    if(keys&HidNpadButton_Right){if(dragging)moveTile(1,0);else updateCursor(1,0);}
    if(keys&HidNpadButton_Up){if(dragging)moveTile(0,-1);else updateCursor(0,-1);}
    if(keys&HidNpadButton_Down){if(dragging)moveTile(0,1);else updateCursor(0,1);}
    if(!editing&&!dragging&&(keys&HidNpadButton_ZR)) {
        Tile* widget=selectedWidgetTile();
        if(widget)openWidgetEditor();
        else {
            Workspace& desk=desks[static_cast<size_t>(deskIndex)];
            const int index=itemAt(desk,selectedX,selectedY);
            if(index>=0&&desk.tiles[static_cast<size_t>(index)].kind==Kind::Game)
                setStatus("ENTER EDIT MODE TO CHANGE GAME COVERS",2200);
            else setStatus("SELECT A WIDGET",1800);
        }
        return;
    }
    if(editing&&(keys&HidNpadButton_ZL))resizeTile(false);
    if(editing&&(keys&HidNpadButton_ZR))resizeTile(true);
    if(editing&&(keys&HidNpadButton_Minus))removeTile();
    // ТЗ 6.2: "-" in Normal mode opens the power menu (PWR-03). In Edit mode
    // Minus keeps its remove-tile meaning, handled above. Auto-repeat never
    // opens modals (UI-14 is about cursor movement only).
    if(!fromRepeat&&!editing&&!deletePrompt&&!listOpen&&(keys&HidNpadButton_Minus)) {
        powerMenu=true;powerIndex=0;return;
    }
    if(keys&HidNpadButton_A) {
        Workspace& d=desks[static_cast<size_t>(deskIndex)];int i=itemAt(d,selectedX,selectedY);
        if(editing){if(dragging){dragging=false;saveNow();setStatus("POSITION SAVED");}
            else if(i>=0){const Tile&t=d.tiles[static_cast<size_t>(i)];selectedX=t.x;selectedY=t.y;dragging=true;setStatus("D-PAD MOVE; L/R CHANGE DESKTOP; A/B DROP");}
            else openList();}
        else if(i>=0)launch(d.tiles[static_cast<size_t>(i)]);else setStatus("EMPTY CELL - PRESS Y TO ADD");
    }
}
bool touchSelect(int x,int y) {
    Workspace& desk=desks[static_cast<size_t>(deskIndex)];
    if(dragging) {
        desknx::workspace_ops::CellPoint cell{};
        if(!desknx::workspace_ops::cellFromPoint(
               x,y,LEFT,TOP,CW,CH,GX,GY,true,cell))
            return false;
        const int index=itemAt(desk,selectedX,selectedY);
        if(index<0)return false;
        const Tile& moving=desk.tiles[static_cast<size_t>(index)];
        desknx::workspace_ops::CellPoint origin=
            desknx::workspace_ops::tileOriginForPointer(
                cell,touchDragOffsetX,touchDragOffsetY);
        origin.x=std::max(0,std::min(COLS-moving.w,origin.x));
        origin.y=std::max(0,std::min(ROWS-moving.h,origin.y));
        const int dx=origin.x-selectedX,dy=origin.y-selectedY;
        // Place diagonally in one atomic occupancy check. Moving X and then Y
        // could fail on an occupied intermediate cell even when the final
        // diagonal destination is perfectly free, leaving the tile off-target.
        if(dx||dy)moveTile(dx,dy);
        return true;
    }
    const int hit=desknx::workspace_ops::tileAtPoint(
        desk,x,y,LEFT,TOP,CW,CH,GX,GY);
    if(hit>=0) {
        selectedX=desk.tiles[static_cast<size_t>(hit)].x;
        selectedY=desk.tiles[static_cast<size_t>(hit)].y;
        return true;
    }
    desknx::workspace_ops::CellPoint cell{};
    if(!desknx::workspace_ops::cellFromPoint(
           x,y,LEFT,TOP,CW,CH,GX,GY,false,cell))
        return false;
    selectedX=cell.x;
    selectedY=cell.y;
    return true;
}
int tabStart(){
    return desknx::ui::WorkspaceDockLayout::visibleStart(
        deskIndex,static_cast<int>(desks.size()),touchDragging?touchDragTabStart:-1);
}
void openControllerSupport() {
    const Uint64 started=SDL_GetTicks64();
    HidLaControllerSupportArg arg{};
    hidLaCreateControllerSupportArg(&arg);
    HidLaControllerSupportResultInfo result{};
    desknx::diag::Write("controller","support_applet_begin",
                        "applet_type=%d",static_cast<int>(appletGetAppletType()));
    const Result rc=hidLaShowControllerSupport(&result,&arg);
    desknx::diag::Write("controller","support_applet_end",
        "rc=0x%08X elapsed_ms=%llu",
        static_cast<unsigned int>(rc),
        static_cast<unsigned long long>(SDL_GetTicks64()-started));
    cancelTouchCapturesForFocusLoss();
    if(R_FAILED(rc))setStatus("PADS MENU UNAVAILABLE",3000);
}

void touchInput(const SDL_Event&e) {
    using desknx::ui::SurfaceId;
    refreshSurfaceManager();
    cancelStaleModalTouchCaptures();
    const bool isFingerEvent=e.type==SDL_FINGERDOWN||
        e.type==SDL_FINGERMOTION||e.type==SDL_FINGERUP;
    if(isFingerEvent) {
        // Even a simple one-tap control (for example a modal Back button) owns
        // the pointer until its matching release. This prevents a second finger
        // from activating another control while the first action is still held.
        const SDL_FingerID incoming=e.tfinger.fingerId;
        if(e.type==SDL_FINGERDOWN) {
            if(!gUiPointerCapture.begin(incoming))return;
        } else if(!gUiPointerCapture.allows(incoming)) {
            return;
        }
        // Release before dispatching FINGERUP. The event loop is single-threaded,
        // while the per-gesture checks below still verify their own owner IDs.
        if(e.type==SDL_FINGERUP)(void)gUiPointerCapture.release(incoming);
        const std::array captures={
            desknx::input::FingerCapture<SDL_FingerID>{touchPressActive,touchPressFingerId},
            desknx::input::FingerCapture<SDL_FingerID>{catalogueTouchActive,catalogueTouchFingerId},
            desknx::input::FingerCapture<SDL_FingerID>{modalListTouchTracking,modalListTouchFingerId},
            desknx::input::FingerCapture<SDL_FingerID>{settingsTouchTracking,settingsTouchFingerId},
            desknx::input::FingerCapture<SDL_FingerID>{steamGridDbTouchTracking,steamGridDbTouchFingerId}
        };
        if(!desknx::input::fingerEventAllowed(e.tfinger.fingerId,captures))return;
    }
    if(e.type==SDL_FINGERUP&&settingsTouchTracking&&
       e.tfinger.fingerId==settingsTouchFingerId) {
        const SettingsTouchMode mode=settingsTouchMode;
        const int setting=settingsTouchSetting;
        const bool moved=settingsTouchMoved;
        settingsTouchTracking=false;
        settingsTouchMoved=false;
        settingsTouchMode=SettingsTouchMode::None;
        settingsTouchSetting=-1;
        const int releaseX=static_cast<int>(e.tfinger.x*SW);
        const int releaseY=static_cast<int>(e.tfinger.y*SH);
        const int startRow=desknx::ui::SettingsCategoryLayout::visibleRowAt(
            settingsTouchStartX,settingsTouchStartY);
        const int releaseRow=desknx::ui::SettingsCategoryLayout::visibleRowAt(
            releaseX,releaseY);
        const bool sameRow=startRow>=0&&startRow==releaseRow;
        if(!moved&&sameRow&&gSurfaceManager.isTop(SurfaceId::LauncherSettings)) {
            const bool hasCarousel=desknx::ui::SettingsCategoryLayout::hasCarousel(
                setting,themeIndex);
            if(mode==SettingsTouchMode::Decrease&&hasCarousel&&
               desknx::ui::SettingsCategoryLayout::decrementTarget(releaseRow)
                   .contains(releaseX,releaseY))
                adjustAppSettingsRow(setting,-1);
            else if(mode==SettingsTouchMode::Increase&&hasCarousel&&
                    desknx::ui::SettingsCategoryLayout::incrementTarget(releaseRow)
                        .contains(releaseX,releaseY))
                adjustAppSettingsRow(setting,1);
            else if(mode==SettingsTouchMode::Row&&
                    (!hasCarousel||
                     (!desknx::ui::SettingsCategoryLayout::decrementTarget(releaseRow)
                          .contains(releaseX,releaseY)&&
                      !desknx::ui::SettingsCategoryLayout::incrementTarget(releaseRow)
                          .contains(releaseX,releaseY))))
                activateAppSettings(setting);
        }
        return;
    }
    if(e.type==SDL_FINGERMOTION&&settingsTouchTracking&&
       e.tfinger.fingerId==settingsTouchFingerId) {
        const int x=static_cast<int>(e.tfinger.x*SW);
        const int y=static_cast<int>(e.tfinger.y*SH);
        const int delta=settingsTouchStartY-y;
        const int horizontalDelta=settingsTouchStartX-x;
        if(std::abs(delta)>=14||std::abs(horizontalDelta)>=14)
            settingsTouchMoved=true;
        if(settingsTouchMoved&&gSurfaceManager.isTop(SurfaceId::LauncherSettings)) {
            const int count=desknx::ui::SettingsCategoryLayout::itemCount(appSettingsCategory);
            const int steps=delta/desknx::ui::SettingsCategoryLayout::RowStep;
            const int local=std::max(0,std::min(count-1,settingsTouchStartLocal+steps));
            appSettingsIndex=desknx::ui::SettingsCategoryLayout::settingIndex(
                appSettingsCategory,local);
            appSettingsOffset=desknx::ui::SettingsCategoryLayout::offsetForSelection(
                local,appSettingsOffset,appSettingsCategory);
        }
        return;
    }
    // The finger that began a list gesture exclusively owns touch input until
    // release. A second finger must not activate a toolbar or another row.
    if(e.type==SDL_FINGERUP&&modalListTouchTracking&&
       e.tfinger.fingerId==modalListTouchFingerId) {
        const bool removeFavorite=modalListTouchMode==ModalListTouchMode::RemoveFavorite&&
            !modalListTouchMoved&&gSurfaceManager.isTop(SurfaceId::Favorites);
        const bool chooseWorkspace=modalListTouchMode==ModalListTouchMode::WorkspacePicker&&
            !modalListTouchMoved&&gSurfaceManager.isTop(SurfaceId::WorkspacePicker);
        const bool chooseMedia=modalListTouchMode==ModalListTouchMode::MediaPicker&&
            !modalListTouchMoved&&gSurfaceManager.isTop(SurfaceId::MediaPicker);
        const int removeIndex=modalListTouchStartIndex;
        const int workspaceIndex=modalListTouchStartIndex;
        const int mediaIndex=modalListTouchStartIndex;
        modalListTouchTracking=false;
        modalListTouchMoved=false;
        modalListTouchMode=ModalListTouchMode::None;
        if(chooseWorkspace) {
            const int rx=static_cast<int>(e.tfinger.x*SW),ry=static_cast<int>(e.tfinger.y*SH);
            const int released=desknx::ui::WorkspacePickerLayout::indexAt(rx,ry,workspacePickerOffset,static_cast<int>(desks.size()));
            if(released==workspaceIndex)selectWorkspace(workspaceIndex);
        }
        if(chooseMedia) {
            const int rx=static_cast<int>(e.tfinger.x*SW),ry=static_cast<int>(e.tfinger.y*SH);
            const int released=desknx::ui::MediaPickerLayout::indexAt(
                rx,ry,mediaPickerOffset,static_cast<int>(mediaPickerEntries.size()));
            if(released==mediaIndex)applyMediaPickerSelection(mediaIndex);
        }
        if(removeFavorite) {
            favoritesView=favoriteTiles();
            if(removeIndex>=0&&static_cast<std::size_t>(removeIndex)<favoritesView.size()) {
                (void)toggleFavorite(favoritesView[static_cast<std::size_t>(removeIndex)]);
                favoritesView=favoriteTiles();
                const int count=static_cast<int>(favoritesView.size());
                favoritesIndex=count>0?std::min(removeIndex,count-1):0;
                favoritesOffset=desknx::ui::ModalListLayout::offsetForSelection(
                    favoritesIndex,favoritesOffset,count);
            }
        }
        return;
    }
    if(e.type==SDL_FINGERMOTION&&modalListTouchTracking&&
       e.tfinger.fingerId==modalListTouchFingerId) {
        const int x=static_cast<int>(e.tfinger.x*SW);
        const int y=static_cast<int>(e.tfinger.y*SH);
        const int delta=modalListTouchStartY-y;
        const int horizontalDelta=modalListTouchStartX-x;
        if(std::abs(delta)>=14||std::abs(horizontalDelta)>=14)
            modalListTouchMoved=true;
        if(modalListTouchMoved) {
            const int steps=delta/desknx::ui::ModalListLayout::RowStep;
            if(modalListTouchMode==ModalListTouchMode::Recent&&
               gSurfaceManager.isTop(SurfaceId::RecentGames)) {
                const int count=static_cast<int>(recentEntriesForModal().size());
                recentIndex=count>0?std::max(0,std::min(count-1,modalListTouchStartIndex+steps)):0;
                recentOffset=desknx::ui::ModalListLayout::offsetForSelection(
                    recentIndex,recentOffset,count);
            } else if((modalListTouchMode==ModalListTouchMode::Favorites||
                      modalListTouchMode==ModalListTouchMode::RemoveFavorite)&&
                      gSurfaceManager.isTop(SurfaceId::Favorites)) {
                const int count=static_cast<int>(favoriteTiles().size());
                favoritesIndex=count>0?std::max(0,std::min(count-1,modalListTouchStartIndex+steps)):0;
                favoritesOffset=desknx::ui::ModalListLayout::offsetForSelection(
                    favoritesIndex,favoritesOffset,count);
            } else if(modalListTouchMode==ModalListTouchMode::WorkspacePicker&&
                      gSurfaceManager.isTop(SurfaceId::WorkspacePicker)) {
                const int count=static_cast<int>(desks.size());
                const int pickerSteps=delta/desknx::ui::WorkspacePickerLayout::RowStep;
                workspacePickerIndex=count>0?std::max(0,std::min(count-1,modalListTouchStartIndex+pickerSteps)):0;
                workspacePickerOffset=desknx::ui::WorkspacePickerLayout::offsetForSelection(workspacePickerIndex,workspacePickerOffset,count);
            } else if(modalListTouchMode==ModalListTouchMode::MediaPicker&&
                      gSurfaceManager.isTop(SurfaceId::MediaPicker)) {
                const int count=static_cast<int>(mediaPickerEntries.size());
                const int pickerSteps=delta/desknx::ui::MediaPickerLayout::RowStep;
                mediaPickerIndex=count>0?std::max(0,std::min(count-1,modalListTouchStartIndex+pickerSteps)):0;
                mediaPickerOffset=desknx::ui::MediaPickerLayout::offsetForSelection(
                    mediaPickerIndex,mediaPickerOffset,count);
            }
        }
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::UserPicker)) {
        if(e.type==SDL_FINGERDOWN) {
            const int x=static_cast<int>(e.tfinger.x*SW),y=static_cast<int>(e.tfinger.y*SH);
            const auto& layout=desknx::ui::UserPickerLayout{};
            if(layout.backButton.contains(x,y)) {
                userPickerOpen=false;
            } else {
                const int index=layout.indexAt(x,y,static_cast<int>(consoleUsers.size()));
                if(index>=0) {
                    userPickerIndex=index;
                    selectConsoleUser(userPickerIndex);
                }
            }
        }
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::WidgetEditor)) {
        if(e.type==SDL_FINGERDOWN) {
            const int x=static_cast<int>(e.tfinger.x*SW);
            const int y=static_cast<int>(e.tfinger.y*SH);
            if(desknx::ui::WidgetEditorLayout::closeTarget().contains(x,y)) {
                closeWidgetEditor();
                return;
            }
            const int rowCount=widgetEditorRowCount(widgetEditorKind);
            const int row=desknx::ui::WidgetEditorLayout::rowAt(y,rowCount);
            if(row>=0) {
                widgetEditorRow=row;
                if(row==rowCount-1)closeWidgetEditor();
                else if(desknx::ui::WidgetEditorLayout::decrementTarget(row).contains(x,y))
                    adjustWidgetEditor(-1);
                else if(desknx::ui::WidgetEditorLayout::incrementTarget(row).contains(x,y))
                    adjustWidgetEditor(1);
            }
        }
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::Favorites)) {
        if(e.type==SDL_FINGERDOWN) {
            const int x=static_cast<int>(e.tfinger.x*SW);
            const int y=static_cast<int>(e.tfinger.y*SH);
            favoritesView=favoriteTiles();
            const auto& layout=desknx::ui::ModalListLayout{};
            if(layout.backButton.contains(x,y)) {
                favoritesOpen=false;
                return;
            }
            if(layout.primaryButton.contains(x,y)) {
                if(favoritesView.empty()) {
                    favoritesOpen=false;
                    openList();
                } else {
                    favoritesIndex=std::max(0,std::min(favoritesIndex,
                        static_cast<int>(favoritesView.size())-1));
                    const Tile selected=favoritesView[static_cast<std::size_t>(favoritesIndex)];
                    favoritesOpen=false;
                    launch(selected);
                }
                return;
            }
            const int index=desknx::ui::ModalListLayout::itemIndexAt(
                x,y,favoritesOffset,static_cast<int>(favoritesView.size()));
            if(index>=0) {
                favoritesIndex=index;
                modalListTouchTracking=true;
                modalListTouchMoved=false;
                modalListTouchFingerId=e.tfinger.fingerId;
                modalListTouchStartX=x;
                modalListTouchStartY=y;
                modalListTouchStartIndex=index;
                const int row=desknx::ui::ModalListLayout::visibleRowAt(x,y);
                modalListTouchMode=desknx::ui::ModalListLayout::favoriteRemoveTarget(row).contains(x,y)
                    ?ModalListTouchMode::RemoveFavorite:ModalListTouchMode::Favorites;
            }
        }
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::SteamGridDb)) {
        if(e.type==SDL_FINGERDOWN) {
            if(steamGridDbTouchTracking)return;
            steamGridDbTouchTracking=true;
            steamGridDbTouchDragged=false;
            steamGridDbTouchFingerId=e.tfinger.fingerId;
            steamGridDbTouchStartX=static_cast<int>(e.tfinger.x*SW);
            steamGridDbTouchStartY=static_cast<int>(e.tfinger.y*SH);
            return;
        }
        if(steamGridDbTouchTracking&&
           (e.type==SDL_FINGERMOTION||e.type==SDL_FINGERUP)&&
           e.tfinger.fingerId!=steamGridDbTouchFingerId)return;
        if(e.type==SDL_FINGERMOTION&&steamGridDbTouchTracking) {
            const int x=static_cast<int>(e.tfinger.x*SW);
            const int y=static_cast<int>(e.tfinger.y*SH);
            const int delta=steamGridDbTouchStartY-y;
            const int horizontalDelta=steamGridDbTouchStartX-x;
            if(std::abs(delta)>=18||std::abs(horizontalDelta)>=18)
                steamGridDbTouchDragged=true;
            if(steamGridDbPickerView==SteamGridDbPickerView::Matches&&
               desknx::ui::SteamGridDbLayout::matchRowAt(
                   steamGridDbTouchStartX,steamGridDbTouchStartY)>=0) {
                if(std::abs(delta)>=18)steamGridDbTouchDragged=true;
                const int steps=delta/desknx::ui::SteamGridDbLayout::MatchRowStep;
                if(steps!=0) {
                    const int count=static_cast<int>(gSteamGridDbService.snapshot().games.size());
                    if(count>0) {
                        steamGridDbMatchIndex=((steamGridDbMatchIndex+steps)%count+count)%count;
                        if(steamGridDbMatchIndex<steamGridDbMatchOffset)
                            steamGridDbMatchOffset=steamGridDbMatchIndex;
                        if(steamGridDbMatchIndex>=steamGridDbMatchOffset+
                           desknx::ui::SteamGridDbLayout::MatchVisibleRows)
                            steamGridDbMatchOffset=steamGridDbMatchIndex-
                                desknx::ui::SteamGridDbLayout::MatchVisibleRows+1;
                    }
                    steamGridDbTouchStartY-=steps*desknx::ui::SteamGridDbLayout::MatchRowStep;
                }
            } else if(steamGridDbPickerView==SteamGridDbPickerView::Assets&&
                      !steamGridDbOfflineFallback&&
                      desknx::ui::SteamGridDbLayout::assetRowAt(
                          steamGridDbTouchStartX,steamGridDbTouchStartY)>=0) {
                if(std::abs(delta)>=18)steamGridDbTouchDragged=true;
                const int steps=delta/desknx::ui::SteamGridDbLayout::AssetRowStep;
                if(steps!=0) {
                    steamGridDbMoveAsset(steps);
                    steamGridDbTouchStartY-=steps*desknx::ui::SteamGridDbLayout::AssetRowStep;
                }
            }
            return;
        }
        if(e.type==SDL_FINGERUP&&steamGridDbTouchTracking) {
            const int x=static_cast<int>(e.tfinger.x*SW);
            const int y=static_cast<int>(e.tfinger.y*SH);
            const bool tap=!steamGridDbTouchDragged;
            steamGridDbTouchTracking=false;
            steamGridDbTouchDragged=false;
            if(!tap)return;

            if(desknx::ui::SteamGridDbLayout::closeButton.contains(x,y)) {
                steamGridDbClosePicker();
            } else if(steamGridDbApplyPending) {
                return;
            } else if(steamGridDbPickerView==SteamGridDbPickerView::Matches) {
                const int count=static_cast<int>(gSteamGridDbService.snapshot().games.size());
                const int index=desknx::ui::SteamGridDbLayout::matchIndexAt(
                    x,y,steamGridDbMatchOffset,count);
                if(index>=0) {
                    steamGridDbMatchIndex=index;
                    steamGridDbChooseMatch(index);
                } else if(desknx::ui::SteamGridDbLayout::matchSelectButton.contains(x,y)) {
                    steamGridDbChooseMatch(steamGridDbMatchIndex);
                } else if(desknx::ui::SteamGridDbLayout::matchSearchButton.contains(x,y)) {
                    steamGridDbEditSearchTitle();
                }
            } else {
                int tappedTab=-1;
                for(int i=0;i<4;++i)
                    if(desknx::ui::SteamGridDbLayout::artworkTab(i).contains(x,y)) {
                        tappedTab=i;break;
                    }
                if(tappedTab>=0) {
                    if(tappedTab!=steamGridDbKindIndex)
                        steamGridDbChangeKind(tappedTab-steamGridDbKindIndex);
                } else if(steamGridDbOfflineFallback) {
                    int index=-1;
                    for(int i=0;i<4;++i)
                        if(desknx::ui::SteamGridDbLayout::cachedTypeRow(i).contains(x,y)) {
                            index=i;break;
                        }
                    if(index>=0&&index!=steamGridDbKindIndex) {
                        steamGridDbKindIndex=index;
                        steamGridDbDestroyPreview();
                        steamGridDbCacheInspectRequested=gSteamGridDbService.inspectCache(
                            steamGridDbCurrentTitleId,steamGridDbStorageContext(),false,
                            static_cast<desknx::steamgriddb::ArtworkKind>(
                                steamGridDbCacheKind(index)));
                    }
                } else {
                    const auto state=gSteamGridDbService.snapshot();
                    const int index=desknx::ui::SteamGridDbLayout::assetIndexAt(
                        x,y,steamGridDbAssetOffset,static_cast<int>(state.assets.size()));
                    if(index>=0)gSteamGridDbService.selectAsset(index);
                }
                if(desknx::ui::SteamGridDbLayout::restoreButton.contains(x,y)) {
                    steamGridDbRestoreSystem();
                } else if(desknx::ui::SteamGridDbLayout::titleSearchButton.contains(x,y)) {
                    steamGridDbEditSearchTitle();
                } else if(desknx::ui::SteamGridDbLayout::applyButton.contains(x,y)) {
                    if(steamGridDbOfflineFallback) {
                        steamGridDbApplyCurrentCached();
                    } else {
                        const bool started=gSteamGridDbService.applySelected();
                        steamGridDbApplyPending=started;
                        if(!started)setStatus(languageRussian
                            ?"НЕ УДАЛОСЬ НАЧАТЬ ПРИМЕНЕНИЕ ОБЛОЖКИ"
                            :"COULD NOT START ARTWORK APPLY",2600);
                    }
                }
            }
            return;
        }
        if(e.type==SDL_FINGERUP) {
            steamGridDbTouchTracking=false;
            steamGridDbTouchDragged=false;
        }
        return;
    }
    // A second pointer must not steal the workspace interaction from an
    // in-progress drag, whether the drag was started by touch or controller.
    if(touchPressActive &&
       (e.type==SDL_FINGERMOTION||e.type==SDL_FINGERUP) &&
       e.tfinger.fingerId!=touchPressFingerId)return;
    if(catalogueTouchActive &&
       (e.type==SDL_FINGERMOTION||e.type==SDL_FINGERUP) &&
       e.tfinger.fingerId!=catalogueTouchFingerId)return;
    if(e.type==SDL_FINGERDOWN && (touchPressActive||catalogueTouchActive))return;
    if(e.type==SDL_FINGERDOWN && dragging && !touchDragging) {
        setStatus("FINISH MOVING THE TILE FIRST");
        return;
    }
    if(e.type==SDL_FINGERDOWN && gSurfaceManager.isTop(SurfaceId::QuickSettings)) {
        const int x=static_cast<int>(e.tfinger.x*SW),y=static_cast<int>(e.tfinger.y*SH);
        const auto& layout=desknx::ui::QuickSettingsLayout{};
        if(layout.backButton.contains(x,y)) {
            closeQuickSettings();
        } else {
            const int row=layout.rowAt(x,y);
            if(row>=0) {
                quickSettingsIndex=row;
                if(row==4&&layout.brightnessTarget.contains(x,y)&&quickBrightnessAvailable) {
                    const auto track=layout.brightnessTrack;
                    const float ratio=std::max(0.0f,std::min(1.0f,
                        static_cast<float>(x-track.x)/track.width));
                    const int target=static_cast<int>(std::lround(10.0f+ratio*90.0f));
                    const int current=static_cast<int>(std::lround(quickBrightness*100.0f));
                    adjustQuickBrightness(target>current?1:(target<current?-1:0));
                } else if(row<4)toggleQuickSetting(quickSettingsIndex);
            }
        }
        return;
    }
    if(e.type==SDL_FINGERDOWN && gSurfaceManager.isTop(SurfaceId::Diagnostics)) {
        const int x=static_cast<int>(e.tfinger.x*SW),y=static_cast<int>(e.tfinger.y*SH);
        const auto& layout=desknx::ui::DiagnosticsLayout{};
        if(layout.backButton.contains(x,y))diagnosticsOpen=false;
        else if(layout.refreshButton.contains(x,y))refreshDiagnosticsSnapshot(true);
        return;
    }
    if(e.type==SDL_FINGERDOWN && gSurfaceManager.isTop(SurfaceId::MediaPicker)) {
        const int x=static_cast<int>(e.tfinger.x*SW),y=static_cast<int>(e.tfinger.y*SH);
        if(desknx::ui::MediaPickerLayout::backButton.contains(x,y)) {
            mediaPickerBack();
        } else if(mediaPickerType==MediaPickerType::WorkspaceBackground&&
                  desknx::ui::MediaPickerLayout::albumButton.contains(x,y)) {
            mediaPickerDirectory=mediaPickerDirectory.compare(
                0,std::string(ALBUM_ROOT).size(),ALBUM_ROOT)==0
                ?std::string(MEDIA_ROOT):std::string(ALBUM_ROOT);
            mediaPickerIndex=mediaPickerOffset=0;
            refreshMediaPicker();
        } else {
            const int index=desknx::ui::MediaPickerLayout::indexAt(
                x,y,mediaPickerOffset,static_cast<int>(mediaPickerEntries.size()));
            if(index>=0) {
                mediaPickerIndex=index;
                modalListTouchTracking=true;
                modalListTouchMoved=false;
                modalListTouchFingerId=e.tfinger.fingerId;
                modalListTouchStartX=x;
                modalListTouchStartY=y;
                modalListTouchStartIndex=index;
                modalListTouchMode=ModalListTouchMode::MediaPicker;
            }
        }
        return;
    }
    if(e.type==SDL_FINGERDOWN &&
       gSurfaceManager.isTop(SurfaceId::ResetAppearanceConfirmation)) {
        const int x=static_cast<int>(e.tfinger.x*SW);
        const int y=static_cast<int>(e.tfinger.y*SH);
        const auto confirm=desknx::ui::ResetAppearanceConfirmationLayout::confirmButton;
        const auto cancel=desknx::ui::ResetAppearanceConfirmationLayout::cancelButton;
        if(confirm.contains(x,y)) {
            resetAppearancePrompt=false;
            applyAppearanceReset();
        } else if(cancel.contains(x,y)) {
            resetAppearancePrompt=false;
        }
        return;
    }
    if(e.type==SDL_FINGERDOWN &&
       gSurfaceManager.isTop(SurfaceId::LauncherSettings)) {
        const int x=static_cast<int>(e.tfinger.x*SW);
        const int y=static_cast<int>(e.tfinger.y*SH);
        const auto back=desknx::ui::SettingsCategoryLayout::backButton;
        if(back.contains(x,y)) {
            appSettingsMenu=false;
            return;
        }
        const int category=desknx::ui::SettingsCategoryLayout::categoryAt(x,y);
        if(category>=0) {
            selectAppSettingsCategory(category);
            return;
        }
        const int row=desknx::ui::SettingsCategoryLayout::visibleRowAt(x,y);
        const int local=desknx::ui::SettingsCategoryLayout::itemIndexAt(
            x,y,appSettingsCategory,appSettingsOffset);
        if(row>=0&&local>=0) {
            appSettingsIndex=desknx::ui::SettingsCategoryLayout::settingIndex(
                appSettingsCategory,local);
            settingsTouchTracking=true;
            settingsTouchMoved=false;
            settingsTouchFingerId=e.tfinger.fingerId;
            settingsTouchStartX=x;
            settingsTouchStartY=y;
            settingsTouchStartLocal=local;
            settingsTouchSetting=appSettingsIndex;
            const bool hasCarousel=
                desknx::ui::SettingsCategoryLayout::hasCarousel(appSettingsIndex,themeIndex);
            settingsTouchMode=hasCarousel&&
                desknx::ui::SettingsCategoryLayout::decrementTarget(row).contains(x,y)
                ?SettingsTouchMode::Decrease:
                (hasCarousel&&
                 desknx::ui::SettingsCategoryLayout::incrementTarget(row).contains(x,y)
                    ?SettingsTouchMode::Increase:SettingsTouchMode::Row);
        }
        return;
    }
    if(e.type==SDL_FINGERDOWN &&
       gSurfaceManager.isTop(SurfaceId::ResetWorkspaceAppearanceConfirmation)) {
        const int x=static_cast<int>(e.tfinger.x*SW),y=static_cast<int>(e.tfinger.y*SH);
        const auto dialog=desknx::ui::WorkspaceAppearanceResetConfirmationLayout{};
        if(dialog.resetButton.contains(x,y)) {
            workspaceAppearanceResetFocus=0;
            applyWorkspaceAppearanceReset();
        } else if(dialog.cancelButton.contains(x,y)) {
            workspaceAppearanceResetFocus=1;
            workspaceAppearanceResetPrompt=false;
        }
        return;
    }
    if(e.type==SDL_FINGERDOWN && gSurfaceManager.isTop(SurfaceId::WorkspaceSettings)) {
        const int x=static_cast<int>(e.tfinger.x*SW),y=static_cast<int>(e.tfinger.y*SH);
        if(desknx::ui::WorkspaceAppearanceLayout::closeButton.contains(x,y)) {
            closeWorkspaceSettingsMenu();
            return;
        }
        const int row=desknx::ui::WorkspaceAppearanceLayout::rowAt(x,y);
        if(row>=0) {
            workspaceSettingsIndex=row;
            if(desknx::ui::WorkspaceAppearanceLayout::decrementTarget(row).contains(x,y))
                activateWorkspaceAppearance(row,-1);
            else if(desknx::ui::WorkspaceAppearanceLayout::incrementTarget(row).contains(x,y))
                activateWorkspaceAppearance(row,1);
            else activateWorkspaceAppearance(row,1);
        }
        return;
    }
    if(e.type==SDL_FINGERDOWN && gSurfaceManager.isTop(SurfaceId::SystemMenu)) {
        const int x=static_cast<int>(e.tfinger.x*SW),y=static_cast<int>(e.tfinger.y*SH);
        const auto action=desknx::ui::ToolsMenuLayout::actionAt(x,y);
        if(action==desknx::ui::ToolMenuAction::Back) {
            systemMenu=false;
            return;
        }
        const int index=desknx::ui::ToolsMenuLayout::indexForAction(action);
        if(index>=0) {
            systemMenuIndex=index;
            keyInput(HidNpadButton_A,false);
        }
        return;
    }
    if(e.type==SDL_FINGERDOWN && gSurfaceManager.isTop(SurfaceId::WorkspacePicker)) {
        const int x=static_cast<int>(e.tfinger.x*SW),y=static_cast<int>(e.tfinger.y*SH);
        if(desknx::ui::WorkspacePickerLayout::cancelButton.contains(x,y)) {
            workspacePicker=false;
            return;
        }
        const int index=desknx::ui::WorkspacePickerLayout::indexAt(x,y,workspacePickerOffset,static_cast<int>(desks.size()));
        if(index>=0) {
            workspacePickerIndex=index;
            modalListTouchTracking=true;
            modalListTouchMoved=false;
            modalListTouchFingerId=e.tfinger.fingerId;
            modalListTouchStartX=x;
            modalListTouchStartY=y;
            modalListTouchStartIndex=index;
            modalListTouchMode=ModalListTouchMode::WorkspacePicker;
        }
        return;
    }
    if(e.type==SDL_FINGERDOWN && gSurfaceManager.isTop(SurfaceId::WorkspaceMenu)) {
        const int x=static_cast<int>(e.tfinger.x*SW),y=static_cast<int>(e.tfinger.y*SH);
        const auto action=desknx::ui::WorkspaceMenuLayout::actionAt(x,y);
        if(action!=desknx::ui::WorkspaceMenuAction::None) {
            workspaceMenuIndex=desknx::ui::WorkspaceMenuLayout::indexOf(action);
            activateWorkspaceMenuAction(action);
        }
        return;
    }
    if(e.type==SDL_FINGERDOWN && gSurfaceManager.isTop(SurfaceId::DeleteConfirmation)) {
        const int x=static_cast<int>(e.tfinger.x*SW),y=static_cast<int>(e.tfinger.y*SH);
        const auto& dialog=desknx::ui::WorkspaceDeleteConfirmationLayout;
        if(dialog.primaryButton.contains(x,y)) {
            workspaceDeleteFocus=0;
            confirmDeleteWorkspace();
        } else if(dialog.secondaryButton.contains(x,y)) {
            workspaceDeleteFocus=1;
            cancelDeleteWorkspace();
        }
        return;
    }
    if(e.type==SDL_FINGERDOWN&&!gSurfaceManager.hasBlockingSurface()) {
        const int x=static_cast<int>(e.tfinger.x*SW),y=static_cast<int>(e.tfinger.y*SH);
        const auto& footer=desknx::ui::WorkspaceFooterLayout{};
        if(footer.surface.contains(x,y)) {
            const bool validDesk=deskIndex>=0&&deskIndex<static_cast<int>(desks.size());
            const int selected=validDesk?itemAt(desks[static_cast<std::size_t>(deskIndex)],selectedX,selectedY):-1;
            if(editing&&!dragging&&validDesk&&selected>=0) {
                switch(footer.actionAt(x,y)) {
                    case desknx::ui::WorkspaceFooterAction::DecreaseTileSize:resizeTile(false);break;
                    case desknx::ui::WorkspaceFooterAction::IncreaseTileSize:resizeTile(true);break;
                    case desknx::ui::WorkspaceFooterAction::RemoveTile:removeTile();break;
                    case desknx::ui::WorkspaceFooterAction::None:break;
                }
            } else if(!editing&&!dragging&&validDesk) {
                const bool widget=selected>=0&&isWidgetKind(
                    desks[static_cast<std::size_t>(deskIndex)].tiles[static_cast<std::size_t>(selected)].kind);
                if(widget&&desknx::ui::WorkspaceFooterLayout::widgetSettingsButton.contains(x,y)) {
                    openWidgetEditor();
                } else if(widget) {
                    for(int i=0;i<3;++i) {
                        if(desknx::ui::WorkspaceFooterLayout::widgetActionButton(i).contains(x,y)) {
                            keyInput(i==0?HidNpadButton_A:(i==1?HidNpadButton_Y:HidNpadButton_X),false);
                            break;
                        }
                    }
                } else {
                    for(int i=0;i<4;++i) {
                        if(desknx::ui::WorkspaceFooterLayout::hintButton(i).contains(x,y)) {
                            const u64 actionKeys[]={HidNpadButton_A,HidNpadButton_Y,
                                HidNpadButton_X,HidNpadButton_StickL};
                            keyInput(actionKeys[i],false);
                            break;
                        }
                    }
                }
            }
            return;
        }
    }
    if(e.type==SDL_FINGERDOWN && gSurfaceManager.isTop(SurfaceId::PowerMenu)) {
        const int x=static_cast<int>(e.tfinger.x*SW),y=static_cast<int>(e.tfinger.y*SH);
        const auto& layout=desknx::ui::PowerMenuLayout{};
        if(layout.backButton.contains(x,y)) {
            keyInput(HidNpadButton_B,false);
        } else {
            const int row=layout.rowAt(x,y);
            if(row>=0)powerIndex=row;
            else if(layout.executeButton.contains(x,y))
                keyInput(HidNpadButton_A,false);
        }
        return;
    }
    if(gSurfaceManager.isTop(SurfaceId::RecentGames)) {
        if(e.type==SDL_FINGERDOWN) {
            const int x=static_cast<int>(e.tfinger.x*SW),y=static_cast<int>(e.tfinger.y*SH);
            const auto entries=recentEntriesForModal();
            const auto& layout=desknx::ui::ModalListLayout{};
            if(layout.backButton.contains(x,y)) {
                recentOpen=false;
                recentGamesOnly=false;
            } else if(layout.primaryButton.contains(x,y)) {
                if(!entries.empty()) {
                    recentIndex=std::max(0,std::min(recentIndex,static_cast<int>(entries.size())-1));
                    const HistoryEntry entry=entries[static_cast<std::size_t>(recentIndex)];
                    recentOpen=false;
                    recentGamesOnly=false;
                    launch(Tile{entry.kind,entry.title,entry.data,0,0,1,1,0});
                }
            } else {
                const int index=desknx::ui::ModalListLayout::itemIndexAt(
                    x,y,recentOffset,static_cast<int>(entries.size()));
                if(index>=0) {
                    recentIndex=index;
                    modalListTouchTracking=true;
                    modalListTouchMoved=false;
                    modalListTouchFingerId=e.tfinger.fingerId;
                    modalListTouchStartX=x;
                    modalListTouchStartY=y;
                    modalListTouchStartIndex=index;
                    modalListTouchMode=ModalListTouchMode::Recent;
                }
            }
        }
        return;
    }
    if(e.type==SDL_FINGERDOWN) {
        int x=static_cast<int>(e.tfinger.x*SW),y=static_cast<int>(e.tfinger.y*SH);
        const bool emptyDeskVisible=currentWorkspaceIsEmpty()&&
            !gSurfaceManager.hasBlockingSurface();
        if(emptyDeskVisible) {
            switch(desknx::ui::EmptyDesktopLayout::actionAt(x,y)) {
                case desknx::ui::EmptyDesktopAction::AddApps:
                    openList();return;
                case desknx::ui::EmptyDesktopAction::CreateWorkspace:
                    newDesk();return;
                case desknx::ui::EmptyDesktopAction::None:
                    break;
            }
        }
        if(gSurfaceManager.isTop(SurfaceId::Library)) {
            switch(desknx::ui::LibraryToolbarLayout::actionAt(x,y,themeIndex)) {
                case desknx::ui::LibraryToolbarAction::Search:
                    searchCatalogue();return;
                case desknx::ui::LibraryToolbarAction::Sort:
                    cycleCatalogueSort();return;
                case desknx::ui::LibraryToolbarAction::Filter:
                    cycleCatalogueFilter(1);return;
                case desknx::ui::LibraryToolbarAction::ClearSearch:
                    catalogueQuery.clear();++catalogueViewRevision;
                    listIndex=0;listOffset=0;setStatus("SEARCH CLEARED",1800);return;
                case desknx::ui::LibraryToolbarAction::Rescan:
                    restartCatalogueScan();return;
                case desknx::ui::LibraryToolbarAction::Close:
                    closeList();return;
                case desknx::ui::LibraryToolbarAction::Add:
                    addSelected();return;
                case desknx::ui::LibraryToolbarAction::None:
                    break;
            }
            const auto& available=visibleCatalogueSnapshot();
            const bool hasSelection=listIndex>=0&&
                listIndex<static_cast<int>(available.size());
            const bool selectedGame=hasSelection&&
                available[static_cast<size_t>(listIndex)].kind==Kind::Game;
            switch(desknx::ui::LibraryDetailLayout::actionAt(
                x,y,editing,hasSelection,selectedGame)) {
                case desknx::ui::LibraryDetailAction::AddToWorkspace:
                    addSelected();return;
                case desknx::ui::LibraryDetailAction::ToggleFavorite:
                    if(hasSelection) {
                        const Candidate& candidate=available[static_cast<size_t>(listIndex)];
                        (void)toggleFavorite(Tile{candidate.kind,candidate.title,candidate.data,
                            0,0,1,1,candidate.color});
                    }
                    lastCatalogueTap=-1;
                    catalogueTouchActive=false;
                    catalogueTouchFingerId=0;
                    return;
                case desknx::ui::LibraryDetailAction::ToggleEditMode:
                    editing=true;
                    setStatus("EDIT MODE ENABLED — COVER OPTIONS READY",2200);
                    return;
                case desknx::ui::LibraryDetailAction::RenameGame:
                    renameSelectedGame();return;
                case desknx::ui::LibraryDetailAction::ChangeCover:
                    steamGridDbOpenPicker();return;
                case desknx::ui::LibraryDetailAction::None:
                    break;
            }
            const int row=desknx::ui::LibraryCardGridLayout::rowAt(y);
            const int column=desknx::ui::LibraryCardGridLayout::columnAt(x);
            if(row>=0&&column>=0) {
                const auto cardBounds=desknx::ui::LibraryCardGridLayout::card(row,column);
                if(cardBounds.contains(x,y)) {
                    const auto& available=visibleCatalogueSnapshot();
                    const int index=desknx::library_grid::indexAt(
                        listOffset,row,column,static_cast<int>(available.size()));
                    if(index>=0) {
                        const Candidate& candidate=available[static_cast<size_t>(index)];
                        const bool starTapped=candidate.kind==Kind::Game&&
                            desknx::ui::LibraryCardGridLayout::favoriteTarget(row,column).contains(x,y);
                        if(starTapped) {
                            (void)toggleFavorite(Tile{candidate.kind,candidate.title,
                                candidate.data,0,0,1,1,candidate.color});
                            lastCatalogueTap=-1;
                            catalogueTouchActive=false;
                            catalogueTouchFingerId=0;
                            return;
                        }
                        const Uint32 now=SDL_GetTicks();
                        if(lastCatalogueTap==index&&now-lastCatalogueTapTick<=500) {
                            listIndex=index;addSelected();lastCatalogueTap=-1;
                            catalogueTouchActive=false;catalogueTouchFingerId=0;return;
                        }
                        listIndex=index;
                        listOffset=desknx::library_grid::offsetForSelection(
                            listIndex,static_cast<int>(available.size()));
                        lastCatalogueTap=index;lastCatalogueTapTick=now;
                        loadPlayStatsForSelection();
                        catalogueTouchActive=true;catalogueTouchFingerId=e.tfinger.fingerId;
                        catalogueTouchMoved=false;catalogueTouchStartY=y;catalogueTouchRow=row;
                    }
                }
            }
            return;
        }
        if(gSurfaceManager.hasBlockingSurface())return;
        // The entire header band consumes taps; only registered targets act.
        if(desknx::ui::LauncherHeaderLayout::touchBand.contains(x,y)) {
            switch(desknx::ui::LauncherHeaderLayout::actionAt(x,y)) {
                case desknx::ui::LauncherHeaderAction::Gallery: {
                    const Uint64 galleryStarted=SDL_GetTicks64();
                    desknx::diag::Write("gallery","launch_begin","applet=album_all_files");
                    const Result galleryRc=albumLaShowAllAlbumFiles();
                    cancelTouchCapturesForFocusLoss();
                    desknx::diag::Write("gallery","return","rc=0x%08X elapsed_ms=%llu",
                        static_cast<unsigned int>(galleryRc),
                        static_cast<unsigned long long>(SDL_GetTicks64()-galleryStarted));
                    if(R_FAILED(galleryRc))setStatus("GALLERY UNAVAILABLE",3000);
                    break;
                }
                case desknx::ui::LauncherHeaderAction::Settings:
                    appSettingsMenu=true;break;
                case desknx::ui::LauncherHeaderAction::ControllerSupport:
                    openControllerSupport();break;
                case desknx::ui::LauncherHeaderAction::Tools:
                    systemMenu=true;systemMenuIndex=0;break;
                case desknx::ui::LauncherHeaderAction::UserProfile:
                    openUserProfile();break;
                case desknx::ui::LauncherHeaderAction::None:
                    break;
            }
            return;
        }
        // Exact tap rectangles; the wider gesture band is retained for
        // hold-to-drag and page-swipe state machines.
        const auto& dock=desknx::ui::WorkspaceDockLayout{};
        if(dock.dragBand.contains(x,y)) {
            const int first=tabStart();
            const auto action=desknx::ui::WorkspaceDockLayout::actionAt(
                x,y,desknx::ui::WorkspaceDockStyleForTheme(themeIndex),
                first,static_cast<int>(desks.size()),MAX_DESKS);
            switch(action) {
                case desknx::ui::WorkspaceDockAction::SelectWorkspace: {
                    const int slot=desknx::ui::WorkspaceDockLayout::tabSlotAt(
                        x,y,desknx::ui::WorkspaceDockStyleForTheme(themeIndex),
                        first,static_cast<int>(desks.size()));
                    const int target=first+slot;
                    if(target>=0&&target<static_cast<int>(desks.size())) {
                        const Uint32 now=SDL_GetTicks();
                        if(target==deskIndex&&lastWorkspaceTabTap==target&&now-lastWorkspaceTabTapTick<=500) {
                            lastWorkspaceTabTap=-1;
                            renameDesk();
                        } else {
                            if(target!=deskIndex) {
                                markWorkspaceSwitchBegin();deskIndex=target;
                                scheduleActiveWorkspaceSave();
                                setStatus(desks[static_cast<size_t>(deskIndex)].name);
                            }
                            lastWorkspaceTabTap=target;lastWorkspaceTabTapTick=now;
                        }
                    } else lastWorkspaceTabTap=-1;
                    return;
                }
                case desknx::ui::WorkspaceDockAction::AddWorkspace:
                    if(desks.size()<static_cast<size_t>(MAX_DESKS))newDesk();
                    return;
                case desknx::ui::WorkspaceDockAction::OpenWorkspaceMenu:
                    workspaceMenu=true;workspaceMenuIndex=0;return;
                case desknx::ui::WorkspaceDockAction::OpenWorkspacePicker:
                    openWorkspacePicker(false);return;
                case desknx::ui::WorkspaceDockAction::ToggleEditMode:
                    editing=!editing;
                    if(!editing&&dragging){dragging=false;saveNow();}
                    setStatus(editing?"EDIT MODE ENABLED":"EDIT MODE CLOSED");
                    return;
                case desknx::ui::WorkspaceDockAction::None:return;
            }
        }
        if(y>=TOP&&y<desknx::ui::HomeWorkspaceGridLayout::Bottom()) {
            const int oldX=selectedX,oldY=selectedY;
            if(!touchSelect(x,y))return;
            Workspace& d=desks[static_cast<size_t>(deskIndex)];
            const int i=itemAt(d,selectedX,selectedY);
            if(editing) {
                if(i>=0) {
                    touchPressActive=true;
                    touchPressFingerId=e.tfinger.fingerId;
                    touchPressStartX=x;
                    touchPressStartY=y;
                    desknx::workspace_ops::CellPoint grab{};
                    if(desknx::workspace_ops::cellFromPoint(
                           x,y,LEFT,TOP,CW,CH,GX,GY,true,grab)) {
                        touchDragOffsetX=grab.x-selectedX;
                        touchDragOffsetY=grab.y-selectedY;
                    } else {
                        touchDragOffsetX=touchDragOffsetY=0;
                    }
                    if(oldX==selectedX&&oldY==selectedY) {
                        dragging=true;
                        touchDragging=true;
                        touchDragTabStart=tabStart();
                    }
                } else {
                    openList();
                }
            } else if(i>=0) {
                const Tile selectedTile=d.tiles[static_cast<size_t>(i)];
                const bool deliberateDoubleTap=lastHomeTapDesk==deskIndex&&
                    lastHomeTapX==selectedTile.x&&lastHomeTapY==selectedTile.y&&
                    static_cast<Uint32>(SDL_GetTicks()-lastHomeTapTick)<=420;
                if(deliberateDoubleTap) {
                    lastHomeTapX=lastHomeTapY=lastHomeTapDesk=-1;
                    lastHomeTapTick=0;
                    launch(selectedTile);
                } else {
                    lastHomeTapX=selectedTile.x;
                    lastHomeTapY=selectedTile.y;
                    lastHomeTapDesk=deskIndex;
                    lastHomeTapTick=SDL_GetTicks();
                    setStatus(languageRussian?"ВЫБРАНО — НАЖМИТЕ ЕЩЁ РАЗ ДЛЯ ЗАПУСКА":
                        "SELECTED — TAP AGAIN TO OPEN",1800);
                }
            } else {
                lastHomeTapX=lastHomeTapY=lastHomeTapDesk=-1;
                openList();
            }
            return;
        }
    } else if(e.type==SDL_FINGERMOTION&&listOpen&&catalogueTouchActive&&
              gSurfaceManager.isTop(SurfaceId::Library)) {
        const int y=static_cast<int>(e.tfinger.y*SH);
        if(std::abs(y-catalogueTouchStartY)>=10) catalogueTouchMoved=true;
        if(catalogueTouchMoved) {
            const int deltaRows=(catalogueTouchStartY-y)/130;
            if(deltaRows!=0) {
                const auto available=visibleCatalogueSnapshot();
                listIndex=desknx::library_grid::move(
                    listIndex,static_cast<int>(available.size()),0,deltaRows);
                listOffset=desknx::library_grid::offsetForSelection(
                    listIndex,static_cast<int>(available.size()));
                loadPlayStatsForSelection();
                catalogueTouchStartY=y;
            }
        }
    } else if(e.type==SDL_FINGERUP&&listOpen&&catalogueTouchActive&&
              gSurfaceManager.isTop(SurfaceId::Library)&&
              e.tfinger.fingerId==catalogueTouchFingerId) {
        if(catalogueTouchMoved) lastCatalogueTap=-1;
        catalogueTouchActive=false;
        catalogueTouchMoved=false;
        catalogueTouchFingerId=0;
    } else if(e.type==SDL_FINGERMOTION&&touchPressActive&&!touchDragging&&
              !gSurfaceManager.hasBlockingSurface()) {
        const int x=static_cast<int>(e.tfinger.x*SW),y=static_cast<int>(e.tfinger.y*SH);
        if(std::abs(x-touchPressStartX)+std::abs(y-touchPressStartY)>=12) {
            dragging=true;
            touchDragging=true;
            touchDragTabStart=tabStart();
            if(desknx::ui::WorkspaceDockLayout::dragBand.contains(x,y)) {
                const int start=tabStart();
                const int slot=desknx::ui::WorkspaceDockLayout::dragTabSlotAt(
                    x,y,desknx::ui::WorkspaceDockStyleForTheme(themeIndex),
                    start,static_cast<int>(desks.size()));
                const int target=slot>=0?start+slot:-1;
                if(target>=0&&target<static_cast<int>(desks.size()))moveToDesk(target);
            } else {
                (void)touchSelect(x,y);
            }
        }
    } else if(e.type==SDL_FINGERMOTION&&touchDragging&&
              !gSurfaceManager.hasBlockingSurface()) {
        const int x=static_cast<int>(e.tfinger.x*SW),y=static_cast<int>(e.tfinger.y*SH);
        if(desknx::ui::WorkspaceDockLayout::dragBand.contains(x,y)) {
            const int start=tabStart();
            const int slot=desknx::ui::WorkspaceDockLayout::dragTabSlotAt(
                x,y,desknx::ui::WorkspaceDockStyleForTheme(themeIndex),
                start,static_cast<int>(desks.size()));
            const int target=slot>=0?start+slot:-1;
            if(target>=0&&target<static_cast<int>(desks.size()))moveToDesk(target);
        } else {
            touchSelect(x,y);
        }
    } else if(e.type==SDL_FINGERUP&&touchPressActive) {
        const bool moved=touchDragging;
        touchPressActive=false;
        touchPressFingerId=0;
        touchDragging=false;
        touchDragOffsetX=touchDragOffsetY=0;
        touchDragTabStart=-1;
        if(moved) {
            dragging=false;
            if(!gSurfaceManager.hasBlockingSurface()&&saveNow())
                setStatus("POSITION SAVED");
        }
    }
}
} // namespace

int main(int,char**) {
    // libnx normally mounts sdmc during __libnx_init(), before main(). Calling
    // fsdevMountSdmc() again fails because a device with the same name already
    // exists; the old code treated that expected condition as "no SD card".
    // Reuse and probe the pre-mounted device first, and only mount when absent.
    Result sdMountRc = 0;
    const bool sdWasAlreadyMounted =
        fsdevGetDeviceFileSystem("sdmc") != nullptr;
    int sdProbeErrno = 0;
    auto probeSdRoot = [&]() {
        struct statvfs probe{};
        errno = 0;
        const int rc = statvfs("sdmc:/", &probe);
        sdProbeErrno = rc == 0 ? 0 : errno;
        return rc == 0;
    };

    if (sdWasAlreadyMounted) {
        sdMounted = probeSdRoot();
        if (!sdMounted) {
            // The registered device may refer to a card removed between
            // libnx startup and main(). Detach that stale handle and retry
            // the normal mount once; never mount over an existing device.
            const int unmountRc = fsdevUnmountDevice("sdmc");
            if (unmountRc == 0) {
                gStorageControlPlane.setMounted(false);
                sdMountRc = fsdevMountSdmc();
                if (R_SUCCEEDED(sdMountRc)) sdMounted = probeSdRoot();
            }
        }
    } else {
        sdMountRc = fsdevMountSdmc();
        if (R_SUCCEEDED(sdMountRc)) sdMounted = probeSdRoot();
        // A concurrent/automatic mount between the existence check and mount
        // is harmless: accept it after verifying the actual SD root.
        if (!sdMounted && fsdevGetDeviceFileSystem("sdmc") != nullptr)
            sdMounted = probeSdRoot();
    }

    gStorageControlPlane.setMounted(sdMounted.load(std::memory_order_acquire));
    storageMountGenerationSnapshot.store(
        gStorageControlPlane.mountGeneration(),std::memory_order_release);
    desknx::diag::Initialize(sdMounted.load(std::memory_order_acquire));
#ifdef DESKNX_SYSTEM_APPLET
    constexpr const char* buildMode = "system-applet";
#else
    constexpr const char* buildMode = "standalone-nro";
#endif
    const AppletType appletType = appletGetAppletType();
    desknx::diag::Write("session", "start",
        "mode=%s applet_type=%u application_mode=%d sd_mounted=%d sd_pre_mounted=%d sd_probe_errno=%d sd_mount_rc=0x%08X",
        buildMode, static_cast<unsigned int>(appletType),
        appletType == AppletType_Application ? 1 : 0,
        sdMounted.load(std::memory_order_acquire) ? 1 : 0, sdWasAlreadyMounted ? 1 : 0,
        sdProbeErrno, static_cast<unsigned int>(sdMountRc));
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)!=0){
        desknx::diag::Write("startup", "sdl_init_failed", "error=%s", SDL_GetError());
        
        return 1;
    }
    desknx::diag::Write("startup", "sdl_init_ok", "sdl_version=%u.%u.%u",
        SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_PATCHLEVEL);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"1");
    window=SDL_CreateWindow("Transwitch Launcher",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,SW,SH,SDL_WINDOW_FULLSCREEN_DESKTOP);
    if(!window){
        desknx::diag::Write("startup", "window_create_failed", "error=%s", SDL_GetError());
        SDL_Quit();return 2;
    }
    desknx::diag::Write("startup", "window_created", "logical_width=%d logical_height=%d", SW, SH);
    renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!renderer)renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
    if(!renderer){
        desknx::diag::Write("startup", "renderer_create_failed", "error=%s", SDL_GetError());
        SDL_DestroyWindow(window);SDL_Quit();return 3;
    }
    SDL_RendererInfo rendererInfo{};
    const int rendererInfoRc = SDL_GetRendererInfo(renderer, &rendererInfo);
    rendererVsync=(rendererInfoRc==0)&&(rendererInfo.flags&SDL_RENDERER_PRESENTVSYNC);
    desknx::diag::Write("startup", "renderer_ready", "name=%s info_rc=%d flags=0x%08X vsync=%d",
        rendererInfo.name ? rendererInfo.name : "unknown", rendererInfoRc,
        static_cast<unsigned int>(rendererInfo.flags),rendererVsync?1:0);
    SDL_RenderSetLogicalSize(renderer,SW,SH);SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    // Diagnostic file writes are performed by a low-priority worker from this
    // point onward; status updates and input handlers only enqueue fixed records.
    (void)desknx::diag::StartAsyncWriter();
    if(!gVisualEngine.initialize(renderer,SW,SH))
        desknx::diag::Write("visual","engine_init_failed","fallback=direct_sdl_primitives");
    gUiComponents.bind(&gVisualEngine,renderer);
    gTileRenderer.bind(&gVisualEngine,&gUiComponents,renderer);
    gUiComponents.setThemeModule(desknx::ui::ThemeRegistry::fromLegacyIndex(themeIndex),
        desknx::ui::ColorToken{BLUE.r,BLUE.g,BLUE.b,BLUE.a});
    const auto& visualProfile=gVisualEngine.rendererProfile();
    desknx::diag::Write("visual","renderer_profile",
        "name=%s flags=0x%08X accelerated=%d software=%d vsync=%d target_textures=%d max_texture=%dx%d",
        visualProfile.name.c_str(),static_cast<unsigned int>(visualProfile.flags),
        visualProfile.accelerated?1:0,visualProfile.software?1:0,
        visualProfile.presentVsync?1:0,visualProfile.targetTextures?1:0,
        visualProfile.maxTextureWidth,visualProfile.maxTextureHeight);
    catalogueMutex=SDL_CreateMutex();ipcMutex=SDL_CreateMutex();
    storageCommitMutex=SDL_CreateMutex();
    desknx::diag::Write("storage","commit_mutex_ready",
        "available=%d",storageCommitMutex?1:0);
    playStatsMutex=SDL_CreateMutex();
    storageStatsMutex=SDL_CreateMutex();

    // Match SLauncher's startup order: query the real firmware version and
    // publish it to libnx BEFORE initializing version-gated NS services.
    // Initializing NS later from the scan worker while libnx still reports an
    // unknown/default HOS version can make NS calls fail or stall on firmware
    // newer than the build SDK.
    const Result setsysRc = setsysInitialize();
    const bool setsysReady = R_SUCCEEDED(setsysRc);
    setsysServiceReady=setsysReady;
    SetSysFirmwareVersion firmware{};
    const Result firmwareRc = setsysReady ? setsysGetFirmwareVersion(&firmware) : setsysRc;
    const bool firmwareRead = setsysReady && R_SUCCEEDED(firmwareRc);
    if (firmwareRead) {
        hosversionSet(MAKEHOSVERSION(firmware.major, firmware.minor,
                                     firmware.micro) | BIT(31));
    }
    desknx::diag::Write("startup", "firmware",
        "setsys_rc=0x%08X firmware_rc=0x%08X firmware_read=%d version=%u.%u.%u",
        static_cast<unsigned int>(setsysRc), static_cast<unsigned int>(firmwareRc),
        firmwareRead ? 1 : 0, firmware.major, firmware.minor, firmware.micro);
    std::uint32_t nsInitError = 0;
    const bool nsServicesReady = desknx::catalog::InitializeServices(nsInitError);
    desknx::diag::Write("startup", "services_ready", "ns_ready=%d ns_error=0x%08X",
        nsServicesReady ? 1 : 0, static_cast<unsigned int>(nsInitError));
    if (sdMounted) {
        mkdir("sdmc:/switch", 0777);
        mkdir("sdmc:/switch/DeskNX", 0777);
        if (FILE* log = std::fopen("sdmc:/switch/DeskNX/catalogue.log", "a")) {
            std::fprintf(log,
                "[%lld] startup setsys_ready=%d firmware_read=%d firmware=%u.%u.%u ns_ready=%d ns_error=0x%08X\n",
                static_cast<long long>(std::time(nullptr)), setsysReady ? 1 : 0,
                firmwareRead ? 1 : 0, firmware.major, firmware.minor, firmware.micro,
                nsServicesReady ? 1 : 0, static_cast<unsigned int>(nsInitError));
            std::fclose(log);
        }
    }

    desknx::diag::Write("storage","persistent_paths",
        "catalogue=sdmc:/switch/DeskNX/cache/catalogue.tsv names=sdmc:/switch/DeskNX/cache/game-names.tsv icons=sdmc:/switch/DeskNX/cache/icons layout=%s active=%s settings=%s history=%s",
        CFG_FILE,ACTIVE_WORKSPACE_FILE,SETTINGS_FILE,HISTORY_FILE);
    struct stat catalogueCacheStat{}, nameCacheStat{};
    const bool catalogueCacheExists=stat("sdmc:/switch/DeskNX/cache/catalogue.tsv",&catalogueCacheStat)==0&&S_ISREG(catalogueCacheStat.st_mode);
    const bool nameCacheExists=stat("sdmc:/switch/DeskNX/cache/game-names.tsv",&nameCacheStat)==0&&S_ISREG(nameCacheStat.st_mode);
    desknx::diag::Write("catalogue","persistent_cache_state",
        "catalogue_exists=%d catalogue_bytes=%lld names_exists=%d names_bytes=%lld",
        catalogueCacheExists?1:0,
        catalogueCacheExists?static_cast<long long>(catalogueCacheStat.st_size):0LL,
        nameCacheExists?1:0,
        nameCacheExists?static_cast<long long>(nameCacheStat.st_size):0LL);
    loadHistory();
    loadFavorites();
    loadCalendarNotes();
    struct stat layoutStat{}, backupStat{};
    const bool layoutExists = stat(CFG_FILE, &layoutStat) == 0;
    const bool backupExists = stat(CFG_BAK_FILE, &backupStat) == 0;
    layoutLoaded = loadLayout();
    desknx::diag::Write("layout","startup_primary_result",
        "loaded=%d primary_exists=%d primary_bytes=%lld backup_exists=%d",
        layoutLoaded?1:0,layoutExists?1:0,
        layoutExists?static_cast<long long>(layoutStat.st_size):0LL,
        backupExists?1:0);
    bool restoredFromBackup = false;
    if (!layoutLoaded && backupExists && loadLayoutFrom(CFG_BAK_FILE)) {
        // The primary may be missing as well as corrupt. Never discard the only
        // valid backup until the old primary has been preserved or is absent.
        if (layoutExists && !backupBrokenLayout())
            layoutSaveBlocked = true;
        layoutLoaded = true;
        restoredFromBackup = true;
        setStatus("LAYOUT RESTORED FROM BACKUP", 5000);
    } else if (layoutExists && !layoutLoaded) {
        if (!backupBrokenLayout())
            layoutSaveBlocked = true;
        defaultLayout();
        defaultLayoutPending=true;
        desknx::diag::Write("layout","defaults_created","reason=primary_invalid backup_unavailable");
    } else if (!layoutLoaded) {
        defaultLayout();
        defaultLayoutPending=true;
        desknx::diag::Write("layout","defaults_created","reason=no_persisted_layout");
    }
    if(layoutLoaded && loadActiveWorkspaceState()) {
        setStatus("RESTORED: "+desks[static_cast<size_t>(deskIndex)].name,2500);
    } else if(layoutLoaded) {
        // Migrate existing layouts to the separate active-workspace marker.
        (void)saveActiveWorkspaceState();
    }
    // Restore the user's last desk before publishing a recovered backup.
    // Saving the backup first would overwrite the valid marker with its older
    // active index and could silently forget the desk selected before shutdown.
    if(restoredFromBackup&&!layoutSaveBlocked) {
        if(saveLayout())setStatus("LAYOUT RESTORED FROM BACKUP",5000);
    }

    if (layoutRecoveredTiles > 0 || layoutDroppedTiles > 0) {
        char message[96]{};
        std::snprintf(message, sizeof(message), "LAYOUT RECOVERED: %zu MOVED, %zu OMITTED",
                      layoutRecoveredTiles, layoutDroppedTiles);
        setStatus(message, 6000);
    } else if (restoredFromBackup) {
        setStatus("LAYOUT RESTORED FROM BACKUP", 5000);
    }

    loadLauncherSettings();
    loadGameNameOverrides();
    applyGameNameOverridesToWorkspaces();
    applyThemePalette();
    if(layoutLoaded&&layoutPrimaryNeedsRewrite&&(layoutRecoveredTiles>0||layoutDroppedTiles>0)) {
        if(!layoutSaveBlocked) {
            layoutUserModified=true;
            const bool queued=saveNow();
            desknx::diag::Write("layout","repair_persistence_queued",
                "recovered=%zu dropped=%zu queued=%d",layoutRecoveredTiles,layoutDroppedTiles,queued?1:0);
        } else desknx::diag::Write("layout","repair_persistence_blocked",
            "recovered=%zu dropped=%zu reason=preserve_original",layoutRecoveredTiles,layoutDroppedTiles);
    }
    PadState pad{};padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);
    setStatus("STARTING TRANSWITCH...",5000);
    drawScreen(); // first frame precedes application enumeration, SD recursion and font service init
#ifdef DESKNX_SYSTEM_APPLET
    const Result readyRc=sendIpc([]{return desknx::ipc::SendMenuReady();});
    if(R_FAILED(readyRc))setStatus("SYSTEM BACKEND NOT CONNECTED",5000);
    else setStatus("TRANSWITCH READY - CATALOGUE LOADING",4000);
    startHeartbeatThread();
#else
    setStatus("CATALOGUE LOADING - Y ADD  X EDIT",5000);
#endif
    IMG_Init(IMG_INIT_JPG|IMG_INIT_PNG);
    gWorkspaceBackgroundCache.setRenderer(renderer);
    gIconCache.setSteamGridDbStorageContextProvider(&steamGridDbStorageContext);
    gIconCache.setRenderer(renderer);
    // The nine authored SVG controls are parsed/rasterized once at startup;
    // thereafter they are ordinary cached SDL textures with no per-frame work.
    gVectorIconCache.setRenderer(renderer);
    gFontRenderer.setRenderer(renderer);
    gFontRenderer.initialize(); // slow pl initialization cannot delay MenuReady
    if(fontPath.empty()) {
        const char* builtInFonts[]={
            "sdmc:/switch/DeskNX/media/fonts/NotoSans.ttf",
            "sdmc:/switch/DeskNX/media/fonts/OpenSans.ttf",
            "sdmc:/switch/DeskNX/media/fonts/NotoSansMono.ttf"
        };
        for(const char* candidate:builtInFonts) {
            struct stat fontStat{};
            if(stat(candidate,&fontStat)==0&&S_ISREG(fontStat.st_mode)&&fontStat.st_size>0) {
                fontPath=candidate;
                break;
            }
        }
    }
    gIconCache.setCustomIconPackDir(iconPackPath);
    gIconCache.setGameIconOverridesDir(GAME_ICON_OVERRIDES_DIR);
    std::uint64_t initialFontStorageGeneration=0;
    if(!fontPath.empty()&&
       (!captureStorageGeneration(initialFontStorageGeneration) ||
        !gFontRenderer.setCustomFont(fontPath,initialFontStorageGeneration,
                                     storageGenerationIsCurrent))) {
        desknx::diag::Write("font","load_failed","path=%s error=%s",
            fontPath.c_str(),TTF_GetError());
        fontPath.clear();
        setStatus("CUSTOM FONT UNAVAILABLE - USING SYSTEM FONT",3000);
        (void)saveLauncherSettings();
    } else if(!fontPath.empty()) {
        desknx::diag::Write("font","loaded","path=%s bundled=%d",fontPath.c_str(),
            fontPath.find("/media/fonts/")!=std::string::npos?1:0);
    } else {
        desknx::diag::Write("font","using_system_fallback","reason=no_builtin_font_found");
    }
    if(!wallpaperPath.empty()&&!loadWallpaperTexture(wallpaperPath)) {
        wallpaperPath.clear();
        setStatus("WALLPAPER UNAVAILABLE - USING DEFAULT",3000);
        (void)saveLauncherSettings();
    }
    if(layoutNeedsMigration&&layoutLoaded&&saveLayout())
        layoutNeedsMigration=false;

    if (!nsServicesReady) {
        char message[80]{};
        std::snprintf(message, sizeof(message), "NS INIT FAILED: 0X%08X",
                      static_cast<unsigned int>(nsInitError));
        setStatus(message, 6000);
    }
    SDL_AtomicSet(&catalogueStop,0);
    gSystemTelemetryReady=gSystemTelemetry.start(setsysServiceReady);
    if(!gSystemTelemetryReady)
        desknx::diag::Write("telemetry","worker_start_failed",
            "system widgets will show unavailable values");
    if(storageStatsMutex)
        storageStatsThread=SDL_CreateThread(storageStatsThreadMain,"DeskNX storage stats",nullptr);
    if(!storageStatsThread)
        desknx::diag::Write("storage","stats_thread_create_failed","storage widget will show unavailable values");
    if(!captureStorageGenerationEpoch(catalogueInitialRequest.storageGeneration))
        catalogueInitialRequest.storageGeneration=
            storageMountGenerationSnapshot.load(std::memory_order_acquire);
    catalogueThread=SDL_CreateThread(catalogueThreadMain,
        "DeskNX catalogue",&catalogueInitialRequest);
    if(!catalogueThread){
        desknx::diag::Write("catalogue", "thread_create_failed", "fallback= synchronous_scan");
        setStatus("BACKGROUND SCAN UNAVAILABLE",3000);
        const auto startupCatalogue=desknx::catalog::Scan(nullptr,
            &catalogueInitialRequest,false,catalogueScanCancelRequested,
            &catalogueInitialRequest,commitCatalogueCacheFileForGeneration,
            &catalogueInitialRequest,catalogueInitialRequest.storageGeneration);
        if(startupCatalogue.cancelled || !publishCatalogue(startupCatalogue,
            &catalogueInitialRequest.storageGeneration))
            finishStaleCatalogueScan();
    }
    if(!consoleUsersLoaded) loadConsoleUsers();
    Uint32 previousFrameTick = SDL_GetTicks();
    Uint32 lastSlowFrameLog = 0;
    const Uint64 performanceFrequency=SDL_GetPerformanceFrequency();
    Uint64 metricsWindowStart=SDL_GetPerformanceCounter();
    std::uint64_t metricsFrames=0,metricsSlowFrames=0;
    double metricsFrameSumMs=0.0,metricsRenderSumMs=0.0,metricsMaximumFrameMs=0.0;
    double metricsInputSumMs=0.0,metricsPresentSumMs=0.0;
    double metricsMaximumInputMs=0.0,metricsMaximumPresentMs=0.0;
    std::array<double,128> frameTimeSamples{};
    std::size_t frameTimeSampleCount=0,frameTimeSampleCursor=0;
    struct MainLoopStageStats { Uint64 totalTicks{0},maximumTicks{0}; std::uint32_t calls{0},overTenMs{0}; };
    static constexpr const char* MainLoopStageNames[]={"layout_save","auxiliary_save","launcher_settings_save",
        "play_stats","font_warmup","steamgriddb_picker","steamgriddb_cache_cleanup","system_telemetry","active_workspace_marker"};
    std::array<MainLoopStageStats,sizeof(MainLoopStageNames)/sizeof(MainLoopStageNames[0])> mainLoopStageStats{};
    auto measureMainLoopStage=[&](std::size_t index,auto&& operation) {
        const Uint64 start=SDL_GetPerformanceCounter();operation();
        const Uint64 elapsed=SDL_GetPerformanceCounter()-start;
        if(index>=mainLoopStageStats.size())return;
        auto& stage=mainLoopStageStats[index];++stage.calls;stage.totalTicks+=elapsed;
        stage.maximumTicks=std::max(stage.maximumTicks,elapsed);
        if(performanceFrequency>0&&static_cast<double>(elapsed)*1000.0/static_cast<double>(performanceFrequency)>=10.0)
            ++stage.overTenMs;
    };
    while(running&&appletMainLoop()) {
        const Uint64 frameStartCounter=SDL_GetPerformanceCounter();
        bool ready=false,complete=false,truncated=false;
        readCatalogueState(ready,complete,truncated);
        const Uint32 frameNow = SDL_GetTicks();
        const Uint32 frameDelta = frameNow - previousFrameTick;
        previousFrameTick = frameNow;
        if (frameDelta > 500 && frameNow - lastSlowFrameLog > 5000) {
            lastSlowFrameLog = frameNow;
            desknx::diag::Write("runtime", "slow_frame",
                "delta_ms=%u catalogue_ready=%d scan_complete=%d",
                frameDelta, ready ? 1 : 0, complete ? 1 : 0);
        }
        if(complete&&defaultLayoutPending) {
            // On first launch the default desks are populated only after the
            // catalogue is ready. Saving an active workspace switch must not
            // cancel this population; actual content edits must be preserved.
            if(!layoutUserModified)defaultLayout();
            const bool saved=saveNow();
            // Finalize the first-run decision even if SD is read-only. Keep the
            // in-memory desks intact and do not rebuild them every frame.
            layoutLoaded=true;
            defaultLayoutPending=false;
            if(saved)setStatus("LAUNCHER READY - Y ADD  X EDIT",4000);
        }
        if(complete&&truncated&&!catalogueWarningShown){catalogueWarningShown=true;setStatus("CATALOGUE LIMIT REACHED - SOME ITEMS HIDDEN",5000);}
#ifdef DESKNX_SYSTEM_APPLET
        if(SDL_AtomicGet(&heartbeatError)){SDL_AtomicSet(&heartbeatError,0);setStatus("SYSTEM BACKEND IPC UNAVAILABLE",2500);}
        consumeInitialState(); // IPC-06: queued at backend launch, read once
        pollBackendEvents();   // §4.4: AppExited / AppLaunchFailed / SdRemoved / LowBattery
#endif
        const Uint64 controllerInputStarted=SDL_GetPerformanceCounter();
        padUpdate(&pad);
        const u64 buttonDown=padGetButtonsDown(&pad);
        const HidAnalogStickState leftStick=padGetStickPos(&pad,0);
        constexpr int StickThreshold=13500;
        u64 stickDirections=0;
        if(leftStick.x < -StickThreshold)stickDirections|=HidNpadButton_Left;
        else if(leftStick.x > StickThreshold)stickDirections|=HidNpadButton_Right;
        if(leftStick.y > StickThreshold)stickDirections|=HidNpadButton_Up;
        else if(leftStick.y < -StickThreshold)stickDirections|=HidNpadButton_Down;
        static u64 previousStickDirections=0;
        if(gInputFocusResetPending)previousStickDirections=stickDirections;
        const u64 newlyPressedStickDirections=stickDirections&~previousStickDirections;
        previousStickDirections=stickDirections;
        const u64 keys=buttonDown|newlyPressedStickDirections;
        if(keys)keyInput(keys,false);
        // Holding a direction repeats navigation after a short, responsive delay.
        // Modal ownership remains centralized in keyInput().
        {
            static Uint32 holdStart = 0, lastRepeat = 0;
            static u64 lastHeldDirs = 0;
            const u64 held = padGetButtons(&pad)|stickDirections;
            const u64 dirs = HidNpadButton_Left|HidNpadButton_Right|HidNpadButton_Up|HidNpadButton_Down;
            if(gInputFocusResetPending) {
                holdStart=SDL_GetTicks();
                lastRepeat=holdStart;
                lastHeldDirs=held&dirs;
                gInputFocusResetPending=false;
            }
            // Navigation modals handle directional input themselves; keep key
            // repeat active in the library, recent list and power menu. The
            // destructive workspace-confirmation prompt remains single-shot.
            const bool modalBlocksRepeat = deletePrompt;
            if(!modalBlocksRepeat && (held&dirs) && !touchDragging) {
                const Uint32 now = SDL_GetTicks();
                if((held&dirs) != lastHeldDirs) { holdStart=now; lastRepeat=now; lastHeldDirs=held&dirs; }
                else if(now-holdStart >= 240 && now-lastRepeat >= 62) {
                    lastRepeat = now;
                    u64 rep = 0;
                    if(held&HidNpadButton_Left)  rep|=HidNpadButton_Left;
                    if(held&HidNpadButton_Right) rep|=HidNpadButton_Right;
                    if(held&HidNpadButton_Up)    rep|=HidNpadButton_Up;
                    if(held&HidNpadButton_Down)  rep|=HidNpadButton_Down;
                    keyInput(rep, true);
                }
            } else {
                lastHeldDirs = 0;
            }
        }
        const Uint64 controllerInputFinished=SDL_GetPerformanceCounter();
        measureMainLoopStage(0,[&]{pumpAsyncLayoutSaver();});
        measureMainLoopStage(1,[&]{pumpAuxiliarySaves(false);});
        measureMainLoopStage(2,[&]{pumpLauncherSettingsSave();});
        measureMainLoopStage(3,[&]{pumpPlayStatsQuery();});
        measureMainLoopStage(4,[&]{(void)gFontRenderer.pumpWarmup();});
        if(gFontRenderer.consumeLoadFailure()) {
            fontPath=gFontRenderer.customFontPath();
            scheduleLauncherSettingsSave(0);
            desknx::diag::Write("font","load_rejected",
                "fallback=%s",fontPath.empty()?"system":fontPath.c_str());
            setStatus(languageRussian
                ?"ШРИФТ НЕ ПОДХОДИТ — ПРЕДЫДУЩИЙ СОХРАНЁН"
                :"FONT REJECTED — PREVIOUS FONT RESTORED",4500);
        }
        const Uint64 touchInputStarted=SDL_GetPerformanceCounter();
        SDL_Event event;
        while(SDL_PollEvent(&event)) {
            if(event.type==SDL_QUIT) {
                appletRequestExitToSelf();
                running=false;
            } else if(event.type==SDL_RENDER_DEVICE_RESET) {
                // SDL keeps the SDL_Renderer pointer but invalidates every
                // texture created by it. Rebuild all texture owners together
                // at this event boundary before the next UI frame is drawn.
                desknx::diag::Write("renderer","device_reset_begin",
                    "font_generation=%llu",
                    static_cast<unsigned long long>(gFontRenderer.rendererGeneration()));

                gWorkspaceBackgroundCache.invalidateRendererResources();
                gIconCache.invalidateRendererResources();
                gVectorIconCache.invalidateRendererResources();
                gTileRenderer.invalidateRendererResources();
                gFontRenderer.invalidateRendererResources();

                if(steamGridDbPreviewTexture) {
                    SDL_DestroyTexture(steamGridDbPreviewTexture);
                    steamGridDbPreviewTexture=nullptr;
                }
                steamGridDbPreviewRevision=UINT64_MAX;

                const bool visualReady=gVisualEngine.initialize(renderer,SW,SH);
                gUiComponents.bind(&gVisualEngine,renderer);
                gTileRenderer.bind(&gVisualEngine,&gUiComponents,renderer);
                (void)SDL_RenderSetLogicalSize(renderer,SW,SH);
                (void)SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);

                desknx::diag::Write("renderer","device_reset_complete",
                    "visual_engine_ready=%d font_renderer_generation=%llu",
                    visualReady?1:0,
                    static_cast<unsigned long long>(gFontRenderer.rendererGeneration()));
                if(!visualReady)
                    desknx::diag::Write("renderer","device_reset_fallback",
                        "fallback=direct_sdl_primitives");
            } else if((event.type==SDL_WINDOWEVENT&&
                       event.window.event==SDL_WINDOWEVENT_FOCUS_LOST) ||
                      event.type==SDL_APP_WILLENTERBACKGROUND) {
                // Some platform transitions may not deliver the matching
                // finger-up. Retire pointer ownership before input resumes.
                cancelTouchCapturesForFocusLoss();
            } else {
                touchInput(event);
            }
        }
        const Uint64 touchInputFinished=SDL_GetPerformanceCounter();
        const double inputMs=performanceFrequency>0
            ?static_cast<double>((controllerInputFinished-controllerInputStarted)+
                (touchInputFinished-touchInputStarted))*1000.0/
                static_cast<double>(performanceFrequency):0.0;
        measureMainLoopStage(5,[&]{pumpSteamGridDbPicker();});
        measureMainLoopStage(6,[&]{pumpSteamGridDbCacheCleanup();});
        measureMainLoopStage(7,[&]{pumpSystemTelemetrySnapshot();});
        // SPL is sampled on the main update path at a bounded retry cadence;
        // it is never opened by the widget renderer.
        if(hasWidgetKind(Kind::System)&&!atmosphereVersionAvailable)
            refreshAtmosphereVersion();
        if(hasWidgetKind(Kind::Favorites)||hasWidgetKind(Kind::GameLibrary))
            prepareWidgetCollectionSnapshots();
        const Uint32 persistenceNow=SDL_GetTicks();
        if(activeWorkspaceMarkerPending&&static_cast<Sint32>(persistenceNow-activeWorkspaceMarkerDue)>=0)
            measureMainLoopStage(8,[&]{(void)flushActiveWorkspaceSave();});
        const Uint32 renderStarted=SDL_GetTicks();
        const Uint64 renderStartCounter=SDL_GetPerformanceCounter();
        drawScreen();
        const Uint64 renderEndCounter=SDL_GetPerformanceCounter();
        const double renderTotalMs=performanceFrequency>0
            ?static_cast<double>(renderEndCounter-renderStartCounter)*1000.0/
                static_cast<double>(performanceFrequency):0.0;
        const double presentWaitMs=std::max(0.0,gLastPresentWaitMs);
        const double renderMs=std::max(0.0,renderTotalMs-presentWaitMs);
        // Present already waits for the display when VSync is active. Sleeping
        // another 16ms here capped the accelerated path at roughly 30 FPS.
        if(!rendererVsync) {
            const Uint32 elapsed=SDL_GetTicks()-renderStarted;
            if(elapsed<16)svcSleepThread(static_cast<s64>(16-elapsed)*1'000'000LL);
        }
        const Uint64 frameEndCounter=SDL_GetPerformanceCounter();
        const double frameMs=performanceFrequency>0
            ?static_cast<double>(frameEndCounter-frameStartCounter)*1000.0/
                static_cast<double>(performanceFrequency):0.0;
        gRuntimeMetrics.record(desknx::runtime::Metric::FrameTime,frameMs);
        gRuntimeMetrics.record(desknx::runtime::Metric::RenderTime,renderMs);
        gRuntimeMetrics.record(desknx::runtime::Metric::PresentWait,presentWaitMs);
        gRuntimeMetrics.record(desknx::runtime::Metric::InputLatency,inputMs);
        ++metricsFrames;
        frameTimeSamples[frameTimeSampleCursor]=frameMs;
        frameTimeSampleCursor=(frameTimeSampleCursor+1)%frameTimeSamples.size();
        if(frameTimeSampleCount<frameTimeSamples.size())++frameTimeSampleCount;
        metricsFrameSumMs+=frameMs;
        metricsRenderSumMs+=renderMs;
        metricsInputSumMs+=inputMs;
        metricsPresentSumMs+=presentWaitMs;
        metricsMaximumFrameMs=std::max(metricsMaximumFrameMs,frameMs);
        metricsMaximumInputMs=std::max(metricsMaximumInputMs,inputMs);
        metricsMaximumPresentMs=std::max(metricsMaximumPresentMs,presentWaitMs);
        if(frameMs>20.0)++metricsSlowFrames;
        if(performanceFrequency>0&&frameEndCounter-metricsWindowStart>=
            performanceFrequency*5) {
            const double windowMs=static_cast<double>(
                frameEndCounter-metricsWindowStart)*1000.0/
                static_cast<double>(performanceFrequency);
            runtimeFrameMetrics.fps=windowMs>0.0
                ?static_cast<double>(metricsFrames)*1000.0/windowMs:0.0;
            runtimeFrameMetrics.averageFrameMs=metricsFrames
                ?metricsFrameSumMs/static_cast<double>(metricsFrames):0.0;
            runtimeFrameMetrics.averageRenderMs=metricsFrames
                ?metricsRenderSumMs/static_cast<double>(metricsFrames):0.0;
            runtimeFrameMetrics.averageInputMs=metricsFrames
                ?metricsInputSumMs/static_cast<double>(metricsFrames):0.0;
            runtimeFrameMetrics.averagePresentWaitMs=metricsFrames
                ?metricsPresentSumMs/static_cast<double>(metricsFrames):0.0;
            runtimeFrameMetrics.maximumFrameMs=metricsMaximumFrameMs;
            if(frameTimeSampleCount>0) {
                auto sortedSamples=frameTimeSamples;
                std::sort(sortedSamples.begin(),
                    sortedSamples.begin()+static_cast<std::ptrdiff_t>(frameTimeSampleCount));
                const std::size_t p95Index=std::min(frameTimeSampleCount-1,
                    static_cast<std::size_t>(std::ceil(
                        static_cast<double>(frameTimeSampleCount)*0.95))-1);
                runtimeFrameMetrics.p95FrameMs=sortedSamples[p95Index];
            }
            runtimeFrameMetrics.maximumInputMs=metricsMaximumInputMs;
            runtimeFrameMetrics.maximumPresentWaitMs=metricsMaximumPresentMs;
            runtimeFrameMetrics.slowFrames=metricsSlowFrames;
            runtimeFrameMetrics.updatedAt=SDL_GetTicks();
            desknx::diag::Write("runtime","frame_metrics",
                "fps=%.2f avg_frame_ms=%.3f p95_frame_ms=%.3f avg_render_ms=%.3f avg_input_ms=%.3f avg_present_ms=%.3f max_frame_ms=%.3f max_input_ms=%.3f max_present_ms=%.3f slow_frames=%llu",
                runtimeFrameMetrics.fps,runtimeFrameMetrics.averageFrameMs,
                runtimeFrameMetrics.p95FrameMs,runtimeFrameMetrics.averageRenderMs,
                runtimeFrameMetrics.averageInputMs,runtimeFrameMetrics.averagePresentWaitMs,
                runtimeFrameMetrics.maximumFrameMs,runtimeFrameMetrics.maximumInputMs,
                runtimeFrameMetrics.maximumPresentWaitMs,
                static_cast<unsigned long long>(runtimeFrameMetrics.slowFrames));
            const auto frameRolling=gRuntimeMetrics.summarize(
                desknx::runtime::Metric::FrameTime);
            const auto renderRolling=gRuntimeMetrics.summarize(
                desknx::runtime::Metric::RenderTime);
            const auto inputRolling=gRuntimeMetrics.summarize(
                desknx::runtime::Metric::InputLatency);
            const auto presentRolling=gRuntimeMetrics.summarize(
                desknx::runtime::Metric::PresentWait);
            const auto switchRolling=gRuntimeMetrics.summarize(
                desknx::runtime::Metric::WorkspaceSwitch);
            desknx::diag::Write("runtime","rolling_metrics",
                "frame_p95_ms=%.3f render_p95_ms=%.3f input_p95_ms=%.3f present_p95_ms=%.3f workspace_p95_ms=%.3f frame_max_ms=%.3f render_max_ms=%.3f input_max_ms=%.3f present_max_ms=%.3f workspace_max_ms=%.3f",
                frameRolling.p95Ms,renderRolling.p95Ms,inputRolling.p95Ms,
                presentRolling.p95Ms,switchRolling.p95Ms,
                frameRolling.maximumMs,renderRolling.maximumMs,inputRolling.maximumMs,
                presentRolling.maximumMs,switchRolling.maximumMs);
            const auto& visualStats=gVisualEngine.lastFrameStats();
            desknx::diag::Write("visual","frame_primitives",
                "fill_rect=%u fill_rect_batches=%u batched_rects=%u rounded_rect=%u rounded_batches=%u outlines=%u gradient_draws=%u gradient_rebuilds=%u texture_draws=%u radial_glows=%u shadow_layers=%u failures=%u",
                visualStats.filledRectCalls,visualStats.filledRectBatches,visualStats.batchedRectPrimitives,
                visualStats.roundedRectCalls,visualStats.roundedFillBatches,visualStats.outlineCalls,
                visualStats.gradientDrawCalls,visualStats.gradientTextureRebuilds,visualStats.textureDrawCalls,
                visualStats.radialGlowDrawCalls,visualStats.shadowLayers,visualStats.failedCalls);
            for(std::size_t i=0;i<mainLoopStageStats.size();++i) {
                const auto& stage=mainLoopStageStats[i];if(stage.calls==0)continue;
                const double avg=performanceFrequency>0?static_cast<double>(stage.totalTicks)*1000.0/
                    (static_cast<double>(performanceFrequency)*stage.calls):0.0;
                const double max=performanceFrequency>0?static_cast<double>(stage.maximumTicks)*1000.0/
                    static_cast<double>(performanceFrequency):0.0;
                desknx::diag::Write("runtime","main_loop_stage",
                    "stage=%s calls=%u avg_ms=%.3f max_ms=%.3f over_10ms=%u",
                    MainLoopStageNames[i],stage.calls,avg,max,stage.overTenMs);
                mainLoopStageStats[i]=MainLoopStageStats{};
            }
            metricsWindowStart=frameEndCounter;
            metricsFrames=metricsSlowFrames=0;
            metricsFrameSumMs=metricsRenderSumMs=metricsInputSumMs=metricsPresentSumMs=0.0;
            metricsMaximumFrameMs=metricsMaximumInputMs=metricsMaximumPresentMs=0.0;
            frameTimeSampleCount=0;
            frameTimeSampleCursor=0;
        }
    }
    // Stop catalogue discovery before shutting down the NS/account services
    // it uses. Its bounded cancellation checkpoints preserve the last-good
    // snapshot and avoid turning process shutdown into a full SD rescan.
    SDL_AtomicSet(&catalogueStop,1);
#ifdef DESKNX_SYSTEM_APPLET
    stopHeartbeatThread();
#endif
    gSystemTelemetry.stop();
    gSystemTelemetryReady=false;
    drainLauncherSettingsSave();
    drainAuxiliarySaves();
    // Queue the last transient preview cleanup while the SteamGridDB worker
    // is still accepting maintenance jobs; shutdown then drains and joins it.
    steamGridDbDestroyPreview();
    gSteamGridDbService.shutdown();
    // The storage worker only publishes a small snapshot, but it still owns
    // an SD read path and the shared mutex. Stop/join it before destroying
    // that mutex or unmounting SDMC.
    SDL_AtomicSet(&storageStatsStop,1);
    if(storageStatsThread){SDL_WaitThread(storageStatsThread,nullptr);storageStatsThread=nullptr;}

    // Always retire async SD writers before destroying SDL, unmounting SDMC,
    // or returning to the caller. On first run layoutLoaded can still be false
    // while a user-triggered save is already in flight; skipping this drain
    // allowed the process to exit with the only current snapshot unwritten.
    const bool asyncSavePendingAtExit =
        layoutSaveThread || activeLayoutSaveJob || layoutSaveScheduler.pending();
    desknx::diag::Write("layout","shutdown_flush_begin",
        "loaded=%d default_pending=%d user_modified=%d blocked=%d async_pending=%d",
        layoutLoaded?1:0,defaultLayoutPending?1:0,layoutUserModified?1:0,
        layoutSaveBlocked?1:0,asyncSavePendingAtExit?1:0);
    drainAsyncLayoutSaver();

    const bool shouldSaveAtExit =
        desknx::persistence::shouldSaveLayoutOnShutdown(
            sdMounted.load(std::memory_order_acquire),layoutSaveBlocked,!desks.empty(),
            layoutLoaded,defaultLayoutPending,layoutUserModified);
    bool finalLayoutSaveOk = true;
    if(shouldSaveAtExit) finalLayoutSaveOk=saveLayout();
    desknx::diag::Write("layout","shutdown_flush_end",
        "async_was_pending=%d save_requested=%d save_ok=%d loaded=%d",
        asyncSavePendingAtExit?1:0,shouldSaveAtExit?1:0,
        finalLayoutSaveOk?1:0,layoutLoaded?1:0);
    desknx::diag::Write("session", "shutdown_begin", "catalogue_thread=%d",
                        catalogueThread ? 1 : 0);
    playStatsPending=false;
    if(playStatsThread) {
        SDL_WaitThread(playStatsThread,nullptr);
        playStatsThread=nullptr;
    }
    if(catalogueThread){SDL_WaitThread(catalogueThread,nullptr);catalogueThread=nullptr;}
    desknx::catalog::ShutdownServices();
    if(accountServiceReady) {
        accountExit();
        accountServiceReady=false;
    }
    if (setsysReady) {setsysExit();setsysServiceReady=false;}

    gWorkspaceBackgroundCache.shutdown();
    gModalLayer.shutdown();
    gIconCache.shutdown();gVectorIconCache.shutdown();gFontRenderer.shutdown();
    IMG_Quit();
    if (playStatsMutex) SDL_DestroyMutex(playStatsMutex);
    if (storageStatsMutex) SDL_DestroyMutex(storageStatsMutex);
    if (ipcMutex) SDL_DestroyMutex(ipcMutex);
    if (storageCommitMutex) SDL_DestroyMutex(storageCommitMutex);
    if (catalogueMutex) SDL_DestroyMutex(catalogueMutex);
    gTileRenderer.shutdown();
    gUiComponents.bind(nullptr,nullptr);
    gVisualEngine.shutdown();
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    desknx::diag::Write("session", "end", "normal_exit=1");
    // Drain the bounded diagnostic queue before SDL and the SD filesystem go away.
    desknx::diag::ShutdownAsyncWriter();
    SDL_Quit();
    
    return 0;
}
