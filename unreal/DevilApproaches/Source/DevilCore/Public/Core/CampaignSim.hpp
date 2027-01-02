#pragma once
#include "Core/CoreTypes.hpp"
#include "Core/Creature.hpp"
#include "Core/DeterministicRng.hpp"
#include "Core/Economy.hpp"
#include "Core/EncounterDirector.hpp"
#include "Core/JobScheduler.hpp"
#include "Core/Pathfinder.hpp"
#include "Core/PenSimulation.hpp"
#include "Core/RoomGraph.hpp"
#include "Core/SaveSerializer.hpp"
#include "Core/WorldGrid.hpp"
#include <cstdint>
#include <map>
#include <set>
#include <vector>

namespace devil::core {

struct SimConfig {
    uint64_t seed = 1337;
    int32_t width = 128;
    int32_t height = 128;
    int32_t tileSizeCm = kDefaultTileSizeCm;
    double fixedDtSeconds = 0.05; // 20 Hz fixed tick
    int32_t minHostilePocketDistance = 24;
    double skirmishTimeLimitSeconds = 18000.0; // 5 hours at 1x speed (0 = disabled)
    bool useGateWinCondition = false;
};

/**
 * Unified headless simulation engine combining all DevilCore subsystems
 * at a deterministic 20 Hz fixed tick (with 0x/1x/2x/4x speed support).
 * Zero Unreal Engine or OS GUI dependencies.
 */
class DEVILCORE_API CampaignSim {
public:
    static constexpr int32_t kMaxDungeonHeartHP = 1000;
    static constexpr int32_t kDigPriority = 100;
    static constexpr int32_t kHaulPriority = 80;
    static constexpr int32_t kClaimPriority = 60;
    static constexpr int32_t kFortifyPriority = 40;
    static constexpr int64_t kClaimRequiredWork = 900;
    static constexpr int64_t kFortifyRequiredWork = 6000; // 60s base for 1 Delver on first upgrade

    explicit CampaignSim(const SimConfig& config = SimConfig{});

    // Initializes a fresh campaign from seed with starter heart, crew, and resources.
    void newCampaign(uint64_t seed);
    // Starts a specific campaign mission (1..100) with biome, layout, enemies, and milestone boss.
    void startMission(int32_t missionNumber);
    int32_t currentMission() const noexcept { return currentMission_; }
    BiomeId currentBiome() const noexcept { return currentBiome_; }
    // Restarts the current campaign seed cleanly.
    void restart() { newCampaign(config_.seed); }

    // Advances simulation by one fixed step (config.fixedDtSeconds).
    void stepFixed();

    // Advances simulation by wall-clock delta respecting pause & speed multiplier.
    void advanceTime(double deltaSeconds);

    void setSpeedMultiplier(int32_t mult); // 0 (Pause), 1, 2, or 4
    int32_t speedMultiplier() const noexcept { return speedMultiplier_; }
    double simTimeSeconds() const noexcept { return simTimeSeconds_; }
    uint64_t tickCount() const noexcept { return tickCount_; }
    uint64_t seed() const noexcept { return config_.seed; }

    // UI / Presentation state persisted cleanly in simulation snapshots
    bool bloodDripsEnabled() const noexcept { return bloodDripsEnabled_; }
    void setBloodDripsEnabled(bool enabled) noexcept { bloodDripsEnabled_ = enabled; }
    bool toggleBloodDrips() noexcept {
        bloodDripsEnabled_ = !bloodDripsEnabled_;
        return bloodDripsEnabled_;
    }

    // Playthrough state: Heart HP, Victory/Defeat, objectives, raids
    int32_t dungeonHeartHP() const noexcept { return dungeonHeartHP_; }
    int32_t maxDungeonHeartHP() const noexcept { return kMaxDungeonHeartHP; }
    CampaignOutcome outcome() const noexcept { return outcome_; }
    const ObjectiveProgress& objectives() const noexcept { return objectives_; }
    const std::vector<ActiveRaider>& activeRaiders() const noexcept { return activeRaiders_; }
    bool isWaveActive() const noexcept { return waveActive_; }

    // Spawns a test raid wave deterministically (for gameplay testing / debug key).
    void spawnTestRaid(EncounterKind kind = EncounterKind::ScoutProbe, int32_t threatBudget = 20);
    // Directly damages the Dungeon Heart (clamped to 0; triggers Defeat at <= 0).
    void damageDungeonHeart(int32_t amount);

    // Player commands (validated, deterministic)
    bool queueDigAndClaim(TileCoord coord, int32_t priority = kDigPriority);
    bool queueWallUpgrade(TileCoord coord, int32_t priority = kFortifyPriority);
    int32_t scanAndQueueAutoFortify();
    void spawnEnemyClaimedTile(TileCoord coord, FactionId faction);
    RoomId buildRoom(RoomType type, FactionId owner, const std::vector<TileCoord>& tiles);
    // Atomically charges Gold & Stone only if placement succeeds (prevents resource leak).
    RoomId buildRoomWithCost(RoomType type, FactionId owner, const std::vector<TileCoord>& tiles,
                             FixedMilli goldCostMilli, FixedMilli stoneCostMilli);
    bool removeRoomTiles(const std::vector<TileCoord>& tiles);
    bool upgradeRoom(RoomId roomId);
    void recalculateStorageCapacities();
    bool trainCreatureInRoom(EntityId creatureId, RoomId roomId);
    bool chooseCreatureSpecialization(EntityId creatureId, const std::string& specId);
    // Development-only spatial enemy placement & Dungeon Gate mission objective
    bool spawnDevEnemy(HostileRole role, TileCoord coord);
    const std::vector<SpatialEnemy>& spatialEnemies() const noexcept { return spatialEnemies_; }
    const std::vector<EnemyPortal>& enemyPortals() const noexcept { return enemyPortals_; }
    void setDungeonGate(TileCoord coord) noexcept { dungeonGateCoord_ = coord; dungeonGateClaimed_ = false; }
    bool claimDungeonGate(TileCoord coord);
    TileCoord dungeonGateCoord() const noexcept { return dungeonGateCoord_; }
    bool isDungeonGateClaimed() const noexcept { return dungeonGateClaimed_; }

    // Shared campaign boss encounter lifecycle & safe retreat loop
    void configureBossEncounter(int32_t missionNumber, const std::string& bossId,
                                TileCoord arenaMin, TileCoord arenaMax,
                                int32_t maxHp, int32_t maxPhases, float disengageSec = 6.0f);
    bool engageBoss(TileCoord attackerTile);
    bool triggerBossOpening(float openingDamageRatio, float vulnWindowSec);
    bool damageBoss(int32_t amount, TileCoord attackerTile);
    void withdrawFromBossArena();
    bool revealNextBossHint();
    bool interactBossArenaNode(uint64_t nodeId, TileCoord actorTile);
    const BossEncounterRuntime& bossEncounter() const noexcept { return bossEncounter_; }

    const RoomAuraUpgrade& delverSpeedUpgrade() const noexcept { return delverSpeedUpgrade_; }
    void unlockDelverSpeedResearch() noexcept { delverSpeedUpgrade_.researched = true; }
    bool purchaseDelverSpeedUpgrade();
    float delverSpeedMultiplierAt(TileCoord coord) const noexcept;
    int32_t maxCrewCapacity() const noexcept;
    int32_t activeCrewCount() const noexcept;
    bool canRecruitCreature() const noexcept { return activeCrewCount() < maxCrewCapacity(); }
    EntityId recruitCreature(SpeciesId species, FactionId owner = FactionId::Player, bool enforceCap = false);

    // Food economy, spawn queue & physical gold hauling (R3.2-R3.4)
    static FixedMilli minFoodReserveForSpawn(SpeciesId species) noexcept;
    bool canQueueUnitSpawn(SpeciesId species, FactionId owner = FactionId::Player,
                           FixedMilli goldCostMilli = 0) const noexcept;
    uint64_t enqueueUnitSpawn(SpeciesId species, FactionId owner = FactionId::Player,
                              FixedMilli goldCostMilli = 0);
    int32_t queuedSpawnCount() const noexcept;
    const std::vector<SpawnQueueEntry>& spawnQueue() const noexcept { return spawnQueue_; }
    std::vector<EntityId> consumeRecentlyEmergedIds();
    FixedMilli foodConsumptionPerMinMilli() const noexcept;
    double foodRunwaySeconds() const noexcept;
    const std::map<EntityId, int32_t>& workerCarryGold() const noexcept { return workerCarryGold_; }
    void setWorkerTilePosition(EntityId id, TileCoord tile) { workerTilePositions_[id] = tile; }
    void clearWorkerTilePosition(EntityId id) { workerTilePositions_.erase(id); }
    TileCoord workerTilePosition(EntityId id) const noexcept {
        auto it = workerTilePositions_.find(id);
        return (it != workerTilePositions_.end()) ? it->second : genReport_.heartCoord;
    }
    const std::map<EntityId, TileCoord>& workerTilePositions() const noexcept { return workerTilePositions_; }

    // Workshop (Forge) crafting, Doors (Lv 1..10, lockable), Traps, Wall HP & Attack Alerts
    bool hasWorkshop(FactionId owner = FactionId::Player) const noexcept;
    bool craftDoor(FactionId owner = FactionId::Player);
    bool craftTrap(TrapKind kind, FactionId owner = FactionId::Player);
    int32_t craftedDoorCount() const noexcept { return craftedDoors_; }
    int32_t craftedTrapCount(TrapKind kind) const noexcept;

    bool placeDoor(TileCoord coord, FactionId owner = FactionId::Player);
    bool toggleDoorLock(TileCoord coord);
    bool upgradeDoor(TileCoord coord);
    bool damageDoor(TileCoord coord, int32_t damage);
    bool isDoorBlockingFor(TileCoord coord, FactionId faction) const noexcept;
    const DoorInstance* doorAt(TileCoord coord) const noexcept;
    const std::map<TileCoord, DoorInstance>& doors() const noexcept { return doors_; }

    bool placeTrap(TrapKind kind, TileCoord coord, FactionId owner = FactionId::Player);
    const TrapInstance* trapAt(TileCoord coord) const noexcept;
    const std::map<TileCoord, TrapInstance>& traps() const noexcept { return traps_; }

    bool damageWallAt(TileCoord coord, int32_t damage);
    void emitAttackAlert(AttackAlertKind kind, TileCoord tile, const std::string& message);
    std::vector<AttackAlertEvent> consumeAttackAlerts();
    bool pickUpCrew(EntityId id);
    bool dropCrew(TileCoord coord);
    EntityId heldCrew() const noexcept { return heldCrew_; }
    bool beginCrewControl(EntityId id);
    void endCrewControl() noexcept { controlledCrew_ = 0; }
    EntityId controlledCrew() const noexcept { return controlledCrew_; }
    int32_t lastGoldSeepage() const noexcept { return lastGoldSeepage_; }
    int32_t desertedCount() const noexcept { return desertedCount_; }
    const std::map<TileCoord, int32_t>& floorGold() const noexcept { return floorGold_; }

    // Persistence
    SaveBlob saveSnapshot() const;
    bool loadSnapshot(const SaveBlob& blob);

    // Visual & reachability helpers
    bool isJobReachable(const JobRecord& job) const;
    std::set<ChunkCoord> consumeVisualDirtyChunks();
    bool consumeVisualFullRebuild();

    // Telemetry & invariants
    bool verifyInvariants() const;
    const WorldGenReport& genReport() const noexcept { return genReport_; }

    const WorldGrid& grid() const noexcept { return grid_; }
    WorldGrid& grid() noexcept { return grid_; }
    const Economy& economy() const noexcept { return economy_; }
    Economy& economy() noexcept { return economy_; }
    const RoomGraph& rooms() const noexcept { return rooms_; }
    RoomGraph& rooms() noexcept { return rooms_; }
    const Pathfinder& pathfinder() const noexcept { return pathfinder_; }
    const JobScheduler& scheduler() const noexcept { return scheduler_; }
    const PenSimulation& pens() const noexcept { return pens_; }
    const EncounterDirector& director() const noexcept { return director_; }
    const DeterministicRng& lootRng() const noexcept { return lootRng_; }
    const DeterministicRng& penRng() const noexcept { return penRng_; }
    const DeterministicRng& nameRng() const noexcept { return nameRng_; }
    const std::map<EntityId, Creature>& creatures() const noexcept { return creatures_; }
    const std::vector<ActiveRaidSummary>& raidsSeen() const noexcept { return raidsSeen_; }

private:
    void spawnRaidWave(EncounterKind kind, int32_t threatBudget, double triggerTimeSec);
    void tickSpawnQueue(float dt);
    void tickWorkers(float dt);
    void tickCreatures(double dt);
    void tickEncounters();
    void tickCombat(float dt);
    void tickBossEncounter(float dt);
    void evaluateOutcome();
    void syncDirtyChunks();
    TileCoord findNearestTreasuryOrHeart(TileCoord from) const;
    void dropCarriedGold(EntityId eid, TileCoord preferredTile);

    SimConfig config_;
    WorldGrid grid_;
    Economy economy_;
    RoomGraph rooms_;
    Pathfinder pathfinder_;
    JobScheduler scheduler_;
    PenSimulation pens_;
    EncounterDirector director_;
    DeterministicRng lootRng_;
    DeterministicRng penRng_;
    DeterministicRng nameRng_;
    WorldGenReport genReport_;

    std::map<EntityId, Creature> creatures_;
    EntityId heldCrew_ = 0;
    EntityId controlledCrew_ = 0;
    std::map<EntityId, float> workerWorkAccum_;
    std::map<EntityId, float> workerMoveAccum_;
    std::map<EntityId, TileCoord> workerWanderTargets_;
    std::map<EntityId, float> workerWanderPauseSec_;
    std::map<EntityId, double> creatureFoodAccumMilli_;
    std::map<EntityId, int32_t> workerCarryGold_;
    std::map<EntityId, TileCoord> workerTilePositions_;
    int32_t craftedDoors_ = 0;
    std::map<TrapKind, int32_t> craftedTraps_;
    std::map<TileCoord, DoorInstance> doors_;
    std::map<TileCoord, TrapInstance> traps_;
    uint64_t nextDefenseId_ = 1;
    std::vector<AttackAlertEvent> pendingAttackAlerts_;
    std::map<AttackAlertKind, double> lastAttackAlertSec_;
    std::vector<SpawnQueueEntry> spawnQueue_;
    uint64_t nextSpawnQueueId_ = 1;
    std::vector<EntityId> recentlyEmergedIds_;
    std::vector<SpatialEnemy> spatialEnemies_;
    EntityId nextSpatialEnemyId_ = 1;
    std::vector<EnemyPortal> enemyPortals_;
    uint64_t nextPortalId_ = 1;
    TileCoord dungeonGateCoord_{-1, -1};
    bool dungeonGateClaimed_ = false;
    RoomAuraUpgrade delverSpeedUpgrade_{};
    BossEncounterRuntime bossEncounter_{};
    int32_t currentMission_ = 1;
    BiomeId currentBiome_ = BiomeId::Deephold;
    std::map<TileCoord, int32_t> floorGold_;
    std::set<ChunkCoord> visualDirtyChunks_;
    bool visualFullRebuild_ = true;
    std::vector<ActiveRaidSummary> raidsSeen_;
    std::vector<ActiveRaider> activeRaiders_;
    uint64_t nextRaiderId_ = 1;
    EntityId nextEntityId_ = 1;

    int32_t dungeonHeartHP_ = kMaxDungeonHeartHP;
    CampaignOutcome outcome_ = CampaignOutcome::InProgress;
    ObjectiveProgress objectives_{};
    bool waveActive_ = false;
    bool inNewCampaignSetup_ = false;
    int32_t lastGoldSeepage_ = 0;
    int32_t desertedCount_ = 0;

    double simTimeSeconds_ = 0.0;
    double accumulatorSeconds_ = 0.0;
    uint64_t tickCount_ = 0;
    int32_t speedMultiplier_ = 1;
    bool bloodDripsEnabled_ = true;
};

} // namespace devil::core
