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
        default:
            stats_    = {250, 250, 20, 20, 12, 15, 15, 20, 4, 10, 10, 12, 22};
            ceilings_ = {520, 520, 45, 44, 30, 34, 35, 44, 12, 22, 24, 28, 46};
            break;
    }
}

int64_t Creature::xpForNextLevel() const noexcept {
    return static_cast<int64_t>(std::round(100.0 * std::pow(static_cast<double>(level_), 1.65)));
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
    int32_t step = static_cast<int32_t>(std::max(1.0f, deltaSeconds / 60.0f));
    if (!fed) hunger_ = std::min(100, hunger_ + step * 5);
    fatigue_ = std::min(100, fatigue_ + step * 2);
    if (hunger_ >= 80) morale_ = std::max(0, morale_ - step * 3);
    if (!paid) {
        morale_ = std::max(0, morale_ - 15);
        loyalty_ = std::max(0, loyalty_ - 10);
    }
}

void Creature::feed(int32_t nutrition) {
    if (nutrition <= 0) return;
    hunger_ = std::max(0, hunger_ - nutrition);
    morale_ = std::min(100, morale_ + 3);
}

void Creature::rest(int32_t amount) {
    if (amount <= 0) return;
    fatigue_ = std::max(0, fatigue_ - amount);
}

void Creature::takeDamage(int32_t dmg) {
    if (dmg <= 0) return;
    stats_.hp = std::max(0, stats_.hp - dmg);
}

} // namespace devil::core
