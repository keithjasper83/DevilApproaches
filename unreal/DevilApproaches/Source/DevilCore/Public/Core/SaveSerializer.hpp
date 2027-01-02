#pragma once
#include "Core/CoreTypes.hpp"
#include "Core/Creature.hpp"
#include "Core/Economy.hpp"
#include "Core/EncounterDirector.hpp"
#include "Core/JobScheduler.hpp"
#include "Core/PenSimulation.hpp"
#include "Core/RoomGraph.hpp"
#include "Core/WorldGrid.hpp"
#include <cstdint>
#include <map>
#include <vector>

namespace devil::core {

enum class CampaignOutcome : uint8_t {
    InProgress = 0,
    Victory,
    Defeat
};

struct ActiveRaidSummary {
    EncounterKind kind = EncounterKind::ScoutProbe;
    int32_t threatBudget = 0;
    double spawnedAtSeconds = 0.0;
};

struct ActiveRaider {
    uint64_t raiderId = 0;
    EncounterKind waveKind = EncounterKind::ScoutProbe;
    int32_t hp = 50;
    int32_t maxHp = 50;
    int32_t attack = 8;
    double attackCooldownSec = 0.0;
    TileCoord tile{0, 0};
    float moveAccum = 0.0f;
    uint64_t portalId = 0;
};

struct ObjectiveProgress {
    int32_t tilesExcavatedOrClaimed = 0;
    int32_t roomsBuilt = 0;
    int32_t creaturesHired = 0;
    int32_t raidWavesRepelled = 0;

    static constexpr int32_t kDigClaimTarget = 3;
    static constexpr int32_t kRoomsBuiltTarget = 2;
    static constexpr int32_t kCreaturesHiredTarget = 1;
    static constexpr int32_t kWavesRepelledTarget = 3;

    bool obj1Complete() const noexcept { return tilesExcavatedOrClaimed >= kDigClaimTarget; }
    bool obj2Complete() const noexcept { return roomsBuilt >= kRoomsBuiltTarget; }
    bool obj3Complete() const noexcept { return creaturesHired >= kCreaturesHiredTarget; }
    bool obj4Complete() const noexcept { return raidWavesRepelled >= kWavesRepelledTarget; }

    int32_t completedCount() const noexcept {
        return static_cast<int32_t>(obj1Complete()) +
               static_cast<int32_t>(obj2Complete()) +
               static_cast<int32_t>(obj3Complete()) +
               static_cast<int32_t>(obj4Complete());
    }

    bool allComplete() const noexcept {
        return obj1Complete() && obj2Complete() && obj3Complete() && obj4Complete();
    }
};

struct CampaignMetaSnapshot {
    int32_t dungeonHeartHP = 1000;
    int32_t maxDungeonHeartHP = 1000;
    CampaignOutcome outcome = CampaignOutcome::InProgress;
    ObjectiveProgress objectives{};
    std::vector<ActiveRaider> activeRaiders;
    std::vector<ActiveRaidSummary> raidsSeen;
    uint64_t nextRaiderId = 1;
    EntityId nextEntityId = 1;
    uint64_t tickCount = 0;
    int32_t speedMultiplier = 1;
    bool waveActive = false;
    int32_t desertedCount = 0;
    uint64_t lootRngState = 0;
    uint64_t penRngState = 0;
    uint64_t nameRngState = 0;
    bool bloodDripsEnabled = true;
    WorldGenReport genReport{};
    std::map<TileCoord, int32_t> floorGold;
    uint64_t nextSpawnQueueId = 1;
    std::vector<SpawnQueueEntry> spawnQueue;
    std::map<EntityId, int32_t> workerCarryGold;

    // v5 fields: defenses, portals, spatial enemies, unit positions, mission & boss state
    int32_t craftedDoors = 0;
    std::map<TrapKind, int32_t> craftedTraps;
    uint64_t nextDefenseId = 1;
    std::map<TileCoord, DoorInstance> doors;
    std::map<TileCoord, TrapInstance> traps;
    std::vector<EnemyPortal> enemyPortals;
    uint64_t nextPortalId = 1;
    std::vector<SpatialEnemy> spatialEnemies;
    EntityId nextSpatialEnemyId = 1;
    std::map<EntityId, TileCoord> workerTilePositions;
    int32_t currentMission = 1;
    BiomeId currentBiome = BiomeId::Deephold;
    TileCoord dungeonGateCoord{-1, -1};
    bool dungeonGateClaimed = false;
    RoomAuraUpgrade delverSpeedUpgrade{};
    BossEncounterRuntime bossEncounter{};
};

struct SaveBlob {
    static constexpr uint32_t kMagic = 0x44415631; // "DAV1"
    static constexpr uint32_t kCurrentVersion = 5;

    uint32_t magic = kMagic;
    uint32_t version = kCurrentVersion;
    uint64_t checksum = 0;
    std::vector<uint8_t> payload;
};

class DEVILCORE_API SaveSerializer {
public:
    static uint64_t fnv1a64(const std::vector<uint8_t>& data) noexcept;

    // Full v4 snapshot serialization covering all simulation layers & campaign outcome state.
    // deserializeSnapshot supports v2, v3, and v4 blobs cleanly.
    static SaveBlob serializeSnapshot(
        uint64_t masterSeed,
        double simTimeSec,
        const WorldGrid& grid,
        const Economy& economy,
        const RoomGraph& rooms,
        const std::map<EntityId, Creature>& creatures,
        const JobScheduler& scheduler,
        const PenSimulation& pens,
        const EncounterDirector& director,
        const CampaignMetaSnapshot& meta);

    static bool deserializeSnapshot(
        const SaveBlob& blob,
        uint64_t& outMasterSeed,
        double& outSimTimeSec,
        WorldGrid& outGrid,
        Economy& outEconomy,
        RoomGraph& outRooms,
        std::map<EntityId, Creature>& outCreatures,
        JobScheduler& outScheduler,
        PenSimulation& outPens,
        EncounterDirector& outDirector,
        CampaignMetaSnapshot& outMeta);
};

} // namespace devil::core
