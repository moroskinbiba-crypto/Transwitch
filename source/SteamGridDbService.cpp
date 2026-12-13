#include "SteamGridDbService.hpp"
#include "NetworkRuntime.hpp"
#include <desknx/BoundedJobQueue.hpp>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>
namespace desknx::steamgriddb {
namespace { constexpr std::size_t MaxQueuedJobs=8; }
SteamGridDbService::~SteamGridDbService(){shutdown();}
void SteamGridDbService::setCacheStorageContextProvider(
 CacheStorageContextProvider provider,void* context){
 if(worker_)return;
 storageContextProvider_=provider;
 storageContextProviderContext_=context;
}
bool SteamGridDbService::captureStorageContext(CacheStorageContext& storage)const{
 if(!storageContextProvider_||!storageContextProvider_(storage,storageContextProviderContext_))
  return false;
 return storage.valid();
}
bool SteamGridDbService::ensureWorker(){
 if(worker_)return true;
 if(!mutex_)mutex_=SDL_CreateMutex();
 if(!condition_)condition_=SDL_CreateCond();
 if(!mutex_||!condition_){if(condition_)SDL_DestroyCond(condition_);if(mutex_)SDL_DestroyMutex(mutex_);condition_=nullptr;mutex_=nullptr;return false;}
 SDL_AtomicSet(&stopRequested_,0);
 stopWorker_=false;
 worker_=SDL_CreateThread(&SteamGridDbService::workerEntry,"DeskNX SteamGridDB",this);
 if(!worker_){SDL_DestroyCond(condition_);SDL_DestroyMutex(mutex_);condition_=nullptr;mutex_=nullptr;return false;}
 return true;
}
int SDLCALL SteamGridDbService::workerEntry(void* p){return static_cast<SteamGridDbService*>(p)->workerLoop();}
bool SteamGridDbService::cancelNetwork(void* context){
 auto* request=static_cast<NetworkCancelContext*>(context);
 if(!request||!request->service)return true;
 auto* self=request->service;
 if(SDL_AtomicGet(&self->stopRequested_)!=0)return true;
 if(!self->mutex_)return true;
 SDL_LockMutex(self->mutex_);
 const bool stale=request->revision!=self->revision_;
 SDL_UnlockMutex(self->mutex_);
 if(stale)return true;
 return !request->storageContext.valid()||
     !request->storageContext.isCurrent(request->storageContext.expectedGeneration,
         request->storageContext.callbackContext);
}
bool SteamGridDbService::enqueue(Job job){
 if(!mutex_)return false;
 SDL_LockMutex(mutex_);
 if(stopWorker_){SDL_UnlockMutex(mutex_);return false;}
 // Rapid controller/touch movement should preview only the latest highlighted
 // image; stale queued preview requests add latency without user value.
 if(job.type==JobType::Preview) {
  for(auto it=jobs_.begin();it!=jobs_.end();) {
   if(it->type==JobType::Preview&&it->revision==job.revision)
    it=jobs_.erase(it);
   else ++it;
  }
 }
 const bool queued=desknx::jobs::enqueueWithMaintenancePriority(
     jobs_,std::move(job),MaxQueuedJobs,
     [](const Job& queuedJob){
      return queuedJob.type==JobType::Cleanup||queuedJob.type==JobType::CleanupPreview||
             queuedJob.type==JobType::ActivateCached||queuedJob.type==JobType::RestoreSystem;
     });
 if(queued)SDL_CondSignal(condition_);
 SDL_UnlockMutex(mutex_);
 return queued;
}
bool SteamGridDbService::search(std::uint64_t id,const std::string& title,
        const std::string& key,bool useSavedMapping){
 if(id==0||title.empty()||key.empty()||!ensureWorker())return false;
 Job job;job.type=JobType::Search;job.titleId=id;job.title=title;job.apiKey=key;
 if(!captureStorageContext(job.storageContext))return false;
 job.useSavedMapping=useSavedMapping;
 SDL_LockMutex(mutex_);
 // Applying is a two-phase cache commit. Do not let a new search supersede it
 // after the preview has been committed but before the full-resolution result.
 if(state_.status==ServiceStatus::Applying||state_.cacheMutationPending){SDL_UnlockMutex(mutex_);return false;}
 ++revision_;job.revision=revision_;
 state_=ServiceSnapshot{};state_.status=ServiceStatus::Searching;state_.message="Searching SteamGridDB...";
 state_.titleId=id;state_.title=title;state_.kind=ArtworkKind::Grid;state_.revision=revision_;
 jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),
     [](const Job& queued){return queued.type!=JobType::Cleanup&&queued.type!=JobType::CleanupPreview;}),jobs_.end());
 const auto requestRevision=job.revision;
 SDL_UnlockMutex(mutex_);
 if(!enqueue(std::move(job))){publishError(requestRevision,"SteamGridDB worker could not queue request");return false;}
 return true;
}
bool SteamGridDbService::loadAssets(std::uint64_t id,std::uint64_t gameId,const std::string& title,
 const std::string& gameName,ArtworkKind kind,const std::string& key){
 if(id==0||gameId==0||key.empty()||!ensureWorker())return false;
 Job job;job.type=JobType::Assets;job.titleId=id;job.gameId=gameId;job.title=title;job.gameName=gameName;job.kind=kind;job.apiKey=key;
 if(!captureStorageContext(job.storageContext))return false;
 SDL_LockMutex(mutex_);
 // Keep the active apply transaction stable until it finishes or the worker shuts down.
 if(state_.status==ServiceStatus::Applying||state_.cacheMutationPending){SDL_UnlockMutex(mutex_);return false;}
 ++revision_;job.revision=revision_;
 state_.status=ServiceStatus::LoadingAssets;state_.message=std::string("Loading ")+artworkKindName(kind)+" artwork...";
 state_.titleId=id;state_.gameId=gameId;state_.title=title;state_.gameName=gameName;state_.kind=kind;
 state_.games.clear();state_.assets.clear();state_.selectedAsset=0;state_.previewAsset=-1;state_.previewPath.clear();
 state_.previewApplied=false;state_.fullResolutionApplied=false;
 state_.previewRevision=0;state_.revision=revision_;
 jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),
     [](const Job& queued){return queued.type!=JobType::Cleanup&&queued.type!=JobType::CleanupPreview;}),jobs_.end());
 const auto requestRevision=job.revision;
 SDL_UnlockMutex(mutex_);
 if(!enqueue(std::move(job))){publishError(requestRevision,"SteamGridDB could not queue artwork request");return false;}return true;
}
bool SteamGridDbService::selectAsset(int index){
 if(!mutex_)return false;Job job;if(!captureStorageContext(job.storageContext))return false;SDL_LockMutex(mutex_);
 if(state_.status!=ServiceStatus::Browsing||index<0||index>=static_cast<int>(state_.assets.size())){
  SDL_UnlockMutex(mutex_);return false;}
 if(state_.selectedAsset==index&&state_.previewAsset==index){SDL_UnlockMutex(mutex_);return true;}
 ++revision_;
 jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),
     [](const Job& queued){return queued.type==JobType::Preview;}),jobs_.end());
 state_.selectedAsset=index;state_.message="Loading preview...";job.type=JobType::Preview;job.revision=revision_;
 state_.revision=revision_;
 job.titleId=state_.titleId;job.assetIndex=index;job.asset=state_.assets[static_cast<size_t>(index)];
 const auto requestRevision=job.revision;
 SDL_UnlockMutex(mutex_);
 if(enqueue(std::move(job)))return true;
 publishError(requestRevision,"SteamGridDB preview queue is busy");
 return false;
}
bool SteamGridDbService::pruneCache(std::uint64_t maximumBytes,
        const std::vector<std::uint64_t>& installedTitleIds) {
 if(!ensureWorker())return false;
 Job job;if(!captureStorageContext(job.storageContext))return false;
 job.type=JobType::Cleanup;
 job.maximumCacheBytes=maximumBytes;
 job.installedTitleIds=installedTitleIds;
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
bool SteamGridDbService::applySelected(){
 if(!mutex_)return false;Job job;if(!captureStorageContext(job.storageContext))return false;SDL_LockMutex(mutex_);
 if(state_.cacheMutationPending||state_.status!=ServiceStatus::Browsing||state_.selectedAsset<0||
    state_.selectedAsset>=static_cast<int>(state_.assets.size())){SDL_UnlockMutex(mutex_);return false;}
 job.type=JobType::Apply;job.titleId=state_.titleId;job.gameId=state_.gameId;
 job.kind=state_.kind;job.assetIndex=state_.selectedAsset;job.asset=state_.assets[static_cast<size_t>(state_.selectedAsset)];
 job.title=state_.title;job.gameName=state_.gameName;
 if(state_.previewAsset==state_.selectedAsset)job.previewPath=state_.previewPath;
 ++revision_;job.revision=revision_;
 jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),
     [](const Job& queued){return queued.type==JobType::Preview;}),jobs_.end());
 state_.previewApplied=false;state_.fullResolutionApplied=false;
 state_.status=ServiceStatus::Applying;
 state_.message=job.previewPath.empty()?"Downloading selected artwork...":"Applying preview, then loading full-resolution artwork...";state_.revision=revision_;
 const auto requestRevision=job.revision;
 SDL_UnlockMutex(mutex_);
 if(!enqueue(std::move(job))){publishError(requestRevision,"SteamGridDB apply queue is busy");return false;}
 return true;
}
void SteamGridDbService::cancelBrowsing(){
 if(!mutex_)return;
 SDL_LockMutex(mutex_);
 if(state_.status==ServiceStatus::Applying||state_.cacheMutationPending){
  SDL_UnlockMutex(mutex_);
  return;
 }
 ++revision_;
 jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),
     [](const Job& job){return job.type!=JobType::Cleanup&&job.type!=JobType::CleanupPreview&&
         job.type!=JobType::ActivateCached&&job.type!=JobType::RestoreSystem;}),jobs_.end());
 state_=ServiceSnapshot{};
 state_.revision=revision_;
 SDL_UnlockMutex(mutex_);
 if(condition_)SDL_CondBroadcast(condition_);
}
ServiceSnapshot SteamGridDbService::snapshot()const{
 if(!mutex_)return state_;SDL_LockMutex(mutex_);ServiceSnapshot s=state_;SDL_UnlockMutex(mutex_);return s;
}
std::string SteamGridDbService::previewPath(std::uint64_t titleId,std::uint64_t assetId,
 const CacheStorageContext& storage)const{
 return std::string(SteamGridDbCache::kCacheRoot)+"/.preview-"+
     std::to_string(titleId)+"-"+std::to_string(assetId)+"-g"+
     std::to_string(storage.expectedGeneration)+"-s"+
     std::to_string(storage.operationSequence)+".tmp";
}
void SteamGridDbService::publishError(std::uint64_t rev,const std::string& message){
 if(!mutex_)return;SDL_LockMutex(mutex_);if(rev==revision_){state_.status=ServiceStatus::Error;state_.message=message;++state_.revision;}SDL_UnlockMutex(mutex_);
}
void SteamGridDbService::publishCacheMutation(const Job& job,bool succeeded){
 if(!mutex_)return;
 SDL_LockMutex(mutex_);
 if(state_.cacheMutationPending&&
    state_.cacheMutationSequence==job.storageContext.operationSequence){
  state_.cacheMutationPending=false;
  state_.cacheMutationFinished=true;
  state_.cacheMutationSucceeded=succeeded;
  ++state_.revision;
 }
 SDL_UnlockMutex(mutex_);
}
bool SteamGridDbService::queueCacheMutation(std::uint64_t titleId,
 CacheMutationKind kind,ArtworkKind artworkKind){
 if(!titleId||!ensureWorker())return false;
 Job job;
 if(!captureStorageContext(job.storageContext))return false;
 job.type=kind==CacheMutationKind::Activate?JobType::ActivateCached:JobType::RestoreSystem;
 job.titleId=titleId;
 job.kind=artworkKind;
 SDL_LockMutex(mutex_);
 if(stopWorker_||state_.cacheMutationPending||state_.status==ServiceStatus::Applying){
  SDL_UnlockMutex(mutex_);return false;
 }
 state_.cacheMutationPending=true;
 state_.cacheMutationFinished=false;
 state_.cacheMutationSucceeded=false;
 state_.cacheMutationKind=kind;
 state_.cacheMutationSequence=job.storageContext.operationSequence;
 state_.message=kind==CacheMutationKind::Activate
     ?"Selecting cached artwork...":"Restoring system artwork...";
 SDL_UnlockMutex(mutex_);
 if(enqueue(std::move(job)))return true;
 SDL_LockMutex(mutex_);
 state_.cacheMutationPending=false;
 state_.cacheMutationFinished=true;
 state_.cacheMutationSucceeded=false;
 SDL_UnlockMutex(mutex_);
 return false;
}
bool SteamGridDbService::activateCachedArtwork(std::uint64_t titleId,ArtworkKind kind){
 return queueCacheMutation(titleId,CacheMutationKind::Activate,kind);
}
bool SteamGridDbService::restoreSystemArtwork(std::uint64_t titleId){
 return queueCacheMutation(titleId,CacheMutationKind::RestoreSystem,ArtworkKind::Grid);
}
void SteamGridDbService::publishPreview(std::uint64_t rev,int index,const std::string& path){
 if(!mutex_)return;SDL_LockMutex(mutex_);
 if(rev==revision_&&state_.selectedAsset==index&&index>=0&&index<static_cast<int>(state_.assets.size())){
  state_.previewPath=path;state_.previewAsset=index;state_.status=ServiceStatus::Browsing;
  state_.message="Choose artwork, then press A to apply";++state_.previewRevision;++state_.revision;
 }SDL_UnlockMutex(mutex_);
}
int SteamGridDbService::workerLoop(){
 SDL_SetThreadPriority(SDL_THREAD_PRIORITY_LOW);
 for(;;){
  Job j;SDL_LockMutex(mutex_);while(!stopWorker_&&jobs_.empty())SDL_CondWait(condition_,mutex_);
  if(stopWorker_){SDL_UnlockMutex(mutex_);break;}j=std::move(jobs_.front());jobs_.pop_front();SDL_UnlockMutex(mutex_);
  if(j.type==JobType::Cleanup) {
   (void)cache_.prune(j.maximumCacheBytes,j.installedTitleIds,j.storageContext);
   continue;
  }
  if(j.type==JobType::CleanupPreview) {
   if(j.removePreviewCallback&&!j.previewPath.empty())
    (void)j.removePreviewCallback(j.expectedStorageGeneration,
      j.previewPath.c_str(),j.removePreviewContext);
   continue;
  }
  if(j.type==JobType::ActivateCached) {
   publishCacheMutation(j,cache_.activateCachedArtwork(j.titleId,j.kind,j.storageContext));
   continue;
  }
  if(j.type==JobType::RestoreSystem) {
   publishCacheMutation(j,cache_.restoreSystemArtwork(j.titleId,j.storageContext));
   continue;
  }
  if(!networkReady_)networkReady_=desknx::network::acquire();
  if(!networkReady_){publishError(j.revision,"Network service unavailable; check Wi-Fi");continue;}
  NetworkCancelContext cancelContext{this,j.revision,j.storageContext};
  std::string error;
  if(j.type==JobType::Search){
   const std::uint64_t mapped=j.useSavedMapping?cache_.mappedGameId(j.titleId):0;
   if(mapped) {
    Job mappedJob=j;
    mappedJob.type=JobType::Assets;
    mappedJob.gameId=mapped;
    mappedJob.gameName=j.title;
    mappedJob.kind=ArtworkKind::Grid;
    mappedJob.mappedLookup=true;
    SDL_LockMutex(mutex_);
    if(j.revision==revision_) {
     state_.status=ServiceStatus::LoadingAssets;
     state_.gameId=mapped;
     state_.gameName=j.title;
     state_.message="Loading saved SteamGridDB game mapping...";
     jobs_.push_front(std::move(mappedJob));
     ++state_.revision;
    }
    SDL_UnlockMutex(mutex_);
    continue;
   }
   std::vector<GameResult> games;
   if(!searchGames(j.apiKey,j.title,games,error,&SteamGridDbService::cancelNetwork,&cancelContext)){publishError(j.revision,error);continue;}
   SDL_LockMutex(mutex_);
   if(j.revision==revision_){
    state_.games=std::move(games);
    state_.status=ServiceStatus::MatchesReady;
    state_.message=state_.games.empty()?"No SteamGridDB matches found":"Choose the matching SteamGridDB entry";
    ++state_.revision;
   }
   SDL_UnlockMutex(mutex_);
   continue;
  }
  if(j.type==JobType::Assets){
   std::vector<ArtworkAsset> assets;
   if(!fetchAssets(j.apiKey,j.gameId,j.kind,assets,error,&SteamGridDbService::cancelNetwork,&cancelContext)) {
    if(j.mappedLookup) {
     // Saved SGDB mappings can become stale; fall back to a fresh title search.
     std::vector<GameResult> games;
     std::string searchError;
     if(searchGames(j.apiKey,j.title,games,searchError,&SteamGridDbService::cancelNetwork,&cancelContext)) {
      SDL_LockMutex(mutex_);
      if(j.revision==revision_) {
       state_.games=std::move(games);
       state_.gameId=0;
       state_.gameName.clear();
       state_.status=ServiceStatus::MatchesReady;
       state_.message=state_.games.empty()?
          "Saved mapping expired; no title matches found":
          "Saved mapping expired; choose the correct SteamGridDB game";
       ++state_.revision;
      }
      SDL_UnlockMutex(mutex_);
     } else publishError(j.revision,searchError);
    } else publishError(j.revision,error);
    continue;
   }
   SDL_LockMutex(mutex_);bool current=j.revision==revision_;
   if(current){state_.gameId=j.gameId;state_.gameName=j.gameName;state_.kind=j.kind;state_.assets=std::move(assets);
    state_.selectedAsset=0;state_.previewAsset=-1;state_.previewPath.clear();state_.status=ServiceStatus::Browsing;
    state_.message=state_.assets.empty()?"No static PNG/JPEG artwork found for this type":"Artwork list loaded";++state_.revision;}
   bool has=current&&!state_.assets.empty();ArtworkAsset first;if(has)first=state_.assets.front();SDL_UnlockMutex(mutex_);
   if(current)cache_.saveGameMapping(j.titleId,j.gameId,j.gameName.empty()?j.title:j.gameName,j.storageContext);
   if(has&&cache_.ensureDirectories(j.storageContext)){
    const std::string path=previewPath(j.titleId,first.id,j.storageContext);
    if(downloadImage(first.thumb,path,error,&SteamGridDbService::cancelNetwork,&cancelContext)&&
       j.storageContext.isCurrent(j.storageContext.expectedGeneration,j.storageContext.callbackContext))
     publishPreview(j.revision,0,path);
    else{SDL_LockMutex(mutex_);if(j.revision==revision_){state_.message="Preview unavailable; full image can still be applied";++state_.revision;}SDL_UnlockMutex(mutex_);}}
   continue;
  }
  if(j.type==JobType::Preview){
   if(!cache_.ensureDirectories(j.storageContext)){publishError(j.revision,"SD storage generation is no longer available");continue;}
   const std::string path=previewPath(j.titleId,j.asset.id,j.storageContext);
   if(!downloadImage(j.asset.thumb,path,error,&SteamGridDbService::cancelNetwork,&cancelContext)||
      !j.storageContext.isCurrent(j.storageContext.expectedGeneration,j.storageContext.callbackContext)){
    (void)cache_.removeTemporaryFile(path,j.storageContext);
    publishError(j.revision,error.empty()?"SD storage changed during preview download":error);continue;
   }
   publishPreview(j.revision,j.assetIndex,path);continue;
  }
  if(j.type==JobType::Apply){
   if(!cache_.ensureDirectories(j.storageContext)){publishError(j.revision,"SD storage generation is no longer available");continue;}
   // If the picker has not finished its preview request yet, fetch the
   // thumbnail directly as the first stage. A failed thumbnail must never
   // prevent the full-resolution fallback from being attempted.
   if(j.previewPath.empty()&&!j.asset.thumb.empty()){
    const std::string candidatePreview=previewPath(j.titleId,j.asset.id,j.storageContext);
    std::string previewError;
    if(downloadImage(j.asset.thumb,candidatePreview,previewError,
       &SteamGridDbService::cancelNetwork,&cancelContext)&&
       j.storageContext.isCurrent(j.storageContext.expectedGeneration,j.storageContext.callbackContext)) {
     j.previewPath=candidatePreview;
    } else {
     (void)cache_.removeTemporaryFile(candidatePreview,j.storageContext);
    }
   }
   bool previewSaved=false;
   if(!j.previewPath.empty()){
    previewSaved=cache_.saveArtworkFromFile(j.titleId,
     static_cast<SteamGridDbCache::ArtworkKind>(j.kind),j.previewPath,
     j.gameId,j.asset.id,j.gameName,true,j.storageContext);
    if(previewSaved){
     SDL_LockMutex(mutex_);
     if(j.revision==revision_){
      state_.previewApplied=true;
      state_.message="Preview applied; downloading full-resolution artwork...";
      ++state_.revision;
     }
     SDL_UnlockMutex(mutex_);
    }
   }
   const std::string temp=std::string(SteamGridDbCache::kCacheRoot)+"/.download-"+
       std::to_string(j.titleId)+"-g"+std::to_string(j.storageContext.expectedGeneration)+
       "-s"+std::to_string(j.storageContext.operationSequence)+".tmp";
   if(!downloadImage(j.asset.url,temp,error,&SteamGridDbService::cancelNetwork,&cancelContext)){
    SDL_LockMutex(mutex_);
    if(j.revision==revision_){
     state_.status=previewSaved?ServiceStatus::Applied:ServiceStatus::Error;
     state_.fullResolutionApplied=false;
     state_.message=previewSaved?"Preview saved; full-resolution download failed":error;
     ++state_.revision;
    }
    SDL_UnlockMutex(mutex_);
    continue;
   }
   const bool saved=cache_.saveArtworkFromFile(j.titleId,
    static_cast<SteamGridDbCache::ArtworkKind>(j.kind),temp,
    j.gameId,j.asset.id,j.gameName,true,j.storageContext);
   (void)cache_.removeTemporaryFile(temp,j.storageContext);
   SDL_LockMutex(mutex_);
   if(j.revision==revision_){
    state_.status=saved||previewSaved?ServiceStatus::Applied:ServiceStatus::Error;
    state_.fullResolutionApplied=saved;
    state_.message=saved?"Full-resolution artwork saved":
     (previewSaved?"Preview saved; full-resolution artwork could not be committed":
      "Downloaded image could not be committed to cache");
    ++state_.revision;
   }
   SDL_UnlockMutex(mutex_);
  }
 }
 if(networkReady_){desknx::network::release();networkReady_=false;}return 0;
}
void SteamGridDbService::shutdown(){
 SDL_AtomicSet(&stopRequested_,1);
 std::vector<Job> pendingPreviewCleanup;
 if(mutex_){
  SDL_LockMutex(mutex_);
  stopWorker_=true;
  // Preserve only preview-cleanup jobs. They are executed after the worker
  // joins through their generation-aware owner callback; queued network work
  // is discarded during shutdown.
  for(auto& job:jobs_)
   if(job.type==JobType::CleanupPreview)
    pendingPreviewCleanup.push_back(std::move(job));
  jobs_.clear();
  SDL_CondBroadcast(condition_);
  SDL_UnlockMutex(mutex_);
 }
 if(worker_){SDL_WaitThread(worker_,nullptr);worker_=nullptr;}
 for(const auto& job:pendingPreviewCleanup)
  if(job.removePreviewCallback&&!job.previewPath.empty())
   (void)job.removePreviewCallback(job.expectedStorageGeneration,
       job.previewPath.c_str(),job.removePreviewContext);
 if(condition_){SDL_DestroyCond(condition_);condition_=nullptr;}
 if(mutex_){SDL_DestroyMutex(mutex_);mutex_=nullptr;}
 jobs_.clear();
 // Do not enumerate or delete arbitrary SD files here. A later maintenance
 // pass must own orphan cleanup and carry the active mount generation.
}
} // namespace desknx::steamgriddb
