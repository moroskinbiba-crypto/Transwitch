#include <desknx/StorageControlPlane.hpp>

#include <cassert>
#include <cstdint>

int main() {
    using namespace desknx::storage;

    ControlPlane control;
    assert(!control.mounted());
    assert(control.mountGeneration() == 0);
    assert(control.beginCommit(100).status == CommitBeginStatus::Unavailable);

    control.setMounted(true);
    assert(control.mounted());
    assert(control.mountGeneration() == 1);
    assert(control.matchesGeneration(1));
    assert(!control.matchesGeneration(0));
    assert(control.beginCommitForGeneration(99,0).status ==
           CommitBeginStatus::StaleGeneration);
    assert(!control.commitInFlight());

    const auto first = control.beginCommitForGeneration(100,1);
    assert(first.status == CommitBeginStatus::Acquired);
    assert(first.lease.valid);
    assert(control.commitInFlight());
    assert(control.beginCommit(101).status == CommitBeginStatus::Busy);
    assert(control.finishCommit(first.lease, true, 102) ==
           CommitFinishStatus::Accepted);
    assert(!control.commitInFlight());
    assert(control.consecutiveFailures() == 0);
    assert(!control.retryPending());

    // A failed durability boundary enters a bounded exponential backoff.
    const auto failed = control.beginCommit(200);
    assert(failed.status == CommitBeginStatus::Acquired);
    assert(control.finishCommit(failed.lease, false, 200) ==
           CommitFinishStatus::Accepted);
    assert(control.consecutiveFailures() == 1);
    assert(control.retryPending());
    assert(control.retryAt() == 450);
    assert(ControlPlane::retryDelayMs(1) == 250);
    assert(ControlPlane::retryDelayMs(2) == 500);
    assert(ControlPlane::retryDelayMs(3) == 1000);
    assert(ControlPlane::retryDelayMs(100) == ControlPlane::RetryMaxMs);
    assert(control.beginCommit(449).status == CommitBeginStatus::Backoff);

    // A successful retry clears the backoff state.
    const auto recovered = control.beginCommit(450);
    assert(recovered.status == CommitBeginStatus::Acquired);
    assert(control.finishCommit(recovered.lease, true, 451) ==
           CommitFinishStatus::Accepted);

    ControlPlane successAfterRetry;
    successAfterRetry.setMounted(true);
    const auto failOnce = successAfterRetry.beginCommit(0);
    assert(failOnce.status == CommitBeginStatus::Acquired);
    assert(successAfterRetry.finishCommit(failOnce.lease, false, 0) ==
           CommitFinishStatus::Accepted);
    const auto retryLease = successAfterRetry.beginCommit(250);
    assert(retryLease.status == CommitBeginStatus::Acquired);
    assert(successAfterRetry.finishCommit(retryLease.lease, true, 251) ==
           CommitFinishStatus::Accepted);
    assert(successAfterRetry.consecutiveFailures() == 0);
    assert(!successAfterRetry.retryPending());

    // An SD removal/remount invalidates any in-flight lease from the old card.
    const auto stale = control.beginCommit(500);
    assert(stale.status == CommitBeginStatus::Acquired);
    control.setMounted(false);
    assert(!control.mounted());
    assert(control.mountGeneration() == 2);
    assert(control.finishCommit(stale.lease, true, 501) ==
           CommitFinishStatus::StaleLease);
    control.setMounted(true);
    assert(control.mountGeneration() == 3);
    assert(!control.matchesGeneration(1));
    assert(control.matchesGeneration(3));
    assert(control.beginCommitForGeneration(500,1).status ==
           CommitBeginStatus::StaleGeneration);
    const auto fresh = control.beginCommitForGeneration(500,3);
    assert(fresh.status == CommitBeginStatus::Acquired);
    assert(control.finishCommit(fresh.lease, true, 501) ==
           CommitFinishStatus::Accepted);

    // A single SD probe failure is transient. A later successful probe resets
    // the counter; two consecutive failures latch the mount unavailable.
    ControlPlane probe;
    probe.setMounted(true);
    assert(probe.mountGeneration() == 1);
    assert(!probe.observeMountProbe(false));
    assert(probe.mounted());
    assert(probe.consecutiveProbeFailures() == 1);
    assert(!probe.observeMountProbe(true));
    assert(probe.mounted());
    assert(probe.consecutiveProbeFailures() == 0);
    assert(!probe.observeMountProbe(false));
    assert(probe.consecutiveProbeFailures() == 1);
    assert(probe.observeMountProbe(false));
    assert(!probe.mounted());
    assert(probe.mountGeneration() == 2);
    assert(probe.consecutiveProbeFailures() == 0);
    // A later successful statvfs result cannot silently re-enable SD access.
    assert(!probe.observeMountProbe(true));
    assert(!probe.mounted());
    assert(probe.mountGeneration() == 2);
    // Re-enabling requires an explicit coordinated mount transition.
    probe.setMounted(true);
    assert(probe.mounted());
    assert(probe.mountGeneration() == 3);
    assert(probe.consecutiveProbeFailures() == 0);

    // Wrap-safe deadlines also apply when the clock rolls over uint32_t.
    ControlPlane wrap;
    wrap.setMounted(true);
    const auto lease = wrap.beginCommit(0xFFFFFF00u);
    assert(lease.status == CommitBeginStatus::Acquired);
    assert(wrap.finishCommit(lease.lease, false, 0xFFFFFF00u) ==
           CommitFinishStatus::Accepted);
    assert(wrap.beginCommit(0xFFFFFF00u + 249u).status ==
           CommitBeginStatus::Backoff);
    assert(wrap.beginCommit(0xFFFFFF00u + 250u).status ==
           CommitBeginStatus::Acquired);

    return 0;
}
