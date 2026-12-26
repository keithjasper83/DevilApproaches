#pragma once
#include "Core/CoreTypes.hpp"
#include <set>
#include <string>

namespace devil::core {

struct CreatureStats {
    int32_t hp = 100;
    int32_t maxHp = 100;
    int32_t strength = 10;
    int32_t endurance = 10;
    int32_t agility = 10;
    int32_t perception = 10;
    int32_t intellect = 10;
    int32_t resilience = 10;
    int32_t digging = 5;
    int32_t hauling = 5;
    int32_t crafting = 5;
    int32_t research = 5;
    int32_t combat = 5;
};

class Creature {
public:
    Creature(EntityId id, SpeciesId species, FactionId owner);

    EntityId id() const noexcept { return id_; }
    SpeciesId species() const noexcept { return species_; }
    FactionId owner() const noexcept { return owner_; }
    int32_t level() const noexcept { return level_; }
    int64_t xp() const noexcept { return xp_; }
    int32_t morale() const noexcept { return morale_; }   // 0..100
    int32_t loyalty() const noexcept { return loyalty_; } // 0..100
    int32_t hunger() const noexcept { return hunger_; }   // 0..100 (100 = starving)
    int32_t fatigue() const noexcept { return fatigue_; } // 0..100
    bool isAlive() const noexcept { return stats_.hp > 0; }

    const CreatureStats& stats() const noexcept { return stats_; }
    const CreatureStats& ceilings() const noexcept { return ceilings_; }

    // meaningful=false prevents infinite no-op XP farming exploits.
    bool grantXp(int64_t amount, bool meaningful);
    bool trainStat(const std::string& statName, int32_t gain, bool instructorPresent);
    bool study(int32_t knowledgeGain, bool hasResearchUnlock);
    void applyResearchUnlock(const std::string& unlockId);
    bool hasResearchUnlock(const std::string& unlockId) const;

    void tickNeeds(float deltaSeconds, bool fed, bool paid);
    void feed(int32_t nutrition);
    void rest(int32_t amount);
    void takeDamage(int32_t dmg);

private:
    void initSpeciesDefaults();
    void checkLevelUp();
    int64_t xpForNextLevel() const noexcept;

    EntityId id_;
    SpeciesId species_;
    FactionId owner_;
    int32_t level_ = 1;
    int64_t xp_ = 0;
    int32_t morale_ = 75;
    int32_t loyalty_ = 75;
    int32_t hunger_ = 0;
    int32_t fatigue_ = 0;
    CreatureStats stats_{};
    CreatureStats ceilings_{};
    std::set<std::string> researchUnlocks_;
};

} // namespace devil::core
