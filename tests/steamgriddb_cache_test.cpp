#include "SteamGridDbCache.hpp"

#include <cassert>
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

namespace {
namespace fs=std::filesystem;
using Cache=desknx::steamgriddb::SteamGridDbCache;
using Storage=desknx::steamgriddb::CacheStorageContext;

struct StorageFixture {
    std::uint64_t generation{1};
    std::string failReplaceDestination;
    bool failTreeRemoval{false};
    bool failRestore{false};
};

bool current(std::uint64_t generation,void* context) {
    return static_cast<StorageFixture*>(context)->generation==generation;
}
bool ensureDirectory(std::uint64_t generation,const char* path,void* context) {
    if(!current(generation,context)||!path||!path[0])return false;
    std::error_code error;
    fs::create_directories(path,error);
    return !error&&fs::is_directory(path,error)&&!error;
}
bool replaceFile(std::uint64_t generation,const char* temporary,const char* destination,
    const char* backup,bool keepBackup,void* context) {
    auto& fixture=*static_cast<StorageFixture*>(context);
    if(!current(generation,context)||!temporary||!destination||!backup||
       fixture.failReplaceDestination==destination)return false;
    std::error_code error;
    const bool hadDestination=fs::exists(destination,error)&&!error;
    if(error)return false;
    if(fs::exists(backup,error)) {
        if(error)return false;
        fs::remove(backup,error);
        if(error)return false;
    }
    if(hadDestination) {
        fs::rename(destination,backup,error);
        if(error)return false;
    }
    fs::rename(temporary,destination,error);
    if(error) {
        if(hadDestination) {
            std::error_code rollback;
            fs::rename(backup,destination,rollback);
        }
        return false;
    }
    if(hadDestination&&!keepBackup) {
        fs::remove(backup,error);
        if(error)return false;
    }
    return true;
}
bool removeFile(std::uint64_t generation,const char* path,void* context) {
    if(!current(generation,context)||!path||!path[0])return false;
    std::error_code error;
    (void)fs::remove(path,error);
    return !error;
}
bool removeTree(std::uint64_t generation,const char* path,void* context) {
    auto& fixture=*static_cast<StorageFixture*>(context);
    if(!current(generation,context)||!path||!path[0]||fixture.failTreeRemoval)return false;
    std::error_code error;
    (void)fs::remove_all(path,error);
    return !error;
}
bool restoreBackup(std::uint64_t generation,const char* destination,const char* backup,
    void* context) {
    auto& fixture=*static_cast<StorageFixture*>(context);
    if(!current(generation,context)||!destination||!backup||fixture.failRestore)return false;
    std::error_code error;
    if(!fs::exists(backup,error)||error)return false;
    if(fs::exists(destination,error)) {
        if(error)return false;
        fs::remove(destination,error);
        if(error)return false;
    }
    fs::rename(backup,destination,error);
    return !error;
}
Storage context(StorageFixture& fixture) {
    return {fixture.generation,current,ensureDirectory,replaceFile,
            removeFile,removeTree,restoreBackup,&fixture};
}
void writeFile(const std::string& path,const std::string& contents) {
    std::ofstream out(path,std::ios::binary|std::ios::trunc);
    assert(out.good());
    out<<contents;
    out.close();
    assert(out.good());
}
std::string readFile(const std::string& path) {
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),
                       std::istreambuf_iterator<char>());
}
}

int main() {
    fs::remove_all("sdmc:");
    const std::uint64_t titleA=0x0100000000001000ull;
    const std::uint64_t titleB=0x0100000000002000ull;
    const std::uint64_t titleC=0x0100000000003000ull;
    const std::uint64_t titleD=0x0100000000004000ull;
    const std::uint64_t sgdbGameId=98765;
    const std::string gridSource="/tmp/desknx-sgdb-grid.bin";
    const std::string heroSource="/tmp/desknx-sgdb-hero.bin";
    writeFile(gridSource,"grid-artwork-test");
    writeFile(heroSource,"hero-artwork-test");

    Cache cache;
    StorageFixture fixture;
    Storage storage=context(fixture);
    assert(storage.valid());
    assert(cache.ensureDirectories(storage));

    // Missing/stale capabilities fail closed before creating or replacing files.
    StorageFixture staleFixture;
    Storage stale=context(staleFixture);
    ++staleFixture.generation;
    assert(!cache.ensureDirectories(stale));
    assert(!cache.saveGameMapping(titleA,sgdbGameId,"Test Game",stale));
    assert(!fs::exists(Cache::titleDirectory(titleA)));

    assert(cache.saveGameMapping(titleA,sgdbGameId,"Test Game",storage));
    assert(cache.mappedGameId(titleA,storage)==sgdbGameId);
    const std::string metadataJson=readFile(Cache::metadataPath(titleA));
    assert(metadataJson.find('\n')!=std::string::npos);
    assert(metadataJson.find("\\n")==std::string::npos);
    StorageFixture staleMappingFixture;
    Storage staleMappingStorage=context(staleMappingFixture);
    ++staleMappingFixture.generation;
    assert(cache.mappedGameId(titleA,staleMappingStorage)==0);
    assert(cache.saveArtworkFromFile(titleA,Cache::ArtworkKind::Grid,
        gridSource,sgdbGameId,111,"Test Game",storage,true));
    assert(cache.hasGrid(titleA,storage));
    assert(cache.selectedKind(titleA,storage)==Cache::ArtworkKind::Grid);
    assert(cache.saveArtworkFromFile(titleA,Cache::ArtworkKind::Hero,
        heroSource,sgdbGameId,222,"Test Game",storage,false));
    assert(cache.hasHero(titleA,storage));
    assert(cache.selectedKind(titleA,storage)==Cache::ArtworkKind::Grid);
    {
        auto decoderLease=Cache::tryLockArtworkRead();
        assert(decoderLease.owns_lock());
        assert(!cache.activateCachedArtwork(titleA,Cache::ArtworkKind::Hero,storage));
        assert(!cache.restoreSystemArtwork(titleA,storage));
    }
    assert(cache.activateCachedArtwork(titleA,Cache::ArtworkKind::Hero,storage));
    assert(cache.selectedKind(titleA,storage)==Cache::ArtworkKind::Hero);
    assert(cache.hasArtwork(titleA,Cache::ArtworkKind::Hero,storage));

    // Immutable cache snapshots provide the picker with a single consistent
    // view of metadata and available artwork, and reject stale SD generations.
    const auto titleSnapshot=cache.inspectTitle(titleA,storage);
    assert(titleSnapshot.titleId==titleA);
    assert(titleSnapshot.gameId==sgdbGameId);
    assert(titleSnapshot.gameName=="Test Game");
    assert(titleSnapshot.metadataAvailable);
    assert(titleSnapshot.hasHero&&titleSnapshot.hasGrid);
    assert(titleSnapshot.selectedKind==Cache::ArtworkKind::Hero);
    assert(titleSnapshot.selectedPath==Cache::heroPath(titleA));
    const auto cacheSize=cache.cacheBytes(storage);
    assert(cacheSize.complete&&cacheSize.bytes>0&&cacheSize.visitedEntries>0);
    StorageFixture staleSnapshotFixture;
    Storage staleSnapshotStorage=context(staleSnapshotFixture);
    ++staleSnapshotFixture.generation;
    const auto staleSnapshot=cache.inspectTitle(titleA,staleSnapshotStorage);
    assert(staleSnapshot.titleId==0&&!staleSnapshot.hasAnyArtwork());
    const auto staleCacheSize=cache.cacheBytes(staleSnapshotStorage);
    assert(!staleCacheSize.complete&&staleCacheSize.bytes==0);

    assert(!cache.hasArtwork(titleB,Cache::ArtworkKind::Grid,storage));

    // Metadata commit failure rolls the just-published artwork back to its
    // previous bytes; a new cache entry is removed instead of half-published.
    assert(cache.saveArtworkFromFile(titleC,Cache::ArtworkKind::Grid,
        gridSource,sgdbGameId+2,444,"Rollback Game",storage,true));
    const auto titleCGrid=Cache::gridPath(titleC);
    writeFile(heroSource,"replacement-artwork");
    fixture.failReplaceDestination=Cache::metadataPath(titleC);
    assert(!cache.saveArtworkFromFile(titleC,Cache::ArtworkKind::Grid,
        heroSource,sgdbGameId+2,445,"Rollback Game",storage,true));
    assert(readFile(titleCGrid)=="grid-artwork-test");
    fixture.failReplaceDestination.clear();

    // If metadata publication and the compensating restore both fail, the
    // previous artwork remains in the backup rather than being discarded.
    assert(cache.saveArtworkFromFile(titleD,Cache::ArtworkKind::Grid,
        gridSource,sgdbGameId+3,555,"Recoverable Game",storage,true));
    const auto titleDGrid=Cache::gridPath(titleD);
    const auto titleDBackup=titleDGrid+".bak";
    fixture.failReplaceDestination=Cache::metadataPath(titleD);
    fixture.failRestore=true;
    assert(!cache.saveArtworkFromFile(titleD,Cache::ArtworkKind::Grid,
        heroSource,sgdbGameId+3,556,"Recoverable Game",storage,true));
    assert(readFile(titleDGrid)=="replacement-artwork");
    assert(readFile(titleDBackup)=="grid-artwork-test");
    fixture.failReplaceDestination.clear();
    fixture.failRestore=false;

    assert(cache.saveGameMapping(titleB,sgdbGameId+1,"Unused Game",storage));
    assert(cache.saveArtworkFromFile(titleB,Cache::ArtworkKind::Grid,
        gridSource,sgdbGameId+1,333,"Unused Game",storage,true));
    fixture.failTreeRemoval=true;
    const auto deferredCleanup=cache.prune(Cache::kDefaultMaximumBytes,{titleA,titleC},storage);
    assert(!deferredCleanup.complete&&deferredCleanup.deferredTitles>=1);
    assert(fs::exists(Cache::titleDirectory(titleB)));
    fixture.failTreeRemoval=false;
    const auto afterCleanup=cache.prune(Cache::kDefaultMaximumBytes,{titleA,titleC},storage);
    assert(afterCleanup.complete&&afterCleanup.bytesRemaining<=Cache::kDefaultMaximumBytes);
    assert(afterCleanup.removedTitles>=1);
    assert(!fs::exists(Cache::titleDirectory(titleB)));
    assert(fs::exists(Cache::titleDirectory(titleA)));

    // A concurrent decoder lease makes destructive cache operations defer
    // without blocking; the mapping reader remains compatible with that lease.
    std::atomic<bool> leaseReady{false};
    std::atomic<bool> releaseLease{false};
    std::thread decoder([&] {
        auto artworkReadLock=Cache::tryLockArtworkRead();
        assert(artworkReadLock.owns_lock());
        leaseReady.store(true);
        while(!releaseLease.load())std::this_thread::yield();
    });
    while(!leaseReady.load())std::this_thread::yield();
    assert(!cache.clearArtwork(titleA,Cache::ArtworkKind::Hero,storage));
    assert(cache.hasHero(titleA,storage));
    assert(cache.mappedGameId(titleA,storage)==sgdbGameId);
    const auto readerDeferred=cache.prune(0,{titleA,titleC},storage);
    assert(!readerDeferred.complete&&readerDeferred.deferredTitles>0);
    assert(fs::exists(Cache::titleDirectory(titleA)));
    releaseLease.store(true);
    decoder.join();

    assert(cache.clearArtwork(titleA,Cache::ArtworkKind::Hero,storage));
    assert(!cache.hasHero(titleA,storage));
    assert(cache.saveArtworkFromFile(titleC,Cache::ArtworkKind::Grid,
        gridSource,sgdbGameId+2,446,"Rollback Game",storage,true));
    fixture.generation++;
    assert(!cache.clearArtwork(titleC,Cache::ArtworkKind::Grid,storage));
    assert(fs::exists(Cache::titleDirectory(titleC)));
    fixture.generation--;

    const auto clearedPrune=cache.prune(0,{titleA,titleC},storage);
    assert(clearedPrune.complete);
    assert(!fs::exists(Cache::titleDirectory(titleA)));

    assert(cache.restoreSystemArtwork(titleA,storage));
    assert(cache.selectedPath(titleA,storage).empty());
    assert(cache.mappedGameId(titleA,storage)==0);
    assert(!cache.hasHero(titleA,storage));
    assert(!cache.hasGrid(titleA,storage));
    assert(cache.selectedPath(titleA,storage).empty());

    std::remove(gridSource.c_str());
    std::remove(heroSource.c_str());
    fs::remove_all("sdmc:");
    std::puts("steamgriddb_cache_test: ok");
    return 0;
}
