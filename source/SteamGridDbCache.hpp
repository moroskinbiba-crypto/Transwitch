#pragma once
#include <cstdint>
#include <string>
#include <shared_mutex>
#include <vector>
namespace desknx::steamgriddb {
struct CacheStorageContext {
 std::uint64_t expectedGeneration{0},operationSequence{0};
 void* callbackContext{nullptr};
 bool (*isCurrent)(std::uint64_t,void*){nullptr};
 bool (*replaceFile)(std::uint64_t,const char*,const char*,const char*,bool,void*){nullptr};
 bool (*removeFile)(std::uint64_t,const char*,void*){nullptr};
 bool (*createDirectories)(std::uint64_t,const char*,void*){nullptr};
 bool (*removeDirectoryTree)(std::uint64_t,const char*,void*){nullptr};
 bool valid()const noexcept {
  return expectedGeneration!=0&&operationSequence!=0&&isCurrent&&replaceFile&&
      removeFile&&createDirectories&&removeDirectoryTree;
 }
};
using CacheStorageContextProvider=bool (*)(CacheStorageContext&,void*);
class SteamGridDbCache {
public:
 enum class ArtworkKind { Hero,Grid,Logo,Icon };
 static constexpr const char* kCacheRoot="sdmc:/switch/DeskNX/steamgriddb";
 static constexpr std::uint64_t kDefaultMaximumBytes=256u*1024u*1024u;
 bool ensureDirectories(const CacheStorageContext& storage);
 static std::string titleDirectory(std::uint64_t id);
 static std::string heroPath(std::uint64_t id);
 static std::string gridPath(std::uint64_t id);
 static std::string logoPath(std::uint64_t id);
 static std::string iconPath(std::uint64_t id);
 static std::string metadataPath(std::uint64_t id);
 static std::string pathFor(std::uint64_t id,ArtworkKind kind);
 bool hasArtwork(std::uint64_t id,ArtworkKind kind)const;
 bool hasHero(std::uint64_t id)const;
 bool hasGrid(std::uint64_t id)const;
 bool hasLogo(std::uint64_t id)const;
 bool hasIcon(std::uint64_t id)const;
 std::string selectedPath(std::uint64_t id)const;
 // Non-blocking lease held by the icon decoder while opening/decoding cached artwork.
 static std::shared_lock<std::shared_mutex> tryLockArtworkRead();
 ArtworkKind selectedKind(std::uint64_t id)const;
 std::uint64_t mappedGameId(std::uint64_t id)const;
 bool saveGameMapping(std::uint64_t titleId,std::uint64_t gameId,const std::string& gameName,const CacheStorageContext& storage);
 bool activateCachedArtwork(std::uint64_t titleId,ArtworkKind kind,const CacheStorageContext& storage);
 bool saveArtworkFromFile(std::uint64_t titleId,ArtworkKind kind,const std::string& sourceFile,
                          std::uint64_t gameId,std::uint64_t assetId,const std::string& gameName,
                          bool makeActive,const CacheStorageContext& storage);
 bool clearArtwork(std::uint64_t titleId,ArtworkKind kind,const CacheStorageContext& storage);
 bool restoreSystemArtwork(std::uint64_t titleId,const CacheStorageContext& storage);
 bool removeTemporaryFile(const std::string& path,const CacheStorageContext& storage);
 std::uint64_t cacheBytes()const;
 std::uint64_t prune(std::uint64_t maximumBytes,const std::vector<std::uint64_t>& installedTitleIds,const CacheStorageContext& storage);
private:
 static const char* kindKey(ArtworkKind kind);
};
} // namespace desknx::steamgriddb
