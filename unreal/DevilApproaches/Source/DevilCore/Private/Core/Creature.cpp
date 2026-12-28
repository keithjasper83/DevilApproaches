#include "Core/Creature.hpp"
#include <algorithm>
#include <cmath>

namespace devil::core {

Creature::Creature(EntityId id, SpeciesId species, FactionId owner)
    : id_(id), species_(species), owner_(owner) {
    initSpeciesDefaults();
}

void Creature::initSpeciesDefaults() {
    switch (species_) {
        case SpeciesId::Delver:
            stats_    = {80, 80, 10, 12, 10, 11, 8, 10, 18, 16, 10, 4, 6};
            ceilings_ = {180, 180, 26, 28, 24, 26, 20, 24, 40, 36, 26, 16, 18};
            break;
        case SpeciesId::IroncladBrute:
            stats_    = {210, 210, 18, 19, 6, 8, 7, 18, 4, 12, 8, 2, 18};
            ceilings_ = {460, 460, 42, 44, 18, 20, 18, 40, 12, 26, 20, 10, 42};
            break;
        case SpeciesId::VeinStalker:
            stats_    = {105, 105, 11, 12, 19, 18, 10, 10, 8, 10, 6, 6, 14};
            ceilings_ = {230, 230, 26, 28, 44, 42, 24, 24, 20, 24, 18, 18, 34};
            break;
        case SpeciesId::GlyphScribe:
            stats_    = {90, 90, 6, 9, 9, 14, 20, 14, 2, 4, 12, 20, 8};
            ceilings_ = {195, 195, 16, 20, 22, 32, 46, 32, 8, 12, 28, 46, 24};
            break;
        case SpeciesId::CinderArbalest:
            stats_    = {115, 115, 12, 11, 15, 17, 10, 11, 4, 8, 12, 5, 17};
            ceilings_ = {250, 250, 26, 26, 34, 40, 24, 26, 12, 20, 26, 16, 40};
            break;
        case SpeciesId::AshMarshal:
            stats_    = {250, 250, 20, 20, 12, 15, 15, 20, 4, 10, 10, 12, 22};
            ceilings_ = {520, 520, 45, 44, 30, 34, 35, 44, 12, 22, 24, 28, 46};
            break;
        case SpeciesId::DeepSapper:
            stats_    = {95, 95, 12, 13, 12, 14, 11, 11, 16, 12, 15, 7, 12};
            ceilings_ = {215, 215, 28, 30, 28, 32, 26, 26, 38, 28, 36, 18, 28};
            break;
        case SpeciesId::Runesmith:
            stats_    = {155, 155, 16, 16, 8, 12, 15, 16, 8, 12, 20, 14, 15};
            ceilings_ = {340, 340, 36, 36, 20, 28, 34, 36, 20, 26, 46, 32, 34};
            break;
        case SpeciesId::BlightAlchemist:
            stats_    = {100, 100, 8, 10, 12, 15, 18, 12, 4, 8, 16, 18, 13};
            ceilings_ = {220, 220, 18, 24, 28, 34, 42, 28, 10, 18, 38, 42, 30};
            break;
        case SpeciesId::CryptWarden:
            stats_    = {220, 220, 17, 20, 7, 11, 11, 20, 4, 10, 8, 6, 19};
            ceilings_ = {480, 480, 38, 45, 18, 26, 26, 44, 10, 22, 20, 16, 42};
            break;
        case SpeciesId::HoundMaster:
            stats_    = {125, 125, 13, 13, 16, 18, 10, 12, 6, 11, 8, 5, 16};
            ceilings_ = {275, 275, 30, 30, 36, 42, 24, 28, 16, 24, 20, 14, 36};
            break;
        case SpeciesId::VeilWeaver:
            stats_    = {95, 95, 7, 9, 13, 16, 20, 13, 2, 5, 13, 19, 14};
            ceilings_ = {205, 205, 16, 22, 30, 36, 45, 30, 8, 14, 30, 44, 32};
            break;
        case SpeciesId::IronPionier:
            stats_    = {135, 135, 15, 15, 9, 12, 11, 15, 19, 15, 16, 6, 13};
            ceilings_ = {300, 300, 34, 34, 22, 28, 26, 34, 42, 34, 36, 16, 30};
            break;
        case SpeciesId::OmenSeer:
            stats_    = {105, 105, 8, 10, 11, 20, 19, 14, 2, 6, 11, 20, 12};
            ceilings_ = {230, 230, 18, 24, 26, 46, 44, 32, 8, 16, 26, 46, 28};
            break;
        case SpeciesId::PyreExecutioner:
        default:
            stats_    = {235, 235, 21, 18, 11, 13, 10, 17, 4, 9, 9, 4, 24};
            ceilings_ = {500, 500, 46, 40, 26, 30, 24, 38, 10, 20, 22, 12, 48};
            break;
    }
}

int64_t Creature::xpForNextLevel() const noexcept {
    // Strictly increasing 1..20 curve calibrated for a 5-hour (18,000s) 1x skirmish
    const int64_t lv = static_cast<int64_t>(std::max(1, level_));
    return 100 + (lv - 1) * 30 + (lv - 1) * (lv - 1) * 6;
}

bool Creature::chooseSpecialization(const std::string& specId) {
    if (!isAlive() || level_ < 6 || !specialization_.empty() || specId.empty()) {
        return false;
    }
    specialization_ = specId;
    if (specId == "spec_delver_excavator") {
        stats_.digging += 8;
        stats_.combat = std::max(1, stats_.combat - 2);
    } else if (specId == "spec_delver_quartermaster") {
        stats_.hauling += 8;
        stats_.digging = std::max(1, stats_.digging - 2);
    } else if (specId == "spec_ironclad_juggernaut") {
        stats_.maxHp += 60;
        stats_.hp += 60;
        stats_.agility = std::max(1, stats_.agility - 2);
    } else if (specId == "spec_ironclad_vanguard") {
        stats_.combat += 6;
        stats_.maxHp = std::max(40, stats_.maxHp - 20);
        stats_.hp = std::min(stats_.hp, stats_.maxHp);
    } else if (specId == "spec_scribe_archivist") {
        stats_.research += 8;
        stats_.maxHp = std::max(40, stats_.maxHp - 10);
        stats_.hp = std::min(stats_.hp, stats_.maxHp);
    } else if (specId == "spec_scribe_warder") {
        stats_.combat += 6;
        stats_.research = std::max(1, stats_.research - 3);
    } else {
        stats_.combat += 4;
    }
    return true;
}

bool Creature::canUpgradeInRoom(RoomType roomType, int32_t roomLevel) const noexcept {
    if (!isAlive() || roomLevel < 1) return false;
    switch (species_) {
        case SpeciesId::Delver:
            return roomType == RoomType::Forge;
        case SpeciesId::IroncladBrute:
        case SpeciesId::CinderArbalest:
        case SpeciesId::AshMarshal:
        case SpeciesId::PyreExecutioner:
            return roomType == RoomType::TrainingChamber;
        case SpeciesId::VeinStalker:
            return roomType == RoomType::TrainingChamber;
        case SpeciesId::GlyphScribe:
        case SpeciesId::BlightAlchemist:
        case SpeciesId::VeilWeaver:
        case SpeciesId::OmenSeer:
            return roomType == RoomType::Archive || roomType == RoomType::RitualChamber;
        case SpeciesId::DeepSapper:
        case SpeciesId::Runesmith:
        case SpeciesId::IronPionier:
            return roomType == RoomType::Forge;
        case SpeciesId::CryptWarden:
            return roomType == RoomType::TrainingChamber || roomType == RoomType::RitualChamber;
        case SpeciesId::HoundMaster:
            return roomType == RoomType::AnimalPen || roomType == RoomType::TrainingChamber;
        default:
            return false;
    }
}

int32_t Creature::goldCarryCapacity() const noexcept {
    const int32_t lv = std::clamp(level_, 1, 10);
    if (lv == 1) return 100;
    if (lv == 10) return 2000;
    const double t = static_cast<double>(lv - 1) / 9.0;
    return 100 + static_cast<int32_t>(std::round(1900.0 * std::pow(t, 1.35)));
}

float Creature::sharedWallUpgradeRate(int32_t workers) noexcept {
    return 1.0f + 0.33f * static_cast<float>(std::max(0, workers - 1));
}

float Creature::wallUpgradeDurationSeconds(int32_t targetLevel) noexcept {
    const int32_t lv = std::clamp(targetLevel, 1, 10);
    const float t = static_cast<float>(lv - 1) / 9.0f;
    return 60.0f + 540.0f * t;
}

void Creature::checkLevelUp() {
    while (level_ < 20 && xp_ >= xpForNextLevel()) {
        xp_ -= xpForNextLevel();
        ++level_;
        stats_.maxHp = std::min(ceilings_.maxHp, stats_.maxHp + 8);
        stats_.hp = std::min(stats_.maxHp, stats_.hp + 8);
        stats_.combat = std::min(ceilings_.combat, stats_.combat + 1);
        stats_.research = std::min(ceilings_.research, stats_.research + 1);
    }
}

bool Creature::grantXp(int64_t amount, bool meaningful) {
    if (!isAlive() || !meaningful || amount <= 0) return false;
    xp_ += amount;
    checkLevelUp();
    return true;
}

bool Creature::trainStat(const std::string& statName, int32_t gain, bool instructorPresent) {
    if (!isAlive() || gain <= 0) return false;
    int32_t effective = instructorPresent ? gain : std::max(1, gain / 2);
    auto bump = [&](int32_t& val, int32_t cap) { val = std::min(cap, val + effective); };

    if (statName == "strength") bump(stats_.strength, ceilings_.strength);
    else if (statName == "endurance") bump(stats_.endurance, ceilings_.endurance);
    else if (statName == "agility") bump(stats_.agility, ceilings_.agility);
    else if (statName == "perception") bump(stats_.perception, ceilings_.perception);
    else if (statName == "intellect") bump(stats_.intellect, ceilings_.intellect);
    else if (statName == "resilience") bump(stats_.resilience, ceilings_.resilience);
    else if (statName == "digging") bump(stats_.digging, ceilings_.digging);
    else if (statName == "hauling") bump(stats_.hauling, ceilings_.hauling);
    else if (statName == "crafting") bump(stats_.crafting, ceilings_.crafting);
    else if (statName == "research") bump(stats_.research, ceilings_.research);
    else if (statName == "combat") bump(stats_.combat, ceilings_.combat);
    else return false;

    grantXp(15, true);
    return true;
}

bool Creature::study(int32_t knowledgeGain, bool hasResearchUnlock) {
    if (!isAlive() || knowledgeGain <= 0) return false;
    int32_t boost = hasResearchUnlock ? 2 : 1;
    stats_.intellect = std::min(ceilings_.intellect, stats_.intellect + boost);
    stats_.research = std::min(ceilings_.research, stats_.research + boost);
    grantXp(20, true);
    return true;
}

void Creature::applyResearchUnlock(const std::string& unlockId) {
    if (!unlockId.empty()) researchUnlocks_.insert(unlockId);
}

bool Creature::hasResearchUnlock(const std::string& unlockId) const {
    return researchUnlocks_.count(unlockId) > 0;
}

void Creature::tickNeeds(float deltaSeconds, bool fed, bool paid) {
    if (!isAlive() || deltaSeconds <= 0.0f) return;
    if (!paid) {
        morale_ = std::max(0, morale_ - 15);
        loyalty_ = std::max(0, loyalty_ - 10);
    }
    needsAccumSec_ += deltaSeconds;
    const int32_t steps = static_cast<int32_t>(needsAccumSec_ / 60.0f);
    if (steps <= 0) return;
    needsAccumSec_ -= static_cast<float>(steps) * 60.0f;

    if (!fed) hunger_ = std::min(100, hunger_ + steps * 5);
    fatigue_ = std::min(100, fatigue_ + steps * 2);
    if (hunger_ >= 80) morale_ = std::max(0, morale_ - steps * 3);
}

void Creature::feed(int32_t nutrition) {
    if (nutrition <= 0) return;
    hunger_ = std::max(0, hunger_ - nutrition);
    morale_ = std::min(100, morale_ + 3);
}

void Creature::boostMorale(int32_t amount) noexcept {
    if (amount <= 0) return;
    morale_ = std::min(100, morale_ + amount);
}

void Creature::rest(int32_t amount) {
    if (amount <= 0) return;
    fatigue_ = std::max(0, fatigue_ - amount);
}

void Creature::takeDamage(int32_t dmg) {
    if (dmg <= 0) return;
    stats_.hp = std::max(0, stats_.hp - dmg);
}

Creature Creature::fromState(EntityId id, SpeciesId species, FactionId owner,
                             int32_t level, int64_t xp,
                             int32_t morale, int32_t loyalty,
                             int32_t hunger, int32_t fatigue,
                             float needsAccumSec,
                             const CreatureStats& stats,
                             const CreatureStats& ceilings,
                             const std::set<std::string>& researchUnlocks,
                             bool hasLeft,
                             const std::string& name) {
    Creature c(id, species, owner);
    c.name_ = name;
    c.level_ = std::max(1, level);
    c.xp_ = std::max<int64_t>(0, xp);
    c.morale_ = std::clamp(morale, 0, 100);
    c.loyalty_ = std::clamp(loyalty, 0, 100);
    c.hunger_ = std::clamp(hunger, 0, 100);
    c.fatigue_ = std::clamp(fatigue, 0, 100);
    c.needsAccumSec_ = std::max(0.0f, needsAccumSec);
    c.hasLeft_ = hasLeft;
    c.stats_ = stats;
    c.ceilings_ = ceilings;
    c.researchUnlocks_ = researchUnlocks;
    return c;
}

} // namespace devil::core
