#pragma once
#include "StorageControlPlane.hpp"
#include <desknx/SafeReplace.hpp>
#include <cstdint>
namespace desknx::storage {
// Caller holds the mount-transition mutex for this entire operation.
struct GenerationReplaceResult {
    CommitBeginStatus beginStatus{CommitBeginStatus::Unavailable};
    safeio::ReplaceStatus replaceStatus{safeio::ReplaceStatus::Failed};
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
} // namespace desknx::storage
