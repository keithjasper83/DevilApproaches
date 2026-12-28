#pragma once
#include "Core/CoreTypes.hpp"
#include "Core/DeterministicRng.hpp"
#include <vector>

namespace devil::core {

enum class EncounterKind : uint8_t {
    ScoutProbe = 0,
    TreasuryRaid,
    FoodRaid,
    TunnelSapper,
    NetherBreach,
    RivalColumn,
    SiegeBoss
};

struct ScheduledEncounter {
    uint64_t encounterId = 0;
    EncounterKind kind = EncounterKind::ScoutProbe;
    double triggerTimeSec = 0.0;
    double warnTimeSec = 0.0;
    int32_t threatBudget = 10;
    bool warned = false;
    bool triggered = false;
};

class DEVILCORE_API EncounterDirector {
public:
    explicit EncounterDirector(uint64_t masterSeed);

    // Advances simulation clock; returns any encounters that newly triggered.
    std::vector<ScheduledEncounter> tick(double simTimeSec, int32_t act, int32_t kingdomWealthScore);

    const std::vector<ScheduledEncounter>& scheduled() const noexcept { return queue_; }
    uint64_t rngState() const noexcept { return rng_.state(); }
    void setRngState(uint64_t state) noexcept { rng_.setState(state); }
    double nextScheduleCheckSec() const noexcept { return nextScheduleCheckSec_; }
    uint64_t nextEncounterId() const noexcept { return nextEncounterId_; }
    void restoreState(uint64_t rngState,
                      const std::vector<ScheduledEncounter>& queue,
                      double nextScheduleCheckSec,
                      uint64_t nextEncounterId);

    static constexpr double kGracePeriodSec = 900.0;
    static constexpr double kEarliestProbeSec = 480.0;
    static constexpr double kTelegraphLeadSec = 60.0;
    static constexpr size_t kMaxConcurrentThreats = 2;

private:
    DeterministicRng rng_;
    std::vector<ScheduledEncounter> queue_;
    double nextScheduleCheckSec_ = kEarliestProbeSec;
    uint64_t nextEncounterId_ = 1;
};

} // namespace devil::core
