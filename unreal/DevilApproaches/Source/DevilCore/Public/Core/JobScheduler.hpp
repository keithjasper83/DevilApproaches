#pragma once
#include "Core/CoreTypes.hpp"
#include <cstdint>
#include <functional>
#include <map>
#include <vector>

namespace devil::core {

using JobId = uint64_t;

enum class JobKind : uint8_t {
    Dig = 0,
    Claim,
    Fortify,
    Haul,
    BuildRoom,
    TendPen,
    Research,
    Train,
    Guard,
    Deposit
};

enum class JobState : uint8_t {
    Queued = 0,
    Assigned,
    Completed,
    Cancelled
};

struct JobRecord {
    JobId id = 0;
    JobKind kind = JobKind::Dig;
    FactionId owner = FactionId::Player;
    int32_t priority = 0; // higher executes first; FIFO on ties
    TileCoord target{0, 0};
    RoomId roomId = 0;
    int64_t requiredWork = 1000;
    int64_t progress = 0;
    EntityId assignedWorker = 0;
    JobState state = JobState::Queued;
};

class DEVILCORE_API JobScheduler {
public:
    JobId enqueue(JobKind kind, FactionId owner, int32_t priority,
                  TileCoord target, RoomId roomId = 0, int64_t requiredWork = 1000);

    // Assigns the highest-priority compatible queued job to workerId.
    // Returns 0 if no matching job exists or worker already holds an active job.
    JobId assignNextJob(EntityId workerId, FactionId owner,
                        const std::vector<JobKind>& allowedKinds = {});
    // Preemption returns unfinished work to the queue with progress intact.
    JobId assignNextJob(EntityId workerId, FactionId owner,
                        const std::vector<JobKind>& allowedKinds,
                        const std::function<bool(const JobRecord&)>& canAssign,
                        bool preemptLowerPriority = false);

    // Advances work on an assigned job; transitions to Completed when progress >= requiredWork.
    bool advanceJob(JobId jobId, EntityId workerId, int64_t workAmount);

    // Releases any active job assigned to workerId back to Queued.
    bool releaseWorker(EntityId workerId);

    // Cancels a queued or assigned job.
    bool cancelJob(JobId jobId);

    const JobRecord* getJob(JobId id) const noexcept;
    JobId activeJobForWorker(EntityId workerId) const noexcept;
    bool hasActiveJobAt(TileCoord target) const noexcept;
    size_t countByState(JobState state) const noexcept;
    size_t totalJobs() const noexcept { return jobs_.size(); }

    const std::map<JobId, JobRecord>& allJobs() const noexcept { return jobs_; }
    const std::map<EntityId, JobId>& workerAssignments() const noexcept { return workerAssignments_; }
    JobId nextJobId() const noexcept { return nextJobId_; }
    void restoreState(const std::map<JobId, JobRecord>& jobs,
                      const std::map<EntityId, JobId>& workerAssignments,
                      JobId nextJobId);

    bool verifyInvariants() const noexcept;

private:
    std::map<JobId, JobRecord> jobs_;
    std::map<EntityId, JobId> workerAssignments_;
    JobId nextJobId_ = 1;
};

} // namespace devil::core
