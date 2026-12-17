#include "SteamGridDbService.hpp"
#include "NetworkRuntime.hpp"
#include <SDL2/SDL_image.h>
#include <desknx/BoundedJobQueue.hpp>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>
namespace desknx::steamgriddb {
namespace {
constexpr std::size_t MaxQueuedJobs=8;
bool removeSteamGridDbTemporary(const std::string& path,
    const CacheStorageContext& storage) {
 const std::string prefix=std::string(SteamGridDbCache::kCacheRoot)+"/.";
 if(path.compare(0,prefix.size(),prefix)!=0||
    path.find('/',prefix.size())!=std::string::npos||
    path.find("..")!=std::string::npos||path.size()>512||
    path.size()<prefix.size()+5||path.compare(path.size()-4,4,".tmp")!=0||
    !storage.current())return false;
 return storage.removeFile(storage.generation,path.c_str(),storage.context);
}
}
SteamGridDbService::~SteamGridDbService(){shutdown();}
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
 if(!request->storage.current())return true;
 if(!self->mutex_)return true;
 SDL_LockMutex(self->mutex_);
 const bool stale=request->revision!=self->revision_;
 SDL_UnlockMutex(self->mutex_);
 return stale;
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
             queuedJob.type==JobType::ActivateCached||queuedJob.type==JobType::RestoreSystem||
              queuedJob.type==JobType::InspectCache;
     });
 if(queued)SDL_CondSignal(condition_);
 SDL_UnlockMutex(mutex_);
 return queued;
}
bool SteamGridDbService::search(std::uint64_t id,const std::string& title,
        const std::string& key,const CacheStorageContext& storage,bool useSavedMapping){
 if(id==0||title.empty()||key.empty()||!ensureWorker()||!storage.valid()||!storage.current())return false;
 Job job;job.type=JobType::Search;job.titleId=id;job.title=title;job.apiKey=key;job.storage=storage;
 job.useSavedMapping=useSavedMapping;
 SDL_LockMutex(mutex_);
 // Applying is a two-phase cache commit. Do not let a new search supersede it
 // after the preview has been committed but before the full-resolution result.
 if(state_.status==ServiceStatus::Applying||state_.cacheMutationPending){SDL_UnlockMutex(mutex_);return false;}
 ++revision_;job.revision=revision_;
 state_=ServiceSnapshot{};state_.status=ServiceStatus::Searching;state_.message="Searching SteamGridDB...";
 state_.titleId=id;state_.title=title;state_.kind=ArtworkKind::Grid;state_.revision=revision_;
 activeStorage_=storage;
 jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),
     [](const Job& queued){return queued.type!=JobType::Cleanup&&queued.type!=JobType::CleanupPreview&&
         queued.type!=JobType::ActivateCached&&queued.type!=JobType::RestoreSystem&&
          queued.type!=JobType::InspectCache;}),jobs_.end());
 const auto requestRevision=job.revision;
 SDL_UnlockMutex(mutex_);
 if(!enqueue(std::move(job))){publishError(requestRevision,"SteamGridDB worker could not queue request");return false;}
 return true;
}
bool SteamGridDbService::loadAssets(std::uint64_t id,std::uint64_t gameId,const std::string& title,
 const std::string& gameName,ArtworkKind kind,const std::string& key,const CacheStorageContext& storage){
 if(id==0||gameId==0||key.empty()||!ensureWorker()||!storage.valid()||!storage.current())return false;
 Job job;job.type=JobType::Assets;job.titleId=id;job.gameId=gameId;job.title=title;job.gameName=gameName;job.kind=kind;job.apiKey=key;job.storage=storage;
 SDL_LockMutex(mutex_);
 // Keep the active apply transaction stable until it finishes or the worker shuts down.
 if(state_.status==ServiceStatus::Applying||state_.cacheMutationPending){SDL_UnlockMutex(mutex_);return false;}
 ++revision_;job.revision=revision_;
 state_.status=ServiceStatus::LoadingAssets;state_.message=std::string("Loading ")+artworkKindName(kind)+" artwork...";
 state_.titleId=id;state_.gameId=gameId;state_.title=title;state_.gameName=gameName;state_.kind=kind;
 state_.games.clear();state_.assets.clear();state_.selectedAsset=0;state_.previewAsset=-1;
  state_.previewPath.clear();state_.previewSurface.reset();state_.previewStorageGeneration=0;
 state_.previewApplied=false;state_.fullResolutionApplied=false;
 state_.previewRevision=0;state_.revision=revision_;activeStorage_=storage;
 jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),
     [](const Job& queued){return queued.type!=JobType::Cleanup&&queued.type!=JobType::CleanupPreview&&
          queued.type!=JobType::InspectCache;}),jobs_.end());
 const auto requestRevision=job.revision;
 SDL_UnlockMutex(mutex_);
 if(!enqueue(std::move(job))){publishError(requestRevision,"SteamGridDB could not queue artwork request");return false;}return true;
}
bool SteamGridDbService::inspectCache(std::uint64_t titleId,
    const CacheStorageContext& storage,bool useSelectedKind,ArtworkKind kind) {
 if(!titleId||!storage.valid()||!storage.current()||!ensureWorker())return false;
 Job job;job.type=JobType::InspectCache;job.titleId=titleId;
 job.storage=storage;job.useSelectedPreviewKind=useSelectedKind;job.kind=kind;
 SDL_LockMutex(mutex_);
 if(stopWorker_||state_.status==ServiceStatus::Applying||state_.cacheMutationPending) {
  SDL_UnlockMutex(mutex_);return false;
 }
 job.cacheRequestRevision=++cacheRequestRevision_;
 state_.titleId=titleId;
 state_.cacheSnapshotPending=true;
 state_.cacheSnapshotReady=false;
 state_.cacheSnapshotRevision=job.cacheRequestRevision;
 state_.cacheTitle=SteamGridDbCache::TitleSnapshot{};
 state_.cachePreviewSurface.reset();
 state_.cachePreviewPath.clear();
 state_.cachePreviewStorageGeneration=0;
 SDL_UnlockMutex(mutex_);
 if(enqueue(std::move(job)))return true;
 SDL_LockMutex(mutex_);
 state_.cacheSnapshotPending=false;
 state_.cacheSnapshotReady=false;
 SDL_UnlockMutex(mutex_);
 return false;
}
bool SteamGridDbService::selectAsset(int index){
 if(!mutex_)return false;Job job;SDL_LockMutex(mutex_);
 if(state_.status!=ServiceStatus::Browsing||state_.cacheMutationPending||!activeStorage_.current()||
    index<0||index>=static_cast<int>(state_.assets.size())){
  SDL_UnlockMutex(mutex_);return false;}
 if(state_.selectedAsset==index&&state_.previewAsset==index){SDL_UnlockMutex(mutex_);return true;}
 ++revision_;
 jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),
     [](const Job& queued){return queued.type==JobType::Preview;}),jobs_.end());
 state_.selectedAsset=index;state_.previewAsset=-1;state_.previewPath.clear();
  state_.previewSurface.reset();state_.previewStorageGeneration=0;
  state_.status=ServiceStatus::PreviewLoading;state_.message="Loading preview...";
  job.type=JobType::Preview;job.revision=revision_;
 state_.revision=revision_;
 job.titleId=state_.titleId;job.assetIndex=index;job.asset=state_.assets[static_cast<size_t>(index)];job.storage=activeStorage_;
 const auto requestRevision=job.revision;
 SDL_UnlockMutex(mutex_);
 if(enqueue(std::move(job)))return true;
 publishError(requestRevision,"SteamGridDB preview queue is busy");
 return false;
}
bool SteamGridDbService::pruneCache(std::uint64_t maximumBytes,
        const std::vector<std::uint64_t>& installedTitleIds,const CacheStorageContext& storage) {
 if(!ensureWorker()||!storage.valid()||!storage.current())return false;
 Job job;job.storage=storage;
 job.type=JobType::Cleanup;
 job.maximumCacheBytes=maximumBytes;
 job.installedTitleIds=installedTitleIds;
 return enqueue(std::move(job));
}
bool SteamGridDbService::removePreviewFile(const std::string& path,
    std::uint64_t expectedGeneration,RemovePreviewCallback callback,void* context) {
 if(path.empty()||path.size()>512||expectedGeneration==0||
    !callback||!ensureWorker())return false;
 const std::string prefix=std::string(SteamGridDbCache::kCacheRoot)+"/.preview-";
 const std::string generationTag="-g"+std::to_string(expectedGeneration)+"-r";
 if(path.compare(0,prefix.size(),prefix)!=0||
    path.find('/',prefix.size())!=std::string::npos||
    path.find("..")!=std::string::npos||
    path.find(generationTag,prefix.size())==std::string::npos||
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
 if(!mutex_)return false;Job job;SDL_LockMutex(mutex_);
 if(state_.cacheMutationPending||state_.status!=ServiceStatus::Browsing||!activeStorage_.current()||state_.selectedAsset<0||
    state_.selectedAsset>=static_cast<int>(state_.assets.size())){SDL_UnlockMutex(mutex_);return false;}
 job.type=JobType::Apply;job.titleId=state_.titleId;job.gameId=state_.gameId;
 job.kind=state_.kind;job.assetIndex=state_.selectedAsset;job.asset=state_.assets[static_cast<size_t>(state_.selectedAsset)];
 job.title=state_.title;job.gameName=state_.gameName;job.storage=activeStorage_;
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
 ++cacheRequestRevision_;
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
 std::uint64_t generation,std::uint64_t revision)const{
 return std::string(SteamGridDbCache::kCacheRoot)+"/.preview-"+
     std::to_string(titleId)+"-"+std::to_string(assetId)+"-g"+
     std::to_string(generation)+"-r"+std::to_string(revision)+".tmp";
}
void SteamGridDbService::publishError(std::uint64_t rev,const std::string& message){
 if(!mutex_)return;SDL_LockMutex(mutex_);if(rev==revision_){state_.status=ServiceStatus::Error;state_.message=message;++state_.revision;}SDL_UnlockMutex(mutex_);
}
std::shared_ptr<SDL_Surface> SteamGridDbService::decodePreview(
    const std::string& path,const CacheStorageContext& storage)const {
 if(path.empty()||!storage.valid()||!storage.current())return {};
 // Cache files were written under a strict 16 MiB transfer limit. Apply the
 // same bound to legacy/corrupt files before handing them to the image decoder.
 std::error_code fileError;
 if(!std::filesystem::is_regular_file(path,fileError)||fileError)return {};
 const auto fileBytes=std::filesystem::file_size(path,fileError);
 if(fileError||fileBytes==0||fileBytes>16u*1024u*1024u||!storage.current())return {};
 auto artworkLock=SteamGridDbCache::tryLockArtworkRead();
 if(!artworkLock.owns_lock()||!storage.current())return {};
 SDL_Surface* decoded=IMG_Load(path.c_str());
 if(!decoded)return {};
 if(decoded->w<=0||decoded->h<=0||
    static_cast<std::uint64_t>(decoded->w)*static_cast<std::uint64_t>(decoded->h)>3000000u||
    !storage.current()) {
  SDL_FreeSurface(decoded);return {};
 }
 return std::shared_ptr<SDL_Surface>(decoded,[](SDL_Surface* surface){
  if(surface)SDL_FreeSurface(surface);
 });
}
void SteamGridDbService::refreshCacheTitle(std::uint64_t titleId,
    const CacheStorageContext& storage) {
 if(!titleId||!storage.current())return;
 auto snapshot=cache_.inspectTitle(titleId,storage);
 std::string previewPath;
 std::shared_ptr<SDL_Surface> previewSurface;
 if(snapshot.hasAnyArtwork()&&!snapshot.selectedPath.empty()) {
  previewPath=snapshot.selectedPath;
  previewSurface=decodePreview(previewPath,storage);
 }
 const bool current=storage.current();
 if(!current||!mutex_)return;
 SDL_LockMutex(mutex_);
 if(state_.titleId==titleId) {
  state_.cacheTitle=std::move(snapshot);
  state_.cacheSnapshotPending=false;
  state_.cacheSnapshotReady=true;
  state_.cacheSnapshotRevision=++cacheRequestRevision_;
  state_.cachePreviewPath=std::move(previewPath);
  state_.cachePreviewStorageGeneration=storage.generation;
  state_.cachePreviewSurface=std::move(previewSurface);
  ++state_.revision;
 }
 SDL_UnlockMutex(mutex_);
}
void SteamGridDbService::publishCacheSnapshot(const Job& job,
    SteamGridDbCache::TitleSnapshot snapshot,const std::string& path,
    std::shared_ptr<SDL_Surface> surface) {
 if(!mutex_)return;
 const bool generationCurrent=job.storage.current();
 if(!generationCurrent) {
  snapshot=SteamGridDbCache::TitleSnapshot{};
  surface.reset();
 }
 SDL_LockMutex(mutex_);
 if(job.cacheRequestRevision==cacheRequestRevision_&&
    state_.titleId==job.titleId) {
  state_.cacheTitle=std::move(snapshot);
  state_.cacheSnapshotPending=false;
  state_.cacheSnapshotReady=generationCurrent;
  state_.cacheSnapshotRevision=job.cacheRequestRevision;
  state_.cachePreviewPath=generationCurrent?path:std::string{};
  state_.cachePreviewStorageGeneration=job.storage.generation;
  state_.cachePreviewSurface=std::move(surface);
  ++state_.revision;
 }
 SDL_UnlockMutex(mutex_);
}
bool SteamGridDbService::publishPreview(std::uint64_t rev,int index,const std::string& path,
    std::uint64_t storageGeneration,std::shared_ptr<SDL_Surface> surface){
 if(!mutex_||storageGeneration==0)return false;
 SDL_LockMutex(mutex_);
 const bool accepted=rev==revision_&&state_.selectedAsset==index&&index>=0&&
     index<static_cast<int>(state_.assets.size());
 if(accepted){
  state_.previewPath=path;state_.previewStorageGeneration=storageGeneration;
  state_.previewSurface=std::move(surface);
  state_.previewAsset=index;state_.status=ServiceStatus::Browsing;
  state_.message="Choose artwork, then press A to apply";++state_.previewRevision;++state_.revision;
 }
 SDL_UnlockMutex(mutex_);
 return accepted;
}
int SteamGridDbService::workerLoop(){
 SDL_SetThreadPriority(SDL_THREAD_PRIORITY_LOW);
 for(;;){
  Job j;SDL_LockMutex(mutex_);while(!stopWorker_&&jobs_.empty())SDL_CondWait(condition_,mutex_);
  if(stopWorker_){SDL_UnlockMutex(mutex_);break;}j=std::move(jobs_.front());jobs_.pop_front();SDL_UnlockMutex(mutex_);
     if(j.type==JobType::InspectCache) {
    auto snapshot=cache_.inspectTitle(j.titleId,j.storage);
    std::string cachedPreviewPath;
    if(snapshot.hasAnyArtwork()) {
     const SteamGridDbCache::ArtworkKind previewKind=j.useSelectedPreviewKind
         ?snapshot.selectedKind:static_cast<SteamGridDbCache::ArtworkKind>(j.kind);
     if(snapshot.hasArtwork(previewKind))
      cachedPreviewPath=snapshot.pathFor(previewKind);
    }
    std::shared_ptr<SDL_Surface> surface;
    if(!cachedPreviewPath.empty())surface=decodePreview(cachedPreviewPath,j.storage);
    const bool current=j.storage.current();
    if(!current)snapshot=SteamGridDbCache::TitleSnapshot{};
    publishCacheSnapshot(j,std::move(snapshot),
        current?cachedPreviewPath:std::string{},std::move(surface));
    continue;
   }
if(j.type==JobType::Cleanup) {
   (void)cache_.prune(j.maximumCacheBytes,j.installedTitleIds,j.storage);
   continue;
  }
  if(j.type==JobType::CleanupPreview) {
   if(j.removePreviewCallback&&!j.previewPath.empty())
    (void)j.removePreviewCallback(j.expectedStorageGeneration,
      j.previewPath.c_str(),j.removePreviewContext);
   continue;
  }
  if(j.type==JobType::ActivateCached||j.type==JobType::RestoreSystem) {
   bool succeeded=false;
   std::string completionMessage;
   if(j.type==JobType::ActivateCached) {
    succeeded=cache_.activateCachedArtwork(j.titleId,
        static_cast<SteamGridDbCache::ArtworkKind>(j.kind),j.storage);
    completionMessage=succeeded?"Cached artwork selected":"Cached artwork selection failed";
   } else {
    const auto before=cache_.inspectTitle(j.titleId,j.storage);
    if(!before.hasAnyArtwork())completionMessage="No custom cover to restore";
    else {
     succeeded=cache_.restoreSystemArtwork(j.titleId,j.storage);
     completionMessage=succeeded?"System artwork restored":"System artwork restore failed";
    }
   }
   refreshCacheTitle(j.titleId,j.storage);
   SDL_LockMutex(mutex_);
   if(state_.cacheMutationPending) {
    state_.cacheMutationPending=false;
    state_.cacheMutationSucceeded=succeeded;
    state_.message=completionMessage;
    state_.cacheMutationRevision=++cacheMutationRevision_;
    ++state_.revision;
   }
   SDL_UnlockMutex(mutex_);
   continue;
  }
  if(!networkReady_)networkReady_=desknx::network::acquire();
  if(!networkReady_){publishError(j.revision,"Network service unavailable; check Wi-Fi");continue;}
  NetworkCancelContext cancelContext{this,j.revision,j.storage};
  std::string error;
  if(j.type==JobType::Search){
   if(!j.storage.current()){publishError(j.revision,"SD storage generation changed");continue;}
   const std::uint64_t mapped=j.useSavedMapping?cache_.mappedGameId(j.titleId,j.storage):0;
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
   if(!j.storage.current()){publishError(j.revision,"SD storage changed while searching");continue;}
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
     if(searchGames(j.apiKey,j.title,games,searchError,&SteamGridDbService::cancelNetwork,&cancelContext)&&j.storage.current()) {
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
   if(!j.storage.current()){publishError(j.revision,"SD storage changed while loading artwork");continue;}
   SDL_LockMutex(mutex_);bool current=j.revision==revision_;
   if(current){state_.gameId=j.gameId;state_.gameName=j.gameName;state_.kind=j.kind;state_.assets=std::move(assets);
    state_.selectedAsset=0;state_.previewAsset=-1;state_.previewPath.clear();state_.status=ServiceStatus::Browsing;
    state_.message=state_.assets.empty()?"No static PNG/JPEG artwork found for this type":"Artwork list loaded";++state_.revision;}
   bool has=current&&!state_.assets.empty();ArtworkAsset first;if(has)first=state_.assets.front();SDL_UnlockMutex(mutex_);
   if(current)cache_.saveGameMapping(j.titleId,j.gameId,j.gameName.empty()?j.title:j.gameName,j.storage);
   if(has&&cache_.ensureDirectories(j.storage)){
    const std::string path=previewPath(j.titleId,first.id,j.storage.generation,j.revision);
    if(downloadImage(first.thumb,path,error,&SteamGridDbService::cancelNetwork,&cancelContext)&&
       j.storage.current()) {
     auto surface=decodePreview(path,j.storage);
      if(!publishPreview(j.revision,0,path,j.storage.generation,std::move(surface)))
      (void)removeSteamGridDbTemporary(path,j.storage);
    } else {
     (void)removeSteamGridDbTemporary(path,j.storage);
     SDL_LockMutex(mutex_);
     if(j.revision==revision_){state_.message="Preview unavailable; full image can still be applied";++state_.revision;}
     SDL_UnlockMutex(mutex_);
    }
   }
   continue;
  }
  if(j.type==JobType::Preview){
   if(!cache_.ensureDirectories(j.storage)){publishError(j.revision,"SD storage generation changed");continue;}
   const std::string path=previewPath(j.titleId,j.asset.id,j.storage.generation,j.revision);
   if(!downloadImage(j.asset.thumb,path,error,&SteamGridDbService::cancelNetwork,&cancelContext)||
      !j.storage.current()){
    (void)removeSteamGridDbTemporary(path,j.storage);
    publishError(j.revision,error.empty()?"SD storage changed during preview download":error);continue;
   }
   auto surface=decodePreview(path,j.storage);
    if(!publishPreview(j.revision,j.assetIndex,path,j.storage.generation,std::move(surface)))
    (void)removeSteamGridDbTemporary(path,j.storage);
   continue;
  }
  if(j.type==JobType::Apply){
   if(!cache_.ensureDirectories(j.storage)){publishError(j.revision,"SD storage generation changed");continue;}
   // If the picker has not finished its preview request yet, fetch the
   // thumbnail directly as the first stage. A failed thumbnail must never
   // prevent the full-resolution fallback from being attempted.
   if(j.previewPath.empty()&&!j.asset.thumb.empty()){
    const std::string candidatePreview=previewPath(j.titleId,j.asset.id,j.storage.generation,j.revision);
    std::string previewError;
    if(downloadImage(j.asset.thumb,candidatePreview,previewError,
       &SteamGridDbService::cancelNetwork,&cancelContext)&&j.storage.current()) {
     j.previewPath=candidatePreview;
    } else {
     (void)removeSteamGridDbTemporary(candidatePreview,j.storage);
    }
   }
   bool previewSaved=false;
   if(!j.previewPath.empty()){
    previewSaved=cache_.saveArtworkFromFile(j.titleId,
     static_cast<SteamGridDbCache::ArtworkKind>(j.kind),j.previewPath,
     j.gameId,j.asset.id,j.gameName,j.storage,true);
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
   if(previewSaved)refreshCacheTitle(j.titleId,j.storage);
    const std::string temp=std::string(SteamGridDbCache::kCacheRoot)+"/.download-"+
       std::to_string(j.titleId)+"-g"+std::to_string(j.storage.generation)+
       "-r"+std::to_string(j.revision)+".tmp";
   if(!downloadImage(j.asset.url,temp,error,&SteamGridDbService::cancelNetwork,&cancelContext)){
    (void)removeSteamGridDbTemporary(temp,j.storage);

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
    j.gameId,j.asset.id,j.gameName,j.storage,true);
   (void)removeSteamGridDbTemporary(temp,j.storage);
   if(saved)refreshCacheTitle(j.titleId,j.storage);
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
bool SteamGridDbService::activateCachedArtwork(std::uint64_t titleId,ArtworkKind kind,
 const CacheStorageContext& storage) {
 if(!titleId||!storage.valid()||!storage.current()||!ensureWorker())return false;
 Job job;job.type=JobType::ActivateCached;job.titleId=titleId;job.kind=kind;job.storage=storage;
 SDL_LockMutex(mutex_);
 if(stopWorker_||state_.cacheMutationPending||state_.status==ServiceStatus::Applying){
  SDL_UnlockMutex(mutex_);return false;
 }
 // Supersede queued/in-flight network browsing before publishing cache metadata.
 ++revision_;
 job.revision=revision_;
 jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),[](const Job& queued){
  return queued.type!=JobType::Cleanup&&queued.type!=JobType::CleanupPreview;
 }),jobs_.end());
 state_.cacheMutationPending=true;
 state_.cacheMutationSucceeded=false;
 state_.message="Updating cached artwork...";
 state_.revision=revision_;
 SDL_UnlockMutex(mutex_);
 if(enqueue(std::move(job)))return true;
 SDL_LockMutex(mutex_);
 state_.cacheMutationPending=false;
 state_.message="Cached artwork update could not be queued";
 ++state_.revision;
 SDL_UnlockMutex(mutex_);
 return false;
}
bool SteamGridDbService::restoreSystemArtwork(std::uint64_t titleId,
 const CacheStorageContext& storage) {
 if(!titleId||!storage.valid()||!storage.current()||!ensureWorker())return false;
 Job job;job.type=JobType::RestoreSystem;job.titleId=titleId;job.storage=storage;
 SDL_LockMutex(mutex_);
 if(stopWorker_||state_.cacheMutationPending||state_.status==ServiceStatus::Applying){
  SDL_UnlockMutex(mutex_);return false;
 }
 // Prevent an old preview/search result from racing the system-cover metadata update.
 ++revision_;
 job.revision=revision_;
 jobs_.erase(std::remove_if(jobs_.begin(),jobs_.end(),[](const Job& queued){
  return queued.type!=JobType::Cleanup&&queued.type!=JobType::CleanupPreview;
 }),jobs_.end());
 state_.cacheMutationPending=true;
 state_.cacheMutationSucceeded=false;
 state_.message="Restoring the system artwork...";
 state_.revision=revision_;
 SDL_UnlockMutex(mutex_);
 if(enqueue(std::move(job)))return true;
 SDL_LockMutex(mutex_);
 state_.cacheMutationPending=false;
 state_.message="System artwork restore could not be queued";
 ++state_.revision;
 SDL_UnlockMutex(mutex_);
 return false;
}
void SteamGridDbService::shutdown(){
 SDL_AtomicSet(&stopRequested_,1);
 std::vector<Job> pendingPreviewCleanup,pendingCacheMutations;
 if(mutex_){
  SDL_LockMutex(mutex_);
  stopWorker_=true;
  // Preserve owned cache mutations and preview cleanup. Network work is cancelled.
  for(auto& job:jobs_) {
   if(job.type==JobType::CleanupPreview)
    pendingPreviewCleanup.push_back(std::move(job));
   else if(job.type==JobType::ActivateCached||job.type==JobType::RestoreSystem)
    pendingCacheMutations.push_back(std::move(job));
  }
  jobs_.clear();
  SDL_CondBroadcast(condition_);
  SDL_UnlockMutex(mutex_);
 }
 if(worker_){SDL_WaitThread(worker_,nullptr);worker_=nullptr;}
 for(const auto& job:pendingPreviewCleanup)
  if(job.removePreviewCallback&&!job.previewPath.empty())
   (void)job.removePreviewCallback(job.expectedStorageGeneration,
       job.previewPath.c_str(),job.removePreviewContext);
 for(const auto& job:pendingCacheMutations) {
  const bool succeeded=job.type==JobType::ActivateCached
      ?cache_.activateCachedArtwork(job.titleId,
          static_cast<SteamGridDbCache::ArtworkKind>(job.kind),job.storage)
      :cache_.restoreSystemArtwork(job.titleId,job.storage);
  if(mutex_) {
   SDL_LockMutex(mutex_);
   state_.cacheMutationPending=false;
   state_.cacheMutationSucceeded=succeeded;
   state_.cacheMutationRevision=++cacheMutationRevision_;
   SDL_UnlockMutex(mutex_);
  }
 }
 if(condition_){SDL_DestroyCond(condition_);condition_=nullptr;}
 if(mutex_){SDL_DestroyMutex(mutex_);mutex_=nullptr;}
 jobs_.clear();
 // Do not enumerate or delete arbitrary SD files here. A later maintenance
 // pass must own orphan cleanup and carry the active mount generation.
}
} // namespace desknx::steamgriddb
