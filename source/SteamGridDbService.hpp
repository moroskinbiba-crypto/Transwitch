#pragma once

#include <desknx/SteamGridDbClient.hpp>
#include "SteamGridDbCache.hpp"
#include <SDL2/SDL.h>
#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <vector>

namespace desknx::steamgriddb {

using RemovePreviewCallback = bool (*)(std::uint64_t expectedGeneration,
                                       const char* path,void* context);

enum class ServiceStatus : unsigned char {
    Idle,Searching,MatchesReady,LoadingAssets,Browsing,PreviewLoading,
    Applying,Applied,Error
};

struct ServiceSnapshot {
    ServiceStatus status{ServiceStatus::Idle};
    std::string message;
    std::uint64_t titleId{0},gameId{0};
    std::string title,gameName;
    ArtworkKind kind{ArtworkKind::Grid};
    std::vector<GameResult> games;
    std::vector<ArtworkAsset> assets;
    int selectedAsset{0},previewAsset{-1};
    std::string previewPath;
    std::uint64_t previewStorageGeneration{0};
    std::shared_ptr<SDL_Surface> previewSurface;
    std::string cachePreviewPath;
    std::uint64_t cachePreviewStorageGeneration{0};
    std::shared_ptr<SDL_Surface> cachePreviewSurface;
    SteamGridDbCache::TitleSnapshot cacheTitle;
    bool cacheSnapshotPending{false},cacheSnapshotReady{false};
    std::uint64_t cacheSnapshotRevision{0};
    bool previewApplied{false},fullResolutionApplied{false};
    bool cacheMutationPending{false},cacheMutationSucceeded{false};
    std::uint64_t cacheMutationRevision{0};
    std::uint64_t previewRevision{0},revision{0};
};

class SteamGridDbService final {
public:
    SteamGridDbService()=default;
    ~SteamGridDbService();

    bool search(std::uint64_t titleId,const std::string& title,const std::string& apiKey,
                const CacheStorageContext& storage,bool useSavedMapping=true);
    bool loadAssets(std::uint64_t titleId,std::uint64_t gameId,const std::string& title,
                    const std::string& gameName,ArtworkKind kind,const std::string& apiKey,
                    const CacheStorageContext& storage);
    bool inspectCache(std::uint64_t titleId,const CacheStorageContext& storage,
                      bool useSelectedKind=true,ArtworkKind kind=ArtworkKind::Grid);
    bool selectAsset(int index);
    bool applySelected();
    bool pruneCache(std::uint64_t maximumBytes,
                    const std::vector<std::uint64_t>& installedTitleIds,
                    const CacheStorageContext& storage);
    bool activateCachedArtwork(std::uint64_t titleId,ArtworkKind kind,
                               const CacheStorageContext& storage);
    bool restoreSystemArtwork(std::uint64_t titleId,
                              const CacheStorageContext& storage);

    // Queue transient preview-file removal off the render/input thread.
    // The final delete is performed by the storage-generation owner callback.
    bool removePreviewFile(const std::string& path,std::uint64_t expectedGeneration,
                           RemovePreviewCallback callback,void* context=nullptr);
    void cancelBrowsing();
    ServiceSnapshot snapshot() const;
    void shutdown();

private:
    enum class JobType : unsigned char {
        Search,Assets,Preview,Apply,Cleanup,CleanupPreview,ActivateCached,RestoreSystem,InspectCache
    };
    struct Job {
        JobType type{JobType::Search};
        std::uint64_t revision{0},titleId{0},gameId{0};
        ArtworkKind kind{ArtworkKind::Grid};
        int assetIndex{0};
        std::string title,gameName,apiKey,previewPath;
        std::vector<std::uint64_t> installedTitleIds;
        std::uint64_t maximumCacheBytes{0};
        std::uint64_t cacheRequestRevision{0};
        bool useSelectedPreviewKind{true};
        CacheStorageContext storage{};
        std::uint64_t expectedStorageGeneration{0};
        RemovePreviewCallback removePreviewCallback{nullptr};
        void* removePreviewContext{nullptr};
        bool useSavedMapping{true};
        bool mappedLookup{false};
        ArtworkAsset asset;
    };
    struct NetworkCancelContext {
        SteamGridDbService* service{nullptr};
        std::uint64_t revision{0};
        CacheStorageContext storage{};
    };

    bool ensureWorker();
    static bool cancelNetwork(void* context);
    bool enqueue(Job job);
    static int SDLCALL workerEntry(void* context);
    int workerLoop();
    void publishError(std::uint64_t revision,const std::string& message);
    bool publishPreview(std::uint64_t revision,int index,const std::string& path,
                        std::uint64_t storageGeneration,
                        std::shared_ptr<SDL_Surface> surface);
    std::shared_ptr<SDL_Surface> decodePreview(const std::string& path,
                        const CacheStorageContext& storage)const;
    void refreshCacheTitle(std::uint64_t titleId,const CacheStorageContext& storage);
    void publishCacheSnapshot(const Job& job,SteamGridDbCache::TitleSnapshot snapshot,
                        const std::string& previewPath,
                        std::shared_ptr<SDL_Surface> surface);
    std::string previewPath(std::uint64_t titleId,std::uint64_t assetId,
                            std::uint64_t generation,std::uint64_t revision) const;

    mutable SDL_mutex* mutex_{nullptr};
    SDL_cond* condition_{nullptr};
    SDL_Thread* worker_{nullptr};
    bool stopWorker_{false},networkReady_{false};
    SDL_atomic_t stopRequested_{};
    std::uint64_t revision_{0};
    std::deque<Job> jobs_;
    ServiceSnapshot state_;
    CacheStorageContext activeStorage_{};
    std::uint64_t cacheMutationRevision_{0},cacheRequestRevision_{0};
    SteamGridDbCache cache_;
};

} // namespace desknx::steamgriddb
