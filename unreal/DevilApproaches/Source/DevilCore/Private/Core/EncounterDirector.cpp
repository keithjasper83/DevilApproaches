#include "Core/EncounterDirector.hpp"
#include <algorithm>

namespace devil::core {

EncounterDirector::EncounterDirector(uint64_t masterSeed)
    : rng_(DeterministicRng::deriveStreamSeed(masterSeed, rng_streams::kEncounter)) {}

std::vector<ScheduledEncounter> EncounterDirector::tick(double simTimeSec, int32_t act, int32_t kingdomWealthScore) {
    std::vector<ScheduledEncounter> triggeredNow;

    // Maintain at most kMaxConcurrentThreats upcoming/pending encounters
    size_t activePending = 0;
    for (const auto& e : queue_) {
        if (!e.triggered) ++activePending;
    }

    if (simTimeSec + kTelegraphLeadSec >= nextScheduleCheckSec_ && activePending < kMaxConcurrentThreats) {
        ScheduledEncounter enc;
        enc.encounterId = nextEncounterId_++;
        if (nextScheduleCheckSec_ < kGracePeriodSec || act <= 1) {
            enc.kind = EncounterKind::ScoutProbe;
            enc.threatBudget = 10 + (kingdomWealthScore / 500);
        } else {
            int32_t roll = rng_.rangeInt(0, std::min(6, act + 1));
            enc.kind = static_cast<EncounterKind>(roll);
            enc.threatBudget = 20 + act * 12 + (kingdomWealthScore / 200);
        }
        enc.triggerTimeSec = nextScheduleCheckSec_;
        enc.warnTimeSec = std::max(0.0, enc.triggerTimeSec - kTelegraphLeadSec);
        queue_.push_back(enc);

        double interval = static_cast<double>(rng_.rangeInt(240, 420));
        nextScheduleCheckSec_ += interval;
    }

    for (auto& e : queue_) {
        if (!e.warned && simTimeSec >= e.warnTimeSec) e.warned = true;
        if (!e.triggered && simTimeSec >= e.triggerTimeSec) {
            e.triggered = true;
            triggeredNow.push_back(e);
        }
    }
    return triggeredNow;
}

void EncounterDirector::restoreState(uint64_t rngState,
                                     const std::vector<ScheduledEncounter>& queue,
                                     double nextScheduleCheckSec,
                                     uint64_t nextEncounterId) {
    rng_.setState(rngState);
    queue_ = queue;
    nextScheduleCheckSec_ = nextScheduleCheckSec;
    nextEncounterId_ = (nextEncounterId == 0) ? 1 : nextEncounterId;
}

} // namespace devil::core
