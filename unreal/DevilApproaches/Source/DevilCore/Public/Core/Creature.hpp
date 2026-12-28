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

class DEVILCORE_API Creature {
public:
    Creature(EntityId id, SpeciesId species, FactionId owner);

    EntityId id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }
    void setName(const std::string& n) { name_ = n; }
    SpeciesId species() const noexcept { return species_; }
    FactionId owner() const noexcept { return owner_; }
    int32_t level() const noexcept { return level_; }
    int64_t xp() const noexcept { return xp_; }
    int32_t morale() const noexcept { return morale_; }   // 0..100
    int32_t loyalty() const noexcept { return loyalty_; } // 0..100
    int32_t hunger() const noexcept { return hunger_; }   // 0..100 (100 = starving)
    int32_t fatigue() const noexcept { return fatigue_; } // 0..100
    float needsAccumSec() const noexcept { return needsAccumSec_; }
    bool isAlive() const noexcept { return stats_.hp > 0; }
    bool hasLeft() const noexcept { return hasLeft_; }
    void setLeft(bool left) noexcept { hasLeft_ = left; }
    bool wantsToLeave() const noexcept { return isAlive() && !hasLeft_ && (hunger_ >= 90 || morale_ <= 10); }
    bool readyToReturn(FixedMilli foodStoredMilli) const noexcept {
        return isAlive() && hasLeft_ && foodStoredMilli >= 50 * kMilliScale && hunger_ < 50;
    }

    const CreatureStats& stats() const noexcept { return stats_; }
    const CreatureStats& ceilings() const noexcept { return ceilings_; }
    const std::set<std::string>& researchUnlocks() const noexcept { return researchUnlocks_; }
    const std::string& specialization() const noexcept { return specialization_; }
    bool chooseSpecialization(const std::string& specId);
    bool canUpgradeInRoom(RoomType roomType, int32_t roomLevel) const noexcept;
    int32_t goldCarryCapacity() const noexcept;
    static float sharedWallUpgradeRate(int32_t workers) noexcept;
    static float wallUpgradeDurationSeconds(int32_t targetLevel) noexcept;

    // Reconstructs a Creature directly from persisted snapshot fields.
    static Creature fromState(EntityId id, SpeciesId species, FactionId owner,
                              int32_t level, int64_t xp,
                              int32_t morale, int32_t loyalty,
                              int32_t hunger, int32_t fatigue,
                              float needsAccumSec,
                              const CreatureStats& stats,
                              const CreatureStats& ceilings,
                              const std::set<std::string>& researchUnlocks,
                              bool hasLeft = false,
                              const std::string& name = "");

    // meaningful=false prevents infinite no-op XP farming exploits.
    bool grantXp(int64_t amount, bool meaningful);
    bool trainStat(const std::string& statName, int32_t gain, bool instructorPresent);
    bool study(int32_t knowledgeGain, bool hasResearchUnlock);
    void applyResearchUnlock(const std::string& unlockId);
    bool hasResearchUnlock(const std::string& unlockId) const;

    void tickNeeds(float deltaSeconds, bool fed, bool paid);
    void feed(int32_t nutrition);
    void boostMorale(int32_t amount) noexcept;
    void rest(int32_t amount);
    void takeDamage(int32_t dmg);

private:
    void initSpeciesDefaults();
    void checkLevelUp();
    int64_t xpForNextLevel() const noexcept;

    EntityId id_;
    std::string name_;
    SpeciesId species_;
    FactionId owner_;
    int32_t level_ = 1;
    int64_t xp_ = 0;
    int32_t morale_ = 75;
    int32_t loyalty_ = 75;
    int32_t hunger_ = 0;
    int32_t fatigue_ = 0;
    float needsAccumSec_ = 0.0f;
    bool hasLeft_ = false;
    CreatureStats stats_{};
    CreatureStats ceilings_{};
    std::set<std::string> researchUnlocks_;
    std::string specialization_;
};

} // namespace devil::core
