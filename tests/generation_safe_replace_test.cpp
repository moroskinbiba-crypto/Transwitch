#include <desknx/GenerationSafeReplace.hpp>
#include <cassert>
#include <cerrno>
#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <sys/stat.h>
namespace {
struct FakeFileSystem {
    std::map<std::string,std::string> files;
    int renameCalls{0},failRenameCall{0},secondFailRenameCall{0};
    int removeCalls{0};
};
int fakeStat(void* context,const char* path,struct stat* out) {
    auto& fs=*static_cast<FakeFileSystem*>(context);
    const auto found=fs.files.find(path);
    if(found==fs.files.end()){errno=ENOENT;return -1;}
    *out={};out->st_mode=S_IFREG;out->st_size=static_cast<off_t>(found->second.size());return 0;
}
int fakeRemove(void* context,const char* path) {
    auto& fs=*static_cast<FakeFileSystem*>(context);
    ++fs.removeCalls;
    if(fs.files.erase(path)==0){errno=ENOENT;return -1;}return 0;
}
int fakeRename(void* context,const char* from,const char* to) {
    auto& fs=*static_cast<FakeFileSystem*>(context);++fs.renameCalls;
    if(fs.renameCalls==fs.failRenameCall||fs.renameCalls==fs.secondFailRenameCall){errno=EIO;return -1;}
    const auto source=fs.files.find(from);
    if(source==fs.files.end()){errno=ENOENT;return -1;}
    const std::string payload=source->second;fs.files.erase(source);fs.files[to]=payload;return 0;
}
desknx::safeio::ReplaceOperations operations(FakeFileSystem& fs){return {&fs,fakeStat,fakeRemove,fakeRename};}
}
int main(){
    using namespace desknx::storage;
    ControlPlane staleControl;staleControl.setMounted(true);
    FakeFileSystem staleFs;staleFs.files["cache.tmp.g0.scan1"]="new";staleFs.files["cache.tsv"]="old";
    auto stale=replaceFileForGeneration(staleControl,100,101,0,"cache.tmp.g0.scan1","cache.tsv","cache.bak",false,operations(staleFs));
    assert(stale.beginStatus==CommitBeginStatus::StaleGeneration&&!stale.attempted&&!stale.success);
    assert(staleFs.renameCalls==0&&staleFs.files.at("cache.tsv")=="old");
    assert(staleControl.mountGeneration()==1&&!staleControl.commitInFlight());

    ControlPlane successControl;successControl.setMounted(true);const auto generation=successControl.mountGeneration();
    FakeFileSystem successFs;successFs.files["cache.tmp.g1.scan2"]="new";successFs.files["cache.tsv"]="old";
    auto success=replaceFileForGeneration(successControl,200,201,generation,"cache.tmp.g1.scan2","cache.tsv","cache.bak",true,operations(successFs));
    assert(success.beginStatus==CommitBeginStatus::Acquired&&success.replaceStatus==desknx::safeio::ReplaceStatus::Success);
    assert(success.finishStatus==CommitFinishStatus::Accepted&&success.success&&!successControl.commitInFlight());
    assert(successFs.files.at("cache.tsv")=="new"&&successFs.files.at("cache.bak")=="old");
    assert(successFs.files.find("cache.tmp.g1.scan2")==successFs.files.end());

    ControlPlane compactControl;compactControl.setMounted(true);
    FakeFileSystem compactFs;compactFs.files["cache.tmp.g1.scan3"]="newer";compactFs.files["cache.tsv"]="new";
    auto compact=replaceFileForGeneration(compactControl,300,301,compactControl.mountGeneration(),"cache.tmp.g1.scan3","cache.tsv","cache.bak",false,operations(compactFs));
    assert(compact.success&&compactFs.files.at("cache.tsv")=="newer");
    assert(compactFs.files.find("cache.bak")==compactFs.files.end());

    ControlPlane failedControl;failedControl.setMounted(true);
    FakeFileSystem failedFs;failedFs.files["cache.tmp.g1.scan4"]="new";failedFs.files["cache.tsv"]="old";failedFs.failRenameCall=2;
    auto failed=replaceFileForGeneration(failedControl,400,401,failedControl.mountGeneration(),"cache.tmp.g1.scan4","cache.tsv","cache.bak",true,operations(failedFs));
    assert(failed.attempted&&!failed.success&&failed.replaceStatus==desknx::safeio::ReplaceStatus::Failed);
    assert(failed.finishStatus==CommitFinishStatus::Accepted&&failedFs.files.at("cache.tsv")=="old");
    assert(failedFs.files.find("cache.bak")==failedFs.files.end());
    assert(failedControl.consecutiveFailures()==1&&failedControl.retryPending()&&!failedControl.commitInFlight());

    ControlPlane rollbackControl;rollbackControl.setMounted(true);
    FakeFileSystem rollbackFs;rollbackFs.files["cache.tmp.g1.scan5"]="new";rollbackFs.files["cache.tsv"]="old";
    rollbackFs.failRenameCall=2;rollbackFs.secondFailRenameCall=3;
    auto rollback=replaceFileForGeneration(rollbackControl,500,501,rollbackControl.mountGeneration(),"cache.tmp.g1.scan5","cache.tsv","cache.bak",true,operations(rollbackFs));
    assert(!rollback.success&&rollback.replaceStatus==desknx::safeio::ReplaceStatus::RollbackFailed);
    assert(rollbackFs.files.find("cache.tsv")==rollbackFs.files.end()&&rollbackFs.files.at("cache.bak")=="old");
    assert(!rollbackControl.commitInFlight());

    // Stale generations cannot remove even disposable preview files.
    ControlPlane staleRemoveControl;staleRemoveControl.setMounted(true);
    FakeFileSystem staleRemoveFs;staleRemoveFs.files["preview.tmp"]="old-preview";
    auto staleRemove=removeFileForGeneration(staleRemoveControl,600,601,0,
        "preview.tmp",operations(staleRemoveFs));
    assert(staleRemove.beginStatus==CommitBeginStatus::StaleGeneration);
    assert(!staleRemove.attempted&&!staleRemove.success);
    assert(staleRemoveFs.removeCalls==0&&staleRemoveFs.files.count("preview.tmp")==1);

    // Cleanup is idempotent when a preview has already disappeared.
    ControlPlane removeControl;removeControl.setMounted(true);
    FakeFileSystem removeFs;removeFs.files["preview.tmp"]="preview";
    auto removed=removeFileForGeneration(removeControl,700,701,
        removeControl.mountGeneration(),"preview.tmp",operations(removeFs));
    assert(removed.attempted&&removed.success);
    assert(removeFs.removeCalls==1&&removeFs.files.count("preview.tmp")==0);
    auto alreadyGone=removeFileForGeneration(removeControl,702,703,
        removeControl.mountGeneration(),"preview.tmp",operations(removeFs));
    assert(alreadyGone.success&&removeFs.removeCalls==1);
    assert(!removeControl.commitInFlight());

    // An actual filesystem error fails closed and feeds retry backoff.
    ControlPlane removeFailedControl;removeFailedControl.setMounted(true);
    FakeFileSystem removeFailedFs;removeFailedFs.files["preview.tmp"]="preview";
    removeFailedFs.failRenameCall=0;
    auto removeFailedOps=operations(removeFailedFs);
    removeFailedOps.removePath=[](void* context,const char*) {
        (void)context;errno=EIO;return -1;
    };
    auto removeFailed=removeFileForGeneration(removeFailedControl,800,801,
        removeFailedControl.mountGeneration(),"preview.tmp",removeFailedOps);
    assert(!removeFailed.success&&removeFailed.finishStatus==CommitFinishStatus::Accepted);
    assert(removeFailedControl.consecutiveFailures()==1&&removeFailedControl.retryPending());
    assert(!removeFailedControl.commitInFlight());

    // Multi-file artwork rollback restores the previous bytes through its
    // own generation lease; a stale request must not touch the new mount.
    ControlPlane restoreControl;restoreControl.setMounted(true);
    FakeFileSystem restoreFs;
    restoreFs.files["artwork.img"]="new-artwork";
    restoreFs.files["artwork.img.bak"]="previous-artwork";
    auto restore=restoreBackupForGeneration(restoreControl,850,851,
        restoreControl.mountGeneration(),"artwork.img","artwork.img.bak",operations(restoreFs));
    assert(restore.attempted&&restore.success);
    assert(restoreFs.files.at("artwork.img")=="previous-artwork");
    assert(restoreFs.files.count("artwork.img.bak")==0);

    ControlPlane staleRestoreControl;staleRestoreControl.setMounted(true);
    FakeFileSystem staleRestoreFs;
    staleRestoreFs.files["artwork.img"]="new-artwork";
    staleRestoreFs.files["artwork.img.bak"]="previous-artwork";
    auto staleRestore=restoreBackupForGeneration(staleRestoreControl,860,861,0,
        "artwork.img","artwork.img.bak",operations(staleRestoreFs));
    assert(staleRestore.beginStatus==CommitBeginStatus::StaleGeneration);
    assert(!staleRestore.attempted&&!staleRestore.success);
    assert(staleRestoreFs.files.at("artwork.img")=="new-artwork");
    assert(staleRestoreFs.files.at("artwork.img.bak")=="previous-artwork");

    ControlPlane failedRestoreControl;failedRestoreControl.setMounted(true);
    FakeFileSystem failedRestoreFs;
    failedRestoreFs.files["artwork.img"]="new-artwork";
    failedRestoreFs.files["artwork.img.bak"]="recoverable-artwork";
    failedRestoreFs.failRenameCall=1;
    auto failedRestore=restoreBackupForGeneration(failedRestoreControl,870,871,
        failedRestoreControl.mountGeneration(),"artwork.img","artwork.img.bak",
        operations(failedRestoreFs));
    assert(!failedRestore.success);
    assert(failedRestoreFs.files.count("artwork.img")==0);
    assert(failedRestoreFs.files.at("artwork.img.bak")=="recoverable-artwork");
    assert(failedRestoreControl.consecutiveFailures()==1&&failedRestoreControl.retryPending());
    assert(!failedRestoreControl.commitInFlight());

    // Directory mutations use the same expected-generation lease as files.
    const std::string directoryPath="/tmp/desknx-generation-safe-mutation-test";
    std::error_code directoryError;
    std::filesystem::remove_all(directoryPath,directoryError);
    ControlPlane directoryControl;directoryControl.setMounted(true);
    const auto directoryGeneration=directoryControl.mountGeneration();
    const auto created=createDirectoriesForGeneration(directoryControl,900,901,
        directoryGeneration,directoryPath.c_str());
    assert(created.attempted&&created.success);
    assert(std::filesystem::is_directory(directoryPath));
    const auto treeRemoved=removeTreeForGeneration(directoryControl,902,903,
        directoryGeneration,directoryPath.c_str());
    assert(treeRemoved.attempted&&treeRemoved.success);
    assert(!std::filesystem::exists(directoryPath));

    // A generation change prevents late mkdir/remove requests from touching
    // whichever card is mounted now.
    directoryControl.setMounted(false);
    directoryControl.setMounted(true);
    const auto staleDirectory=createDirectoriesForGeneration(directoryControl,904,905,
        directoryGeneration,directoryPath.c_str());
    assert(staleDirectory.beginStatus==CommitBeginStatus::StaleGeneration);
    assert(!staleDirectory.attempted&&!std::filesystem::exists(directoryPath));

    std::filesystem::remove_all(directoryPath,directoryError);
    return 0;
}
