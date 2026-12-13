#pragma once

#include "../include/desknx/Model.hpp"
#include <cstdint>
#include <cstddef>
#include <vector>

namespace desknx::catalog {

struct ScanResult {
    std::vector<desknx::model::Candidate> items;
    bool truncated{false};
    bool fromCache{false};
    bool complete{false};
    bool cancelled{false};
    bool nsAvailable{false};
    std::uint32_t nsErrorCode{0};
    std::size_t gameCount{0};
    std::size_t nroCount{0};
};

using ProgressCallback = void (*)(const ScanResult& snapshot, void* context);
using CancelCallback = bool (*)(void* context);
// Initialize the system firmware version and NS/account services once during
// process startup, before any catalogue worker thread is created.
bool InitializeServices(std::uint32_t& nsErrorCode);
// Reopens only NS from the catalogue worker; account sessions remain alive.
bool RefreshNsService(std::uint32_t& nsErrorCode);
void ShutdownServices();
ScanResult Scan(ProgressCallback progress = nullptr, void* context = nullptr,
                bool forceRefresh = false,CancelCallback cancel = nullptr,
                void* cancelContext = nullptr);

} // namespace desknx::catalog
