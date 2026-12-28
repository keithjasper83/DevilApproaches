#include "Core/PenSimulation.hpp"
#include <algorithm>
#include <cmath>

namespace devil::core {

int32_t PenSimulation::computeCapacity(int32_t cellCount, int32_t roomLevel) noexcept {
    const int32_t clampedCells = std::max(1, cellCount);
    const int32_t clampedLevel = std::clamp(roomLevel, 0, kMaxRoomLevel);
    return clampedCells * 2 + clampedLevel;
}

bool PenSimulation::registerPen(RoomId roomId, int32_t cellCount, int32_t roomLevel) {
    if (roomId == 0 || pens_.count(roomId) > 0) return false;
    AnimalPenState state;
    state.roomId = roomId;
    state.capacity = computeCapacity(cellCount, roomLevel);
    pens_.emplace(roomId, std::move(state));
    return true;
}

bool PenSimulation::updatePenCapacity(RoomId roomId, int32_t cellCount, int32_t roomLevel) {
    auto it = pens_.find(roomId);
    if (it == pens_.end()) return false;
    it->second.capacity = computeCapacity(cellCount, roomLevel);
    return true;
}

bool PenSimulation::removePen(RoomId roomId) {
    return pens_.erase(roomId) > 0;
}

BeastId PenSimulation::addBeast(RoomId roomId, BeastStage initialStage) {
    auto it = pens_.find(roomId);
    if (it == pens_.end()) return 0;
    if (static_cast<int32_t>(it->second.beasts.size()) >= it->second.capacity) return 0;

    PenBeast b;
    b.id = nextBeastId_++;
    b.stage = initialStage;
    if (initialStage == BeastStage::Mature) {
        b.growth = 1000;
        b.ageSeconds = 300.0f;
    } else if (initialStage == BeastStage::Elder) {
        b.growth = 1000;
        b.ageSeconds = 1200.0f;
    }
    it->second.beasts.push_back(b);
    return b.id;
}

FixedMilli PenSimulation::stockFeed(RoomId roomId, FixedMilli amount) {
    if (amount <= 0) return 0;
    auto it = pens_.find(roomId);
    if (it == pens_.end()) return 0;
    it->second.feedStored += amount;
    return amount;
}

void PenSimulation::cleanPen(RoomId roomId, int32_t amount) {
    auto it = pens_.find(roomId);
    if (it == pens_.end() || amount <= 0) return;
    it->second.hygiene = std::min(1000, it->second.hygiene + amount);
}

FixedMilli PenSimulation::harvestBeast(RoomId roomId, BeastId beastId, Economy& econ) {
    auto it = pens_.find(roomId);
    if (it == pens_.end()) return 0;
    auto& beasts = it->second.beasts;
    for (size_t i = 0; i < beasts.size(); ++i) {
        if (beasts[i].id == beastId &&
            (beasts[i].stage == BeastStage::Mature || beasts[i].stage == BeastStage::Elder)) {
            const FixedMilli baseYield = (beasts[i].stage == BeastStage::Mature)
                ? 40 * kMilliScale
                : 25 * kMilliScale;
            const FixedMilli scaledYield = (baseYield * std::max(100, beasts[i].health)) / 1000;
            beasts.erase(beasts.begin() + static_cast<long>(i));
            return econ.add(ResourceType::Food, scaledYield);
        }
    }
    return 0;
}

void PenSimulation::tick(float deltaSeconds, Economy& econ, DeterministicRng& rng) {
    (void)econ;
    if (deltaSeconds <= 0.0f) return;

    for (auto& [roomId, pen] : pens_) {
        if (pen.beasts.empty()) continue;

        if (pen.breedCooldown > 0.0f) {
            pen.breedCooldown = std::max(0.0f, pen.breedCooldown - deltaSeconds);
        }

        // Accumulate until at least 1.0 full simulated second has elapsed
        // (prevents 20 Hz integer-floor speedup bug).
        pen.tickAccumSec += deltaSeconds;
        if (pen.tickAccumSec < 1.0f) continue;
        const float stepSec = std::floor(pen.tickAccumSec);
        pen.tickAccumSec -= stepSec;

        const int32_t hygieneLoss = static_cast<int32_t>(std::round(stepSec * 0.25f * static_cast<float>(pen.beasts.size())));
        pen.hygiene = std::max(0, pen.hygiene - std::max(0, hygieneLoss));

        int32_t matureHealthyCount = 0;
        for (auto& b : pen.beasts) {
            if (b.stage == BeastStage::Deceased) continue;
            b.ageSeconds += stepSec;

            // Feed consumption: 100 milli-units per ~50 hunger-points if hungry
            const int32_t hungerGain = static_cast<int32_t>(std::round(stepSec * 0.5f));
            b.hunger = std::min(100, b.hunger + std::max(0, hungerGain));
            if (b.hunger >= 25 && pen.feedStored >= 100) {
                pen.feedStored -= 100;
                b.hunger = std::max(0, b.hunger - 30);
            }

            // Health & mortality rules
            if (b.hunger >= 85) {
                b.health = std::max(0, b.health - static_cast<int32_t>(std::round(stepSec * 4.0f)));
            } else if (pen.hygiene < 200) {
                b.health = std::max(0, b.health - static_cast<int32_t>(std::round(stepSec * 2.0f)));
            } else if (b.hunger < 50 && b.health < 1000) {
                b.health = std::min(1000, b.health + static_cast<int32_t>(std::round(stepSec * 1.0f)));
            }

            // Growth progression
            if (b.stage == BeastStage::Juvenile && b.hunger < 70 && b.health >= 400) {
                b.growth = std::min(1000, b.growth + static_cast<int32_t>(std::round(stepSec * 5.0f)));
                if (b.growth >= 1000) b.stage = BeastStage::Mature;
            } else if (b.stage == BeastStage::Mature && b.ageSeconds >= 1200.0f) {
                b.stage = BeastStage::Elder;
            }

            if (b.health <= 0) {
                b.stage = BeastStage::Deceased;
            } else if (b.stage == BeastStage::Mature && b.health >= 600) {
                ++matureHealthyCount;
            }
        }

        // Remove deceased beasts deterministically
        pen.beasts.erase(
            std::remove_if(pen.beasts.begin(), pen.beasts.end(),
                           [](const PenBeast& b) { return b.stage == BeastStage::Deceased; }),
            pen.beasts.end());

        // Breeding check when >= 2 healthy mature beasts and room capacity available
        if (matureHealthyCount >= 2 && pen.breedCooldown <= 0.0f &&
            static_cast<int32_t>(pen.beasts.size()) < pen.capacity) {
            if (rng.rangeInt(0, 99) < 35) {
                PenBeast offspring;
                offspring.id = nextBeastId_++;
                offspring.stage = BeastStage::Juvenile;
                pen.beasts.push_back(offspring);
                pen.breedCooldown = 120.0f;
            } else {
                pen.breedCooldown = 20.0f;
            }
        }
    }
}

const AnimalPenState* PenSimulation::getPen(RoomId roomId) const noexcept {
    auto it = pens_.find(roomId);
    return (it == pens_.end()) ? nullptr : &it->second;
}

void PenSimulation::restoreState(const std::map<RoomId, AnimalPenState>& pens, BeastId nextBeastId) {
    pens_ = pens;
    nextBeastId_ = (nextBeastId == 0) ? 1 : nextBeastId;
}

bool PenSimulation::verifyInvariants() const noexcept {
    for (const auto& [roomId, pen] : pens_) {
        if (roomId == 0 || pen.roomId != roomId) return false;
        if (pen.capacity < 1) return false;
        if (pen.hygiene < 0 || pen.hygiene > 1000) return false;
        if (pen.feedStored < 0) return false;
        for (const auto& b : pen.beasts) {
            if (b.id == 0) return false;
            if (b.growth < 0 || b.growth > 1000) return false;
            if (b.hunger < 0 || b.hunger > 100) return false;
            if (b.health < 0 || b.health > 1000) return false;
        }
    }
    return true;
}

} // namespace devil::core
