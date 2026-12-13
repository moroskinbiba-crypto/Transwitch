#pragma once
#include "StorageControlPlane.hpp"
#include <desknx/SafeReplace.hpp>
#include <cstdint>
#include <filesystem>
namespace desknx::storage {
// Caller holds the mount-transition mutex for this entire operation.
struct GenerationReplaceResult {
    CommitBeginStatus beginStatus{CommitBeginStatus::Unavailable};
    safeio::ReplaceStatus replaceStatus{safeio::ReplaceStatus::Failed};
    CommitFinishStatus finishStatus{CommitFinishStatus::InvalidLease};
    bool attempted{false};
    bool success{false};
};
struct GenerationRemoveResult {
    CommitBeginStatus beginStatus{CommitBeginStatus::Unavailable};
    CommitFinishStatus finishStatus{CommitFinishStatus::InvalidLease};
    bool attempted{false};
    bool success{false};
};
inline GenerationReplaceResult replaceFileForGeneration(
    ControlPlane& control, std::uint32_t beginNow, std::uint32_t finishNow,
    std::uint64_t expectedGeneration, const char* temporary,
    const char* destination, const char* backup, bool keepBackupOnSuccess,
    const safeio::ReplaceOperations& operations =
        safeio::defaultReplaceOperations()) noexcept {
    GenerationReplaceResult result{};
    const auto begin=control.beginCommitForGeneration(beginNow,expectedGeneration);
    result.beginStatus=begin.status;
    if(begin.status!=CommitBeginStatus::Acquired)return result;
    result.attempted=true;
    result.replaceStatus=safeio::replaceFilePreservingOnFailureWithOps(
        temporary,destination,backup,operations,keepBackupOnSuccess);
    const bool replaced=result.replaceStatus==safeio::ReplaceStatus::Success;
    result.finishStatus=control.finishCommit(begin.lease,replaced,finishNow);
    result.success=replaced&&result.finishStatus==CommitFinishStatus::Accepted;
    return result;
}

// Idempotent removal for disposable cache files. The caller must hold the
// mount-transition mutex, just as for replacement, so a stale worker cannot
// delete a path on a later SD mount.
inline GenerationRemoveResult removeFileForGeneration(
    ControlPlane& control,std::uint32_t beginNow,std::uint32_t finishNow,
    std::uint64_t expectedGeneration,const char* path,
    const safeio::ReplaceOperations& operations =
        safeio::defaultReplaceOperations()) noexcept {
    GenerationRemoveResult result{};
    const auto begin=control.beginCommitForGeneration(beginNow,expectedGeneration);
    result.beginStatus=begin.status;
    if(begin.status!=CommitBeginStatus::Acquired)return result;
    result.attempted=true;

    bool removed=false;
    if(path&&path[0]&&operations.statPath&&operations.removePath) {
        struct stat st{};
        if(operations.statPath(operations.context,path,&st)==0) {
            removed=operations.removePath(operations.context,path)==0;
        } else {
            removed=errno==ENOENT;
        }
    }

    result.finishStatus=control.finishCommit(begin.lease,removed,finishNow);
    result.success=removed&&result.finishStatus==CommitFinishStatus::Accepted;
    return result;
}

struct GenerationMutationResult {
    CommitBeginStatus beginStatus{CommitBeginStatus::Unavailable};
    CommitFinishStatus finishStatus{CommitFinishStatus::InvalidLease};
    bool attempted{false};
    bool success{false};
};

// Directory creation/removal is a storage mutation too. Keep it under the same
// mount-generation lease as file publication instead of relying on a check
// performed before the filesystem call.
inline GenerationMutationResult createDirectoriesForGeneration(
    ControlPlane& control,std::uint32_t beginNow,std::uint32_t finishNow,
    std::uint64_t expectedGeneration,const char* path) noexcept {
    GenerationMutationResult result{};
    const auto begin=control.beginCommitForGeneration(beginNow,expectedGeneration);
    result.beginStatus=begin.status;
    if(begin.status!=CommitBeginStatus::Acquired)return result;
    result.attempted=true;
    std::error_code ec;
    if(path&&path[0]) {
        std::filesystem::create_directories(path,ec);
        if(!ec) {
            const bool exists=std::filesystem::is_directory(path,ec);
            result.success=exists&&!ec;
        }
    }
    result.finishStatus=control.finishCommit(begin.lease,result.success,finishNow);
    result.success=result.success&&result.finishStatus==CommitFinishStatus::Accepted;
    return result;
}

inline GenerationMutationResult removeTreeForGeneration(
    ControlPlane& control,std::uint32_t beginNow,std::uint32_t finishNow,
    std::uint64_t expectedGeneration,const char* path) noexcept {
    GenerationMutationResult result{};
    const auto begin=control.beginCommitForGeneration(beginNow,expectedGeneration);
    result.beginStatus=begin.status;
    if(begin.status!=CommitBeginStatus::Acquired)return result;
    result.attempted=true;
    std::error_code ec;
    if(path&&path[0]) {
        (void)std::filesystem::remove_all(path,ec);
        result.success=!ec;
    }
    result.finishStatus=control.finishCommit(begin.lease,result.success,finishNow);
    result.success=result.success&&result.finishStatus==CommitFinishStatus::Accepted;
    return result;
}

// Roll back a just-published cache file after a later file in a small
// multi-file transaction failed. The old file remains at backup if recovery
// itself fails, so a failed rollback is never silently destructive.
inline GenerationRemoveResult restoreBackupForGeneration(
    ControlPlane& control,std::uint32_t beginNow,std::uint32_t finishNow,
    std::uint64_t expectedGeneration,const char* destination,const char* backup,
    const safeio::ReplaceOperations& operations =
        safeio::defaultReplaceOperations()) noexcept {
    GenerationRemoveResult result{};
    const auto begin=control.beginCommitForGeneration(beginNow,expectedGeneration);
    result.beginStatus=begin.status;
    if(begin.status!=CommitBeginStatus::Acquired)return result;
    result.attempted=true;
    bool restored=false;
    if(destination&&destination[0]&&backup&&backup[0]&&
       operations.statPath&&operations.removePath&&operations.renamePath) {
        struct stat backupStat{};
        if(operations.statPath(operations.context,backup,&backupStat)==0) {
            struct stat destinationStat{};
            if(operations.statPath(operations.context,destination,&destinationStat)==0) {
                if(operations.removePath(operations.context,destination)==0)
                    restored=operations.renamePath(operations.context,backup,destination)==0;
            } else if(errno==ENOENT) {
                restored=operations.renamePath(operations.context,backup,destination)==0;
            }
        }
    }
    result.success=restored;
    result.finishStatus=control.finishCommit(begin.lease,restored,finishNow);
    result.success=restored&&result.finishStatus==CommitFinishStatus::Accepted;
    return result;
}


inline GenerationMutationResult moveFileToBackupForGeneration(
    ControlPlane& control,std::uint32_t beginNow,std::uint32_t finishNow,
    std::uint64_t expectedGeneration,const char* source,const char* backup,
    const safeio::ReplaceOperations& operations =
        safeio::defaultReplaceOperations()) noexcept {
    GenerationMutationResult result{};
    const auto begin=control.beginCommitForGeneration(beginNow,expectedGeneration);
    result.beginStatus=begin.status;
    if(begin.status!=CommitBeginStatus::Acquired)return result;
    result.attempted=true;
    bool moved=false;
    if(source&&source[0]&&backup&&backup[0]&&
       operations.statPath&&operations.removePath&&operations.renamePath) {
        struct stat sourceStat{};
        if(operations.statPath(operations.context,source,&sourceStat)==0) {
            struct stat backupStat{};
            if(operations.statPath(operations.context,backup,&backupStat)==0) {
                if(operations.removePath(operations.context,backup)==0)
                    moved=operations.renamePath(operations.context,source,backup)==0;
            } else if(errno==ENOENT) {
                moved=operations.renamePath(operations.context,source,backup)==0;
            }
        } else {
            moved=errno==ENOENT;
        }
    }
    result.success=moved;
    result.finishStatus=control.finishCommit(begin.lease,moved,finishNow);
    result.success=moved&&result.finishStatus==CommitFinishStatus::Accepted;
    return result;
}

} // namespace desknx::storage
