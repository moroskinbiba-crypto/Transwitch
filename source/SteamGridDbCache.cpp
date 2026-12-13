#include "SteamGridDbCache.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <system_error>
#include <sys/stat.h>
#include <unordered_set>
#include <unordered_map>
#include <vector>

namespace desknx::steamgriddb {
namespace {

std::recursive_mutex gMetadataMutex;
std::shared_mutex gArtworkMutex;
std::atomic<std::uint64_t> gTemporarySequence{0};

struct Meta {
    std::uint64_t titleId{0},gameId{0},heroId{0},gridId{0},logoId{0},iconId{0},lastAccess{0};
    bool hero{false},grid{false},logo{false},icon{false};
    std::string active,gameName;
};

void space(const std::string& value,std::size_t& pos) {
    while(pos<value.size()&&(value[pos]==' '||value[pos]=='\t'||
          value[pos]=='\r'||value[pos]=='\n'))++pos;
}
bool locate(const std::string& value,const char* key,std::size_t& pos) {
    const std::string token=std::string("\"")+key+"\"";
    pos=value.find(token);
    if(pos==std::string::npos)return false;
    pos=value.find(':',pos+token.size());
    if(pos==std::string::npos)return false;
    ++pos;
    space(value,pos);
    return pos<value.size();
}
std::uint64_t number(const std::string& value,const char* key) {
    std::size_t pos=0;
    if(!locate(value,key,pos)||value[pos]<'0'||value[pos]>'9')return 0;
    char* end=nullptr;
    const auto parsed=std::strtoull(value.c_str()+pos,&end,10);
    return end==value.c_str()+pos?0:static_cast<std::uint64_t>(parsed);
}
bool boolean(const std::string& value,const char* key) {
    std::size_t pos=0;
    return locate(value,key,pos)&&value.compare(pos,4,"true")==0;
}
std::string stringValue(const std::string& value,const char* key) {
    std::size_t pos=0;
    if(!locate(value,key,pos)||value[pos++]!='\"')return {};
    std::string output;
    while(pos<value.size()) {
        const char ch=value[pos++];
        if(ch=='\"')break;
        if(ch=='\\'&&pos<value.size()) {
            const char escaped=value[pos++];
            if(escaped=='\"'||escaped=='\\'||escaped=='/')output.push_back(escaped);
            else output.push_back(' ');
        } else if(static_cast<unsigned char>(ch)>=32) {
            output.push_back(ch);
        }
        if(output.size()>512)break;
    }
    return output;
}
std::string escape(const std::string& value) {
    std::string output;
    for(unsigned char ch:value) {
        if(ch=='\"'||ch=='\\') {
            output.push_back('\\');
            output.push_back(static_cast<char>(ch));
        } else if(ch>=32&&ch!='\r'&&ch!='\n'&&ch!='\t') {
            output.push_back(static_cast<char>(ch));
        }
        if(output.size()>=512)break;
    }
    return output;
}

bool regular(const std::string& path) {
    struct stat status{};
    return ::stat(path.c_str(),&status)==0&&S_ISREG(status.st_mode)&&status.st_size>0;
}

std::string uniqueTemporaryPath(const std::string& destination,
                                const CacheStorageContext& storage) {
    const std::uint64_t sequence=gTemporarySequence.fetch_add(1,std::memory_order_relaxed)+1;
    return destination+".tmp.g"+std::to_string(storage.generation)+
           ".op"+std::to_string(sequence);
}

bool removeIfCurrent(const std::string& path,const CacheStorageContext& storage) {
    return storage.current()&&storage.removeFile(storage.generation,path.c_str(),storage.context);
}

bool readMeta(const std::string& path,Meta& meta) {
    std::lock_guard<std::recursive_mutex> guard(gMetadataMutex);
    struct stat status{};
    if(::stat(path.c_str(),&status)!=0||!S_ISREG(status.st_mode)||
       status.st_size<=0||status.st_size>16384)return false;
    std::ifstream file(path,std::ios::binary);
    if(!file)return false;
    std::string value(static_cast<std::size_t>(status.st_size),'\0');
    file.read(&value[0],static_cast<std::streamsize>(value.size()));
    if(!file||file.gcount()!=static_cast<std::streamsize>(value.size()))return false;

    meta.titleId=number(value,"titleId");
    meta.gameId=number(value,"gameId");
    meta.heroId=number(value,"heroId");
    meta.gridId=number(value,"gridId");
    meta.logoId=number(value,"logoId");
    meta.iconId=number(value,"iconId");
    meta.lastAccess=number(value,"lastAccess");
    meta.hero=boolean(value,"hero");
    meta.grid=boolean(value,"grid");
    meta.logo=boolean(value,"logo");
    meta.icon=boolean(value,"icon");
    meta.active=stringValue(value,"active");
    meta.gameName=stringValue(value,"gameName");
    return true;
}

bool writeMeta(const std::string& path,const Meta& meta,
               const CacheStorageContext& storage) {
    std::lock_guard<std::recursive_mutex> guard(gMetadataMutex);
    if(!storage.current())return false;
    const std::string temporary=uniqueTemporaryPath(path,storage);
    std::ofstream file(temporary,std::ios::binary|std::ios::trunc);
    if(!file)return false;

    file<<"{\n  \"titleId\": "<<meta.titleId<<",\n  \"gameId\": "<<meta.gameId
        <<",\n  \"gameName\": \""<<escape(meta.gameName)<<"\",\n  \"active\": \""
        <<meta.active<<"\",\n"
        <<"  \"hero\": "<<(meta.hero?"true":"false")<<",\n  \"grid\": "
        <<(meta.grid?"true":"false")<<",\n  \"logo\": "<<(meta.logo?"true":"false")
        <<",\n  \"icon\": "<<(meta.icon?"true":"false")<<",\n"
        <<"  \"heroId\": "<<meta.heroId<<",\n  \"gridId\": "<<meta.gridId
        <<",\n  \"logoId\": "<<meta.logoId<<",\n  \"iconId\": "<<meta.iconId
        <<",\n  \"lastAccess\": "<<meta.lastAccess<<"\n}\n";
    file.flush();
    bool written=file.good();
    file.close();
    // Closing can surface delayed FAT/driver write errors which were not
    // visible at flush time. Never publish metadata until close succeeds.
    written=written&&!file.fail();
    if(!written||!storage.current()) {
        (void)removeIfCurrent(temporary,storage);
        return false;
    }

    const std::string backup=path+".bak";
    const bool replaced=storage.replaceFile(storage.generation,temporary.c_str(),
        path.c_str(),backup.c_str(),false,storage.context);
    if(!replaced)(void)removeIfCurrent(temporary,storage);
    return replaced;
}

bool copyToTemp(const std::string& source,const std::string& destination,
                const CacheStorageContext& storage) {
    struct stat status{};
    if(!storage.current()||::stat(source.c_str(),&status)!=0||
       !S_ISREG(status.st_mode)||status.st_size<=0||
       status.st_size>16LL*1024LL*1024LL)return false;
    std::ifstream input(source,std::ios::binary);
    if(!input)return false;
    std::ofstream output(destination,std::ios::binary|std::ios::trunc);
    if(!output)return false;

    char buffer[64*1024];
    while(input) {
        input.read(buffer,sizeof(buffer));
        const auto count=input.gcount();
        if(count>0) {
            if(!storage.current()) {
                output.close();
                return false; // stale temp is deliberately left for generation-aware maintenance
            }
            output.write(buffer,count);
        }
        if(!output.good())break;
    }
    bool copied=!input.bad()&&output.good()&&storage.current();
    output.close();
    // A close-time write error must discard this generation-owned staging
    // file just like a write/flush failure.
    copied=copied&&!output.fail();
    if(!copied)(void)removeIfCurrent(destination,storage);
    return copied;
}

constexpr std::size_t MaximumCacheTraversalEntries=16384;
constexpr std::size_t MaximumCacheTitleDirectories=1024;

bool titleFolder(const std::string& name,std::uint64_t& id) {
    if(name.size()!=16)return false;
    id=0;
    for(unsigned char ch:name) {
        unsigned digit=0;
        if(ch>='0'&&ch<='9')digit=ch-'0';
        else if(ch>='a'&&ch<='f')digit=ch-'a'+10;
        else if(ch>='A'&&ch<='F')digit=ch-'A'+10;
        else return false;
        id=(id<<4)|digit;
    }
    return id!=0;
}

struct BoundedCacheScan {
    std::unordered_map<std::uint64_t,std::uint64_t> bytesByTitle;
    std::uint64_t totalBytes{0};
    std::size_t visitedEntries{0};
    bool complete{false};
};

BoundedCacheScan scanCacheFiles(const std::filesystem::path& root,
    const CacheStorageContext& storage) {
    BoundedCacheScan result;
    if(!storage.valid()||!storage.current())return result;

    std::error_code error;
    const bool rootExists=std::filesystem::exists(root,error);
    if(error||!storage.current())return result;
    if(!rootExists) {
        result.complete=true;
        return result;
    }

    std::filesystem::recursive_directory_iterator it(root,error),end;
    while(!error&&it!=end) {
        if(!storage.current())return result;
        if(++result.visitedEntries>MaximumCacheTraversalEntries)return result;

        const std::string name=it->path().filename().string();
        std::error_code itemError;
        if(!name.empty()&&name[0]=='.') {
            if(it->is_directory(itemError))it.disable_recursion_pending();
            if(itemError)return result;
        } else if(name.find(".tmp.g")==std::string::npos&&
                  name.find(".bak")==std::string::npos) {
            const auto relative=it->path().lexically_relative(root);
            if(relative.empty())return result;
            const auto first=relative.begin();
            if(first!=relative.end()) {
                std::uint64_t titleId=0;
                if(titleFolder(first->string(),titleId)) {
                    const bool regular=it->is_regular_file(itemError);
                    if(itemError)return result;
                    if(regular) {
                        const auto size=it->file_size(itemError);
                        if(itemError||size>UINT64_MAX-result.totalBytes)return result;
                        auto found=result.bytesByTitle.find(titleId);
                        if(found==result.bytesByTitle.end()) {
                            if(result.bytesByTitle.size()>=MaximumCacheTitleDirectories)
                                return result;
                            found=result.bytesByTitle.emplace(titleId,0).first;
                        }
                        if(size>UINT64_MAX-found->second)return result;
                        found->second+=size;
                        result.totalBytes+=size;
                    }
                }
            }
        }

        it.increment(error);
    }
    result.complete=!error&&storage.current();
    return result;
}

std::uint64_t stampOf(const std::filesystem::path& path) {
    std::error_code error;
    const auto time=std::filesystem::last_write_time(path,error);
    if(error)return 0;
    const auto systemTime=std::chrono::time_point_cast<std::chrono::seconds>(
        time-decltype(time)::clock::now()+std::chrono::system_clock::now());
    const auto value=std::chrono::duration_cast<std::chrono::seconds>(
        systemTime.time_since_epoch()).count();
    return value>0?static_cast<std::uint64_t>(value):0;
}

bool ensureTitleDirectory(std::uint64_t titleId,const CacheStorageContext& storage) {
    return storage.current()&&
        storage.ensureDirectory(storage.generation,SteamGridDbCache::kCacheRoot,storage.context)&&
        storage.ensureDirectory(storage.generation,
            SteamGridDbCache::titleDirectory(titleId).c_str(),storage.context);
}

} // namespace

const char* SteamGridDbCache::kindKey(ArtworkKind kind) {
    switch(kind) {
        case ArtworkKind::Hero:return "hero";
        case ArtworkKind::Grid:return "grid";
        case ArtworkKind::Logo:return "logo";
        case ArtworkKind::Icon:return "icon";
    }
    return "grid";
}
std::string SteamGridDbCache::titleDirectory(std::uint64_t id) {
    char buffer[17]{};
    std::snprintf(buffer,sizeof(buffer),"%016llX",static_cast<unsigned long long>(id));
    return std::string(kCacheRoot)+"/"+buffer;
}
std::string SteamGridDbCache::heroPath(std::uint64_t id){return titleDirectory(id)+"/hero.img";}
std::string SteamGridDbCache::gridPath(std::uint64_t id){return titleDirectory(id)+"/grid.img";}
std::string SteamGridDbCache::logoPath(std::uint64_t id){return titleDirectory(id)+"/logo.img";}
std::string SteamGridDbCache::iconPath(std::uint64_t id){return titleDirectory(id)+"/icon.img";}
std::string SteamGridDbCache::metadataPath(std::uint64_t id){return titleDirectory(id)+"/metadata.json";}
std::string SteamGridDbCache::pathFor(std::uint64_t id,ArtworkKind kind) {
    switch(kind) {
        case ArtworkKind::Hero:return heroPath(id);
        case ArtworkKind::Grid:return gridPath(id);
        case ArtworkKind::Logo:return logoPath(id);
        case ArtworkKind::Icon:return iconPath(id);
    }
    return gridPath(id);
}

bool SteamGridDbCache::ensureDirectories(const CacheStorageContext& storage) {
    return storage.current()&&storage.ensureDirectory(
        storage.generation,kCacheRoot,storage.context);
}
SteamGridDbCache::TitleSnapshot SteamGridDbCache::inspectTitle(
    std::uint64_t id,const CacheStorageContext& storage)const {
    TitleSnapshot snapshot;
    if(!id||!storage.valid()||!storage.current())return snapshot;
    auto artworkLock=tryLockArtworkRead();
    if(!artworkLock.owns_lock()||!storage.current())return snapshot;

    snapshot.titleId=id;
    snapshot.heroPath=heroPath(id);
    snapshot.gridPath=gridPath(id);
    snapshot.logoPath=logoPath(id);
    snapshot.iconPath=iconPath(id);
    Meta meta;
    snapshot.metadataAvailable=readMeta(metadataPath(id),meta);
    if(snapshot.metadataAvailable) {
        snapshot.gameId=meta.gameId;
        snapshot.gameName=meta.gameName;
    }
    snapshot.hasHero=regular(snapshot.heroPath);
    snapshot.hasGrid=regular(snapshot.gridPath);
    snapshot.hasLogo=regular(snapshot.logoPath);
    snapshot.hasIcon=regular(snapshot.iconPath);

    if(snapshot.metadataAvailable&&meta.active=="hero"&&snapshot.hasHero)
        snapshot.selectedKind=ArtworkKind::Hero;
    else if(snapshot.metadataAvailable&&meta.active=="grid"&&snapshot.hasGrid)
        snapshot.selectedKind=ArtworkKind::Grid;
    else if(snapshot.metadataAvailable&&meta.active=="logo"&&snapshot.hasLogo)
        snapshot.selectedKind=ArtworkKind::Logo;
    else if(snapshot.metadataAvailable&&meta.active=="icon"&&snapshot.hasIcon)
        snapshot.selectedKind=ArtworkKind::Icon;
    else if(snapshot.hasGrid)snapshot.selectedKind=ArtworkKind::Grid;
    else if(snapshot.hasHero)snapshot.selectedKind=ArtworkKind::Hero;
    else if(snapshot.hasIcon)snapshot.selectedKind=ArtworkKind::Icon;
    else snapshot.selectedKind=ArtworkKind::Logo;

    const bool systemSelected=snapshot.metadataAvailable&&meta.active=="system";
    if(!systemSelected) {
        const auto& selected=snapshot.pathFor(snapshot.selectedKind);
        if(snapshot.hasArtwork(snapshot.selectedKind))snapshot.selectedPath=selected;
    }
    if(!storage.current())return TitleSnapshot{};
    return snapshot;
}

bool SteamGridDbCache::hasArtwork(std::uint64_t id,ArtworkKind kind)const {
    return regular(pathFor(id,kind));
}
bool SteamGridDbCache::hasHero(std::uint64_t id)const{return hasArtwork(id,ArtworkKind::Hero);}
bool SteamGridDbCache::hasGrid(std::uint64_t id)const{return hasArtwork(id,ArtworkKind::Grid);}
bool SteamGridDbCache::hasLogo(std::uint64_t id)const{return hasArtwork(id,ArtworkKind::Logo);}
bool SteamGridDbCache::hasIcon(std::uint64_t id)const{return hasArtwork(id,ArtworkKind::Icon);}

SteamGridDbCache::ArtworkKind SteamGridDbCache::selectedKind(std::uint64_t id)const {
    std::lock_guard<std::recursive_mutex> guard(gMetadataMutex);
    Meta meta;
    (void)readMeta(metadataPath(id),meta);
    if(meta.active=="hero"&&hasHero(id))return ArtworkKind::Hero;
    if(meta.active=="grid"&&hasGrid(id))return ArtworkKind::Grid;
    if(meta.active=="logo"&&hasLogo(id))return ArtworkKind::Logo;
    if(meta.active=="icon"&&hasIcon(id))return ArtworkKind::Icon;
    if(hasGrid(id))return ArtworkKind::Grid;
    if(hasHero(id))return ArtworkKind::Hero;
    if(hasIcon(id))return ArtworkKind::Icon;
    return ArtworkKind::Logo;
}

std::shared_lock<std::shared_mutex> SteamGridDbCache::tryLockArtworkRead() {
    return std::shared_lock<std::shared_mutex>(gArtworkMutex,std::try_to_lock);
}

std::string SteamGridDbCache::selectedPath(std::uint64_t id)const {
    std::lock_guard<std::recursive_mutex> guard(gMetadataMutex);
    if(!id)return {};
    Meta meta;
    const bool haveMeta=readMeta(metadataPath(id),meta);
    if(haveMeta&&meta.active=="system")return {};
    const std::string path=pathFor(id,selectedKind(id));
    if(!regular(path))return {};
    // Rendering/decoding lookups remain strictly read-only.
    return path;
}

std::uint64_t SteamGridDbCache::mappedGameId(std::uint64_t id)const {
    std::shared_lock<std::shared_mutex> artworkLock(gArtworkMutex);
    std::lock_guard<std::recursive_mutex> guard(gMetadataMutex);
    Meta meta;
    return readMeta(metadataPath(id),meta)?meta.gameId:0;
}
std::uint64_t SteamGridDbCache::mappedGameId(std::uint64_t id,
    const CacheStorageContext& storage)const {
    const auto snapshot=inspectTitle(id,storage);
    return snapshot.titleId==id?snapshot.gameId:0;
}

bool SteamGridDbCache::saveGameMapping(std::uint64_t id,std::uint64_t gameId,
    const std::string& name,const CacheStorageContext& storage) {
    if(!id||!gameId||!storage.valid()||!ensureTitleDirectory(id,storage))return false;
    std::shared_lock<std::shared_mutex> artworkLock(gArtworkMutex);
    std::lock_guard<std::recursive_mutex> guard(gMetadataMutex);
    if(!storage.current())return false;
    Meta meta;
    (void)readMeta(metadataPath(id),meta);
    meta.titleId=id;
    meta.gameId=gameId;
    meta.gameName=name;
    meta.lastAccess=static_cast<std::uint64_t>(std::time(nullptr));
    return writeMeta(metadataPath(id),meta,storage);
}

bool SteamGridDbCache::activateCachedArtwork(std::uint64_t id,ArtworkKind kind,
    const CacheStorageContext& storage) {
    if(!id||!storage.valid()||!storage.current())return false;
    std::shared_lock<std::shared_mutex> artworkLock(gArtworkMutex);
    if(!hasArtwork(id,kind))return false;
    std::lock_guard<std::recursive_mutex> guard(gMetadataMutex);
    if(!storage.current())return false;
    Meta meta;
    (void)readMeta(metadataPath(id),meta);
    meta.titleId=id;
    meta.active=kindKey(kind);
    meta.lastAccess=static_cast<std::uint64_t>(std::time(nullptr));
    return writeMeta(metadataPath(id),meta,storage);
}

bool SteamGridDbCache::saveArtworkFromFile(std::uint64_t id,ArtworkKind kind,
    const std::string& source,std::uint64_t gameId,std::uint64_t assetId,
    const std::string& name,const CacheStorageContext& storage,bool makeActive) {
    if(!id||source.empty()||!storage.valid()||!ensureTitleDirectory(id,storage))return false;
    std::unique_lock<std::shared_mutex> artworkLock(gArtworkMutex);
    if(!storage.current())return false;

    const std::string destination=pathFor(id,kind);
    const std::string temporary=uniqueTemporaryPath(destination,storage);
    const std::string backup=destination+".bak";
    const bool hadPrevious=regular(destination)||regular(backup);
    if(!copyToTemp(source,temporary,storage))return false;
    if(!storage.current())return false;
    if(!storage.replaceFile(storage.generation,temporary.c_str(),destination.c_str(),
                            backup.c_str(),true,storage.context)) {
        (void)removeIfCurrent(temporary,storage);
        return false;
    }

    bool metadataCommitted=false;
    {
        std::lock_guard<std::recursive_mutex> guard(gMetadataMutex);
        if(storage.current()) {
            Meta meta;
            (void)readMeta(metadataPath(id),meta);
            meta.titleId=id;
            if(gameId)meta.gameId=gameId;
            if(!name.empty())meta.gameName=name;
            if(kind==ArtworkKind::Hero){meta.hero=true;meta.heroId=assetId;}
            else if(kind==ArtworkKind::Grid){meta.grid=true;meta.gridId=assetId;}
            else if(kind==ArtworkKind::Logo){meta.logo=true;meta.logoId=assetId;}
            else {meta.icon=true;meta.iconId=assetId;}
            if(makeActive)meta.active=kindKey(kind);
            meta.lastAccess=static_cast<std::uint64_t>(std::time(nullptr));
            metadataCommitted=writeMeta(metadataPath(id),meta,storage);
        }
    }

    if(!metadataCommitted) {
        if(storage.current()) {
            if(hadPrevious)
                (void)storage.restoreBackup(storage.generation,destination.c_str(),
                    backup.c_str(),storage.context);
            else
                (void)storage.removeFile(storage.generation,destination.c_str(),storage.context);
        }
        return false;
    }

    // The pair is now committed. A failed cleanup only leaves an ignored,
    // recoverable backup; it must not turn a successful artwork save into
    // an apparent failure.
    (void)removeIfCurrent(backup,storage);
    return true;
}

bool SteamGridDbCache::clearArtwork(std::uint64_t id,ArtworkKind kind,
    const CacheStorageContext& storage) {
    std::unique_lock<std::shared_mutex> artworkLock(gArtworkMutex,std::try_to_lock);
    if(!artworkLock.owns_lock()||!id||!storage.valid()||!storage.current())return false;
    std::lock_guard<std::recursive_mutex> guard(gMetadataMutex);
    Meta meta;
    (void)readMeta(metadataPath(id),meta);

    if(kind==ArtworkKind::Hero){meta.hero=false;meta.heroId=0;}
    else if(kind==ArtworkKind::Grid){meta.grid=false;meta.gridId=0;}
    else if(kind==ArtworkKind::Logo){meta.logo=false;meta.logoId=0;}
    else {meta.icon=false;meta.iconId=0;}
    const bool anyArtwork=meta.hero||meta.grid||meta.logo||meta.icon;
    if(meta.active==kindKey(kind)) {
        if(meta.grid)meta.active="grid";
        else if(meta.hero)meta.active="hero";
        else if(meta.icon)meta.active="icon";
        else if(meta.logo)meta.active="logo";
        else meta.active="system";
    }
    meta.titleId=id;
    meta.lastAccess=static_cast<std::uint64_t>(std::time(nullptr));

    // Commit the inactive metadata first. If image deletion fails or the card
    // becomes unavailable, an orphan image is harmless; metadata never points
    // at a file that has already been removed.
    if(!writeMeta(metadataPath(id),meta,storage))return false;
    if(!storage.current())return false;
    const std::string path=pathFor(id,kind);
    if(!storage.removeFile(storage.generation,path.c_str(),storage.context))return false;
    if(!anyArtwork)
        return storage.removeFile(storage.generation,metadataPath(id).c_str(),storage.context);
    return true;
}

bool SteamGridDbCache::restoreSystemArtwork(std::uint64_t id,
    const CacheStorageContext& storage) {
    if(!id||!storage.valid()||!ensureTitleDirectory(id,storage))return false;
    std::lock_guard<std::recursive_mutex> guard(gMetadataMutex);
    if(!storage.current())return false;
    Meta meta;
    (void)readMeta(metadataPath(id),meta);
    meta.titleId=id;
    meta.active="system";
    meta.lastAccess=static_cast<std::uint64_t>(std::time(nullptr));
    return writeMeta(metadataPath(id),meta,storage);
}

SteamGridDbCache::CacheSizeSnapshot SteamGridDbCache::cacheBytes(
    const CacheStorageContext& storage)const {
    CacheSizeSnapshot snapshot;
    const auto scan=scanCacheFiles(kCacheRoot,storage);
    snapshot.visitedEntries=scan.visitedEntries;
    snapshot.complete=scan.complete;
    if(scan.complete)snapshot.bytes=scan.totalBytes;
    return snapshot;
}

SteamGridDbCache::PruneResult SteamGridDbCache::prune(std::uint64_t maximum,
    const std::vector<std::uint64_t>& installed,const CacheStorageContext& storage) {
    PruneResult result;
    if(!storage.valid()||!storage.current()||!ensureDirectories(storage))return result;

    // One bounded, generation-aware traversal produces both the byte total
    // and per-title sizes. Never prune from partial or stale accounting.
    const auto scan=scanCacheFiles(kCacheRoot,storage);
    result.visitedEntries=scan.visitedEntries;
    if(!scan.complete||!storage.current())return result;
    std::uint64_t total=scan.totalBytes;

    std::unordered_set<std::uint64_t> keep(installed.begin(),installed.end());
    struct Entry {
        std::uint64_t titleId{0},bytes{0},stamp{0};
        std::string path;
    };
    std::vector<Entry> entries;
    entries.reserve(scan.bytesByTitle.size());
    for(const auto& item:scan.bytesByTitle) {
        if(!storage.current()) {
            result.bytesRemaining=total;
            return result;
        }
        const auto path=titleDirectory(item.first);
        Meta meta;
        const std::uint64_t lastUsed=readMeta(metadataPath(item.first),meta)&&meta.lastAccess
            ?meta.lastAccess:stampOf(path);
        entries.push_back({item.first,item.second,lastUsed,path});
    }
    std::sort(entries.begin(),entries.end(),[](const Entry& left,const Entry& right) {
        return left.stamp<right.stamp;
    });

    bool allMutationsCompleted=true;
    auto removeTitle=[&](const Entry& entry) {
        if(!storage.current()) {
            allMutationsCompleted=false;
            return false;
        }
        std::unique_lock<std::shared_mutex> artworkLock(gArtworkMutex,std::try_to_lock);
        if(!artworkLock.owns_lock()) {
            ++result.deferredTitles;
            allMutationsCompleted=false;
            return false;
        }
        if(!storage.removeTree(storage.generation,entry.path.c_str(),storage.context)) {
            ++result.deferredTitles;
            allMutationsCompleted=false;
            return false;
        }
        total-=std::min(total,entry.bytes);
        ++result.removedTitles;
        return true;
    };

    for(const auto& entry:entries) {
        if(!storage.current()) {
            allMutationsCompleted=false;
            break;
        }
        if(keep.find(entry.titleId)==keep.end())
            (void)removeTitle(entry);
    }
    if(storage.current()&&total>maximum) {
        for(const auto& entry:entries) {
            if(total<=maximum||!storage.current())break;
            if(keep.find(entry.titleId)!=keep.end())
                (void)removeTitle(entry);
        }
    }
    result.bytesRemaining=total;
    result.complete=allMutationsCompleted&&storage.current()&&result.deferredTitles==0;
    return result;
}

} // namespace desknx::steamgriddb
