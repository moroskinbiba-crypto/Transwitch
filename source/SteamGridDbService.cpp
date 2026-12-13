#include "SteamGridDbService.hpp"
#include "NetworkRuntime.hpp"
#include <desknx/BoundedJobQueue.hpp>
#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>

namespace desknx::steamgriddb {
namespace { constexpr std::size_t MaxQueuedJobs=8; }

SteamGridDbService::~SteamGridDbService(){shutdown();}

bool SteamGridDbService::ensureWorker() {
    if(worker_)return true;
    if(!mutex_)mutex_=SDL_CreateMutex();
    if(!condition_)condition_=SDL_CreateCond();
    if(!mutex_||!condition_) {
        if(condition_)SDL_DestroyCond(condition_);
        if(mutex_)SDL_DestroyMutex(mutex_);
        condition_=nullptr;
        mutex_=nullptr;
        return false;
    }
    SDL_AtomicSet(&stopRequested_,0);
    stopWorker_=false;
    worker_=SDL_CreateThread(&SteamGridDbService::workerEntry,"DeskNX SteamGridDB",this);
    if(!worker_) {
        SDL_DestroyCond(condition_);
        SDL_DestroyMutex(mutex_);
        condition_=nullptr;
        mutex_=nullptr;
        return false;
    }
    return true;
}

int SDLCALL SteamGridDbService::workerEntry(void* context) {
    return static_cast<SteamGridDbService*>(context)->workerLoop();
}

bool SteamGridDbService::cancelNetwork(void* context) {
    auto* request=static_cast<NetworkCancelContext*>(context);
    if(!request||!request->service)return true;
    auto* self=request->service;
    if(SDL_AtomicGet(&self->stopRequested_)!=0)return true;
    if(!request->storage.current())return true;
    if(!self->mutex_)return false;
    SDL_LockMutex(self->mutex_);
    const bool stale=request->revision!=self->revision_;
    SDL_UnlockMutex(self->mutex_);
    return stale;
}

bool SteamGridDbService::enqueue(Job job) {
    if(!mutex_)return false;
    SDL_LockMutex(mutex_);
    if(stopWorker_) {
        SDL_UnlockMutex(mutex_);
        return false;
    }
    if(job.type==JobType::Preview) {
        for(auto it=jobs_.begin();it!=jobs_.end();) {
            if(it->type==JobType::Preview&&it->revision==job.revision)
                it=jobs_.erase(it);
            else ++it;
        }
    }
    const bool queued=desknx::jobs::enqueueWithMaintenancePriority(
        jobs_,std::move(job),MaxQueuedJobs,
        [](const Job& queuedJob) {
            return queuedJob.type==JobType::Cleanup||
                   queuedJob.type==JobType::CleanupPreview||
                   queuedJob.type==JobType::ActivateCached||
                   queuedJob.type==JobType::RestoreSystem;
        });
    if(queued)SDL_CondSignal(condition_);
    SDL_UnlockMutex(mutex_);
    return queued;
}

bool SteamGridDbService::search(std::uint64_t id,const std::string& title,
    const std::string& key,const CacheStorageContext& storage,bool useSavedMapping) {
    if(id==0||title.empty()||key.empty()||!storage.valid()||
       !storage.current()||!ensureWorker())return false;
    Job job;
    job.type=JobType::Search;
    job.titleId=id;
    job.title=title;
    job.apiKey=key;
    job.useSavedMapping=useSavedMapping;
    job.storage=storage;
    SDL_LockMutex(mutex_);
    if(state_.status==ServiceStatus::Applying) {
        SDL_UnlockMutex(mutex_);
        return false;
    }
    ++revision_;
    job.revision=revision_;
    activeStorage_=storage;
    state_=ServiceSnapshot{};
    state_.status=ServiceStatus::Searching;
    state_.message="Searching SteamGridDB...";
    state_.titleId=id;
    state_.title=title;
    state_.kind=ArtworkKind::Grid;
    state_.revision=revision_;
    jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),
        [](const Job& queued) {
            return queued.type!=JobType::Cleanup&&queued.type!=JobType::CleanupPreview;
        }),jobs_.end());
    const auto requestRevision=job.revision;
    SDL_UnlockMutex(mutex_);
    if(!enqueue(std::move(job))) {
        publishError(requestRevision,"SteamGridDB worker could not queue request");
        return false;
    }
    return true;
}

bool SteamGridDbService::loadAssets(std::uint64_t id,std::uint64_t gameId,
    const std::string& title,const std::string& gameName,ArtworkKind kind,
    const std::string& key,const CacheStorageContext& storage) {
    if(id==0||gameId==0||key.empty()||!storage.valid()||
       !storage.current()||!ensureWorker())return false;
    Job job;
    job.type=JobType::Assets;
    job.titleId=id;
    job.gameId=gameId;
    job.title=title;
    job.gameName=gameName;
    job.kind=kind;
    job.apiKey=key;
    job.storage=storage;
    SDL_LockMutex(mutex_);
    if(state_.status==ServiceStatus::Applying) {
        SDL_UnlockMutex(mutex_);
        return false;
    }
    ++revision_;
    job.revision=revision_;
    activeStorage_=storage;
    state_.status=ServiceStatus::LoadingAssets;
    state_.message=std::string("Loading ")+artworkKindName(kind)+" artwork...";
    state_.titleId=id;
    state_.gameId=gameId;
    state_.title=title;
    state_.gameName=gameName;
    state_.kind=kind;
    state_.games.clear();
    state_.assets.clear();
    state_.selectedAsset=0;
    state_.previewAsset=-1;
    state_.previewPath.clear();
    state_.previewApplied=false;
    state_.fullResolutionApplied=false;
    state_.cacheMutationPending=false;
    state_.previewRevision=0;
    state_.revision=revision_;
    jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),
        [](const Job& queued) {
            return queued.type!=JobType::Cleanup&&queued.type!=JobType::CleanupPreview;
        }),jobs_.end());
    const auto requestRevision=job.revision;
    SDL_UnlockMutex(mutex_);
    if(!enqueue(std::move(job))) {
        publishError(requestRevision,"SteamGridDB could not queue artwork request");
        return false;
    }
    return true;
}

bool SteamGridDbService::selectAsset(int index) {
    if(!mutex_)return false;
    Job job;
    SDL_LockMutex(mutex_);
    if(state_.status!=ServiceStatus::Browsing||index<0||
       index>=static_cast<int>(state_.assets.size())||!activeStorage_.current()) {
        SDL_UnlockMutex(mutex_);
        return false;
    }
    if(state_.selectedAsset==index&&state_.previewAsset==index) {
        SDL_UnlockMutex(mutex_);
        return true;
    }
    ++revision_;
    jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),
        [](const Job& queued){return queued.type==JobType::Preview;}),jobs_.end());
    state_.selectedAsset=index;
    state_.message="Loading preview...";
    job.type=JobType::Preview;
    job.revision=revision_;
    job.storage=activeStorage_;
    state_.revision=revision_;
    job.titleId=state_.titleId;
    job.assetIndex=index;
    job.asset=state_.assets[static_cast<std::size_t>(index)];
    const auto requestRevision=job.revision;
    SDL_UnlockMutex(mutex_);
    if(enqueue(std::move(job)))return true;
    publishError(requestRevision,"SteamGridDB preview queue is busy");
    return false;
}

bool SteamGridDbService::pruneCache(std::uint64_t maximumBytes,
    const std::vector<std::uint64_t>& installedTitleIds,
    const CacheStorageContext& storage) {
    if(!storage.valid()||!storage.current()||!ensureWorker())return false;
    Job job;
    job.type=JobType::Cleanup;
    job.maximumCacheBytes=maximumBytes;
    job.installedTitleIds=installedTitleIds;
    job.storage=storage;
    return enqueue(std::move(job));
}

bool SteamGridDbService::activateCachedArtwork(std::uint64_t titleId,
    ArtworkKind kind,const CacheStorageContext& storage) {
    if(!titleId||!storage.valid()||!storage.current()||!ensureWorker())return false;
    Job job;
    job.type=JobType::ActivateCached;
    job.titleId=titleId;
    job.kind=kind;
    job.storage=storage;
    SDL_LockMutex(mutex_);
    if(state_.cacheMutationPending||state_.status==ServiceStatus::Applying) {
        SDL_UnlockMutex(mutex_);
        return false;
    }
    ++revision_;
    job.revision=revision_;
    activeStorage_=storage;
    state_.cacheMutationPending=true;
    state_.cacheMutationSucceeded=false;
    state_.message="Updating cached artwork...";
    state_.revision=revision_;
    jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),
        [](const Job& queued) {
            return queued.type!=JobType::Cleanup&&queued.type!=JobType::CleanupPreview;
        }),jobs_.end());
    SDL_UnlockMutex(mutex_);
    return enqueue(std::move(job));
}

bool SteamGridDbService::restoreSystemArtwork(std::uint64_t titleId,
    const CacheStorageContext& storage) {
    if(!titleId||!storage.valid()||!storage.current()||!ensureWorker())return false;
    Job job;
    job.type=JobType::RestoreSystem;
    job.titleId=titleId;
    job.storage=storage;
    SDL_LockMutex(mutex_);
    if(state_.cacheMutationPending||state_.status==ServiceStatus::Applying) {
        SDL_UnlockMutex(mutex_);
        return false;
    }
    ++revision_;
    job.revision=revision_;
    activeStorage_=storage;
    state_.cacheMutationPending=true;
    state_.cacheMutationSucceeded=false;
    state_.message="Restoring the system artwork...";
    state_.revision=revision_;
    jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),
        [](const Job& queued) {
            return queued.type!=JobType::Cleanup&&queued.type!=JobType::CleanupPreview;
        }),jobs_.end());
    SDL_UnlockMutex(mutex_);
    return enqueue(std::move(job));
}

bool SteamGridDbService::removePreviewFile(const std::string& path,
    std::uint64_t expectedGeneration,RemovePreviewCallback callback,void* context) {
    if(path.empty()||path.size()>512||!callback||!ensureWorker())return false;
    const std::string prefix=std::string(SteamGridDbCache::kCacheRoot)+"/.preview-";
    if(path.compare(0,prefix.size(),prefix)!=0||
       path.find('/',prefix.size())!=std::string::npos||
       path.find("..")!=std::string::npos||
       path.size()<prefix.size()+5||path.compare(path.size()-4,4,".tmp")!=0)
        return false;
    Job job;
    job.type=JobType::CleanupPreview;
    job.previewPath=path;
    job.expectedStorageGeneration=expectedGeneration;
    job.removePreviewCallback=callback;
    job.removePreviewContext=context;
    return enqueue(std::move(job));
}

bool SteamGridDbService::applySelected() {
    if(!mutex_)return false;
    Job job;
    SDL_LockMutex(mutex_);
    if(state_.status!=ServiceStatus::Browsing||state_.selectedAsset<0||
       state_.selectedAsset>=static_cast<int>(state_.assets.size())||
       !activeStorage_.current()) {
        SDL_UnlockMutex(mutex_);
        return false;
    }
    job.type=JobType::Apply;
    job.titleId=state_.titleId;
    job.gameId=state_.gameId;
    job.kind=state_.kind;
    job.assetIndex=state_.selectedAsset;
    job.asset=state_.assets[static_cast<std::size_t>(state_.selectedAsset)];
    job.title=state_.title;
    job.gameName=state_.gameName;
    job.storage=activeStorage_;
    if(state_.previewAsset==state_.selectedAsset)job.previewPath=state_.previewPath;
    ++revision_;
    job.revision=revision_;
    jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),
        [](const Job& queued){return queued.type==JobType::Preview;}),jobs_.end());
    state_.previewApplied=false;
    state_.fullResolutionApplied=false;
    state_.status=ServiceStatus::Applying;
    state_.message=job.previewPath.empty()
        ?"Downloading selected artwork..."
        :"Applying preview, then loading full-resolution artwork...";
    state_.revision=revision_;
    const auto requestRevision=job.revision;
    SDL_UnlockMutex(mutex_);
    if(!enqueue(std::move(job))) {
        publishError(requestRevision,"SteamGridDB apply queue is busy");
        return false;
    }
    return true;
}

void SteamGridDbService::cancelBrowsing() {
    if(!mutex_)return;
    SDL_LockMutex(mutex_);
    if(state_.status==ServiceStatus::Applying||state_.cacheMutationPending) {
        SDL_UnlockMutex(mutex_);
        return;
    }
    ++revision_;
    jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),
        [](const Job& job) {
            return job.type!=JobType::Cleanup&&job.type!=JobType::CleanupPreview;
        }),jobs_.end());
    state_=ServiceSnapshot{};
    state_.revision=revision_;
    activeStorage_=CacheStorageContext{};
    SDL_UnlockMutex(mutex_);
    if(condition_)SDL_CondBroadcast(condition_);
}

ServiceSnapshot SteamGridDbService::snapshot()const {
    if(!mutex_)return state_;
    SDL_LockMutex(mutex_);
    ServiceSnapshot snapshot=state_;
    SDL_UnlockMutex(mutex_);
    return snapshot;
}

std::string SteamGridDbService::previewPath(std::uint64_t titleId,
    std::uint64_t assetId,std::uint64_t generation,std::uint64_t revision)const {
    return std::string(SteamGridDbCache::kCacheRoot)+"/.preview-"+
        std::to_string(generation)+"-"+std::to_string(revision)+"-"+
        std::to_string(titleId)+"-"+std::to_string(assetId)+".tmp";
}

void SteamGridDbService::publishError(std::uint64_t revision,const std::string& message) {
    if(!mutex_)return;
    SDL_LockMutex(mutex_);
    if(revision==revision_) {
        state_.status=ServiceStatus::Error;
        state_.message=message;
        ++state_.revision;
    }
    SDL_UnlockMutex(mutex_);
}

void SteamGridDbService::publishPreview(std::uint64_t revision,int index,
    const std::string& path) {
    if(!mutex_)return;
    SDL_LockMutex(mutex_);
    if(revision==revision_&&state_.selectedAsset==index&&index>=0&&
       index<static_cast<int>(state_.assets.size())) {
        state_.previewPath=path;
        state_.previewAsset=index;
        state_.status=ServiceStatus::Browsing;
        state_.message="Choose artwork, then press A to apply";
        ++state_.previewRevision;
        ++state_.revision;
    }
    SDL_UnlockMutex(mutex_);
}

int SteamGridDbService::workerLoop() {
    SDL_SetThreadPriority(SDL_THREAD_PRIORITY_LOW);
    for(;;) {
        Job job;
        SDL_LockMutex(mutex_);
        while(!stopWorker_&&jobs_.empty())SDL_CondWait(condition_,mutex_);
        if(stopWorker_) {
            SDL_UnlockMutex(mutex_);
            break;
        }
        job=std::move(jobs_.front());
        jobs_.pop_front();
        SDL_UnlockMutex(mutex_);

        if(job.type==JobType::Cleanup) {
            if(job.storage.current())
                (void)cache_.prune(job.maximumCacheBytes,job.installedTitleIds,job.storage);
            continue;
        }
        if(job.type==JobType::CleanupPreview) {
            if(job.removePreviewCallback&&!job.previewPath.empty())
                (void)job.removePreviewCallback(job.expectedStorageGeneration,
                    job.previewPath.c_str(),job.removePreviewContext);
            continue;
        }
        if(job.type==JobType::ActivateCached||job.type==JobType::RestoreSystem) {
            bool succeeded=false;
            if(job.storage.current()) {
                succeeded=job.type==JobType::ActivateCached
                    ?cache_.activateCachedArtwork(job.titleId,job.kind,job.storage)
                    :cache_.restoreSystemArtwork(job.titleId,job.storage);
            }
            SDL_LockMutex(mutex_);
            if(job.revision==revision_) {
                state_.cacheMutationPending=false;
                state_.cacheMutationSucceeded=succeeded;
                ++state_.cacheMutationRevision;
                state_.message=succeeded
                    ?(job.type==JobType::ActivateCached
                        ?"Cached artwork selected":"System artwork restored")
                    :"Artwork cache operation failed or SD generation changed";
                ++state_.revision;
            }
            SDL_UnlockMutex(mutex_);
            continue;
        }
        if(!job.storage.current()) {
            publishError(job.revision,"SD storage changed; SteamGridDB operation cancelled");
            continue;
        }
        if(!networkReady_)networkReady_=desknx::network::acquire();
        if(!networkReady_) {
            publishError(job.revision,"Network service unavailable; check Wi-Fi");
            continue;
        }
        NetworkCancelContext cancelContext{this,job.revision,job.storage};
        std::string error;

        if(job.type==JobType::Search) {
            const std::uint64_t mapped=job.useSavedMapping
                ?cache_.mappedGameId(job.titleId):0;
            if(!job.storage.current()) {
                publishError(job.revision,"SD storage changed; SteamGridDB operation cancelled");
                continue;
            }
            if(mapped) {
                Job mappedJob=job;
                mappedJob.type=JobType::Assets;
                mappedJob.gameId=mapped;
                mappedJob.gameName=job.title;
                mappedJob.kind=ArtworkKind::Grid;
                mappedJob.mappedLookup=true;
                SDL_LockMutex(mutex_);
                if(job.revision==revision_) {
                    state_.status=ServiceStatus::LoadingAssets;
                    state_.gameId=mapped;
                    state_.gameName=job.title;
                    state_.message="Loading saved SteamGridDB game mapping...";
                    jobs_.push_front(std::move(mappedJob));
                    ++state_.revision;
                }
                SDL_UnlockMutex(mutex_);
                continue;
            }
            std::vector<GameResult> games;
            if(!searchGames(job.apiKey,job.title,games,error,
                &SteamGridDbService::cancelNetwork,&cancelContext)) {
                publishError(job.revision,error);
                continue;
            }
            SDL_LockMutex(mutex_);
            if(job.revision==revision_) {
                state_.games=std::move(games);
                state_.status=ServiceStatus::MatchesReady;
                state_.message=state_.games.empty()
                    ?"No SteamGridDB matches found"
                    :"Choose the matching SteamGridDB entry";
                ++state_.revision;
            }
            SDL_UnlockMutex(mutex_);
            continue;
        }

        if(job.type==JobType::Assets) {
            std::vector<ArtworkAsset> assets;
            if(!fetchAssets(job.apiKey,job.gameId,job.kind,assets,error,
                &SteamGridDbService::cancelNetwork,&cancelContext)) {
                if(job.mappedLookup&&job.storage.current()) {
                    std::vector<GameResult> games;
                    std::string searchError;
                    if(searchGames(job.apiKey,job.title,games,searchError,
                        &SteamGridDbService::cancelNetwork,&cancelContext)) {
                        SDL_LockMutex(mutex_);
                        if(job.revision==revision_) {
                            state_.games=std::move(games);
                            state_.gameId=0;
                            state_.gameName.clear();
                            state_.status=ServiceStatus::MatchesReady;
                            state_.message=state_.games.empty()
                                ?"Saved mapping expired; no title matches found"
                                :"Saved mapping expired; choose the correct SteamGridDB game";
                            ++state_.revision;
                        }
                        SDL_UnlockMutex(mutex_);
                    } else publishError(job.revision,searchError);
                } else publishError(job.revision,error);
                continue;
            }
            SDL_LockMutex(mutex_);
            const bool current=job.revision==revision_&&job.storage.current();
            if(current) {
                state_.gameId=job.gameId;
                state_.gameName=job.gameName;
                state_.kind=job.kind;
                state_.assets=std::move(assets);
                state_.selectedAsset=0;
                state_.previewAsset=-1;
                state_.previewPath.clear();
                state_.status=ServiceStatus::Browsing;
                state_.message=state_.assets.empty()
                    ?"No static PNG/JPEG artwork found for this type"
                    :"Artwork list loaded";
                ++state_.revision;
            }
            const bool has=current&&!state_.assets.empty();
            ArtworkAsset first;
            if(has)first=state_.assets.front();
            SDL_UnlockMutex(mutex_);
            if(!current)continue;

            (void)cache_.saveGameMapping(job.titleId,job.gameId,
                job.gameName.empty()?job.title:job.gameName,job.storage);
            if(has&&cache_.ensureDirectories(job.storage)) {
                const std::string path=previewPath(job.titleId,first.id,
                    job.storage.generation,job.revision);
                if(downloadImage(first.thumb,path,error,
                    &SteamGridDbService::cancelNetwork,&cancelContext)) {
                    publishPreview(job.revision,0,path);
                } else {
                    if(job.storage.current())
                        (void)job.storage.removeFile(job.storage.generation,path.c_str(),
                                                     job.storage.context);
                    SDL_LockMutex(mutex_);
                    if(job.revision==revision_) {
                        state_.message="Preview unavailable; full image can still be applied";
                        ++state_.revision;
                    }
                    SDL_UnlockMutex(mutex_);
                }
            }
            continue;
        }

        if(job.type==JobType::Preview) {
            if(!cache_.ensureDirectories(job.storage)) {
                publishError(job.revision,"SD storage is unavailable");
                continue;
            }
            const std::string path=previewPath(job.titleId,job.asset.id,
                job.storage.generation,job.revision);
            if(!downloadImage(job.asset.thumb,path,error,
                &SteamGridDbService::cancelNetwork,&cancelContext)) {
                if(job.storage.current())
                    (void)job.storage.removeFile(job.storage.generation,path.c_str(),
                                                 job.storage.context);
                publishError(job.revision,error);
                continue;
            }
            publishPreview(job.revision,job.assetIndex,path);
            continue;
        }

        if(job.type==JobType::Apply) {
            if(!cache_.ensureDirectories(job.storage)) {
                publishError(job.revision,"SD storage is unavailable");
                continue;
            }
            if(job.previewPath.empty()&&!job.asset.thumb.empty()) {
                const std::string candidate=previewPath(job.titleId,job.asset.id,
                    job.storage.generation,job.revision);
                std::string previewError;
                if(downloadImage(job.asset.thumb,candidate,previewError,
                    &SteamGridDbService::cancelNetwork,&cancelContext)) {
                    job.previewPath=candidate;
                } else if(job.storage.current()) {
                    (void)job.storage.removeFile(job.storage.generation,candidate.c_str(),
                                                 job.storage.context);
                }
            }

            bool previewSaved=false;
            if(!job.previewPath.empty()&&job.storage.current()) {
                previewSaved=cache_.saveArtworkFromFile(job.titleId,job.kind,
                    job.previewPath,job.gameId,job.asset.id,job.gameName,
                    job.storage,true);
                if(previewSaved) {
                    SDL_LockMutex(mutex_);
                    if(job.revision==revision_) {
                        state_.previewApplied=true;
                        state_.message="Preview applied; downloading full-resolution artwork...";
                        ++state_.revision;
                    }
                    SDL_UnlockMutex(mutex_);
                }
            }

            const std::string download=std::string(SteamGridDbCache::kCacheRoot)+
                "/.download-g"+std::to_string(job.storage.generation)+
                "-r"+std::to_string(job.revision)+".tmp";
            if(!downloadImage(job.asset.url,download,error,
                &SteamGridDbService::cancelNetwork,&cancelContext)) {
                if(job.storage.current())
                    (void)job.storage.removeFile(job.storage.generation,download.c_str(),
                                                 job.storage.context);
                SDL_LockMutex(mutex_);
                if(job.revision==revision_) {
                    state_.status=previewSaved?ServiceStatus::Applied:ServiceStatus::Error;
                    state_.fullResolutionApplied=false;
                    state_.message=previewSaved
                        ?"Preview saved; full-resolution download failed":error;
                    ++state_.revision;
                }
                SDL_UnlockMutex(mutex_);
                continue;
            }

            const bool saved=cache_.saveArtworkFromFile(job.titleId,job.kind,download,
                job.gameId,job.asset.id,job.gameName,job.storage,true);
            if(job.storage.current())
                (void)job.storage.removeFile(job.storage.generation,download.c_str(),
                                             job.storage.context);
            SDL_LockMutex(mutex_);
            if(job.revision==revision_) {
                state_.status=saved||previewSaved?ServiceStatus::Applied:ServiceStatus::Error;
                state_.fullResolutionApplied=saved;
                state_.message=saved
                    ?"Full-resolution artwork saved"
                    :(previewSaved
                        ?"Preview saved; full-resolution artwork could not be committed"
                        :"Downloaded image could not be committed to cache");
                ++state_.revision;
            }
            SDL_UnlockMutex(mutex_);
        }
    }
    if(networkReady_) {
        desknx::network::release();
        networkReady_=false;
    }
    return 0;
}

void SteamGridDbService::shutdown() {
    SDL_AtomicSet(&stopRequested_,1);
    std::vector<Job> pendingPreviewCleanup;
    if(mutex_) {
        SDL_LockMutex(mutex_);
        stopWorker_=true;
        for(auto& job:jobs_)
            if(job.type==JobType::CleanupPreview)
                pendingPreviewCleanup.push_back(std::move(job));
        jobs_.clear();
        SDL_CondBroadcast(condition_);
        SDL_UnlockMutex(mutex_);
    }
    if(worker_) {
        SDL_WaitThread(worker_,nullptr);
        worker_=nullptr;
    }
    for(const auto& job:pendingPreviewCleanup) {
        if(job.removePreviewCallback&&!job.previewPath.empty())
            (void)job.removePreviewCallback(job.expectedStorageGeneration,
                job.previewPath.c_str(),job.removePreviewContext);
    }
    if(condition_){SDL_DestroyCond(condition_);condition_=nullptr;}
    if(mutex_){SDL_DestroyMutex(mutex_);mutex_=nullptr;}
    jobs_.clear();
    activeStorage_=CacheStorageContext{};
    // Never enumerate or delete arbitrary SD files here. A later maintenance
    // pass owns orphan cleanup and carries the active mount generation.
}

} // namespace desknx::steamgriddb
