#include "Core/JobScheduler.hpp"
#include <algorithm>

namespace devil::core {

JobId JobScheduler::enqueue(JobKind kind, FactionId owner, int32_t priority,
                            TileCoord target, RoomId roomId, int64_t requiredWork) {
    if (requiredWork <= 0) requiredWork = 1;
    const JobId id = nextJobId_++;
    JobRecord rec;
    rec.id = id;
    rec.kind = kind;
    rec.owner = owner;
    rec.priority = priority;
    rec.target = target;
    rec.roomId = roomId;
    rec.requiredWork = requiredWork;
    rec.progress = 0;
    rec.assignedWorker = 0;
    rec.state = JobState::Queued;
    jobs_.emplace(id, rec);
    return id;
}

JobId JobScheduler::assignNextJob(EntityId workerId, FactionId owner,
                                  const std::vector<JobKind>& allowedKinds) {
    return assignNextJob(workerId, owner, allowedKinds, {});
}

JobId JobScheduler::assignNextJob(EntityId workerId, FactionId owner,
                                  const std::vector<JobKind>& allowedKinds,
                                  const std::function<bool(const JobRecord&)>& canAssign,
                                  bool preemptLowerPriority) {
    if (workerId == 0) return 0;
    const JobRecord* active = getJob(activeJobForWorker(workerId));
    if (active && !preemptLowerPriority) return 0;

    JobRecord* best = nullptr;
    for (auto& [id, job] : jobs_) {
        if (job.state != JobState::Queued) continue;
        if (job.owner != owner) continue;
        if (active && job.priority <= active->priority) continue;
        if (!allowedKinds.empty() &&
            std::find(allowedKinds.begin(), allowedKinds.end(), job.kind) == allowedKinds.end()) {
            continue;
        }
        if (canAssign && !canAssign(job)) {
            continue;
        }
        if (!best || job.priority > best->priority ||
            (job.priority == best->priority && job.id < best->id)) {
            best = &job;
        }
    }

    if (!best) return 0;
    if (active) releaseWorker(workerId);
    best->state = JobState::Assigned;
    best->assignedWorker = workerId;
    workerAssignments_[workerId] = best->id;
    return best->id;
}

bool JobScheduler::advanceJob(JobId jobId, EntityId workerId, int64_t workAmount) {
    if (workAmount <= 0) return false;
    auto it = jobs_.find(jobId);
    if (it == jobs_.end()) return false;
    JobRecord& job = it->second;
    if (job.state != JobState::Assigned || job.assignedWorker != workerId) return false;

    job.progress = std::min(job.requiredWork, job.progress + workAmount);
    if (job.progress >= job.requiredWork) {
        job.state = JobState::Completed;
        job.assignedWorker = 0;
        workerAssignments_.erase(workerId);
    }
    return true;
}

bool JobScheduler::releaseWorker(EntityId workerId) {
    auto wit = workerAssignments_.find(workerId);
    if (wit == workerAssignments_.end()) return false;
    auto jit = jobs_.find(wit->second);
    if (jit != jobs_.end() && jit->second.state == JobState::Assigned) {
        jit->second.state = JobState::Queued;
        jit->second.assignedWorker = 0;
    }
    workerAssignments_.erase(wit);
    return true;
}

bool JobScheduler::cancelJob(JobId jobId) {
    auto it = jobs_.find(jobId);
    if (it == jobs_.end()) return false;
    JobRecord& job = it->second;
    if (job.state == JobState::Completed || job.state == JobState::Cancelled) return false;
    if (job.state == JobState::Assigned && job.assignedWorker != 0) {
        workerAssignments_.erase(job.assignedWorker);
        job.assignedWorker = 0;
    }
    job.state = JobState::Cancelled;
    return true;
}

const JobRecord* JobScheduler::getJob(JobId id) const noexcept {
    auto it = jobs_.find(id);
    return (it == jobs_.end()) ? nullptr : &it->second;
}

JobId JobScheduler::activeJobForWorker(EntityId workerId) const noexcept {
    auto it = workerAssignments_.find(workerId);
    return (it == workerAssignments_.end()) ? 0 : it->second;
}

bool JobScheduler::hasActiveJobAt(TileCoord target) const noexcept {
    for (const auto& [id, job] : jobs_) {
        if (job.target == target && (job.state == JobState::Queued || job.state == JobState::Assigned)) {
            return true;
        }
    }
    return false;
}

size_t JobScheduler::countByState(JobState state) const noexcept {
    size_t count = 0;
    for (const auto& [id, job] : jobs_) {
        if (job.state == state) ++count;
    }
    return count;
}

void JobScheduler::restoreState(const std::map<JobId, JobRecord>& jobs,
                                const std::map<EntityId, JobId>& workerAssignments,
                                JobId nextJobId) {
    jobs_ = jobs;
    workerAssignments_ = workerAssignments;
    nextJobId_ = (nextJobId == 0) ? 1 : nextJobId;
}

bool JobScheduler::verifyInvariants() const noexcept {
    for (const auto& [workerId, jobId] : workerAssignments_) {
        auto it = jobs_.find(jobId);
        if (it == jobs_.end()) return false;
        if (it->second.state != JobState::Assigned || it->second.assignedWorker != workerId) {
            return false;
        }
    }
    for (const auto& [id, job] : jobs_) {
        if (job.progress < 0 || job.progress > job.requiredWork) return false;
        if (job.state == JobState::Assigned) {
            auto wit = workerAssignments_.find(job.assignedWorker);
            if (wit == workerAssignments_.end() || wit->second != id) return false;
        } else if (job.assignedWorker != 0) {
            return false;
        }
    }
    return true;
}

} // namespace devil::core
