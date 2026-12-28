#pragma once
#include "Core/CoreTypes.hpp"
#include "Core/DeterministicRng.hpp"
#include "Core/Economy.hpp"
#include <cstdint>
#include <map>
#include <vector>

namespace devil::core {

using BeastId = uint64_t;

enum class BeastStage : uint8_t {
    Juvenile = 0,
    Mature,
    Elder,
    Deceased
};

struct PenBeast {
    BeastId id = 0;
    float ageSeconds = 0.0f;
    int32_t growth = 0;      // 0..1000 (1000 = Mature)
    int32_t hunger = 0;      // 0..100 (100 = starving)
    int32_t health = 1000;   // 0..1000
    BeastStage stage = BeastStage::Juvenile;
};

struct AnimalPenState {
    RoomId roomId = 0;
    int32_t capacity = 4;
    int32_t hygiene = 1000;         // 0..1000
    FixedMilli feedStored = 0;      // milli-units of feed in trough
    float breedCooldown = 0.0f;
    float tickAccumSec = 0.0f;
    std::vector<PenBeast> beasts;
};

class DEVILCORE_API PenSimulation {
public:
    bool registerPen(RoomId roomId, int32_t cellCount, int32_t roomLevel);
    bool updatePenCapacity(RoomId roomId, int32_t cellCount, int32_t roomLevel);
    bool removePen(RoomId roomId);

    BeastId addBeast(RoomId roomId, BeastStage initialStage = BeastStage::Juvenile);
    FixedMilli stockFeed(RoomId roomId, FixedMilli amount);
    void cleanPen(RoomId roomId, int32_t amount);

    // Harvests a mature or elder beast into Economy Food. Returns Food added.
    FixedMilli harvestBeast(RoomId roomId, BeastId beastId, Economy& econ);

    // Advances all pens deterministically: feeding, hunger, hygiene, growth, breeding, mortality.
    void tick(float deltaSeconds, Economy& econ, DeterministicRng& rng);

    const AnimalPenState* getPen(RoomId roomId) const noexcept;
    const std::map<RoomId, AnimalPenState>& allPens() const noexcept { return pens_; }
    BeastId nextBeastId() const noexcept { return nextBeastId_; }
    void restoreState(const std::map<RoomId, AnimalPenState>& pens, BeastId nextBeastId);
    size_t penCount() const noexcept { return pens_.size(); }
    bool verifyInvariants() const noexcept;

private:
    static int32_t computeCapacity(int32_t cellCount, int32_t roomLevel) noexcept;

    std::map<RoomId, AnimalPenState> pens_;
    BeastId nextBeastId_ = 1;
};

} // namespace devil::core
