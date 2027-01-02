#pragma once
#include <cstdint>
#include <functional>
#include <string>

#ifndef DEVILCORE_API
#define DEVILCORE_API
#endif

namespace devil::core {

using EntityId = uint64_t;
using RoomId = uint64_t;
using ReservationId = uint64_t;
using FixedMilli = int64_t; // 1.000 displayed unit = 1000 raw milli-units

constexpr FixedMilli kMilliScale = 1000;
constexpr int32_t kDefaultTileSizeCm = 200; // 2 meters
constexpr int32_t kChunkSize = 16;          // 16 x 16 tiles per dirty chunk
constexpr int32_t kMaxRoomLevel = 10;

struct TileCoord {
    int32_t x = 0;
    int32_t y = 0;

    bool operator==(const TileCoord& o) const noexcept { return x == o.x && y == o.y; }
    bool operator!=(const TileCoord& o) const noexcept { return !(*this == o); }
    bool operator<(const TileCoord& o) const noexcept { return (y != o.y) ? (y < o.y) : (x < o.x); }
};

struct TileCoordHash {
    size_t operator()(const TileCoord& c) const noexcept {
        return std::hash<uint64_t>{}((static_cast<uint64_t>(static_cast<uint32_t>(c.y)) << 32) |
                                      static_cast<uint32_t>(c.x));
    }
};

struct ChunkCoord {
    int32_t cx = 0;
    int32_t cy = 0;

    bool operator==(const ChunkCoord& o) const noexcept { return cx == o.cx && cy == o.cy; }
    bool operator<(const ChunkCoord& o) const noexcept { return (cy != o.cy) ? (cy < o.cy) : (cx < o.cx); }
};

enum class Material : uint8_t {
    Bedrock = 0,     // Indestructible world edge / deep crust
    SolidRock,       // Unmineable at base tier (matches legacy OOB SolidRock)
    Dirt,            // Excavatable earth
    OreVein,         // Excavatable finite ore deposit
    FungalGround,    // Starter organic/fungal zone
    WaterSeep,       // Underground water source
    Empty,           // Excavated traversable floor
    Rubble,          // Collapsed debris
    Lava,            // Thermal hazard
    Breach,          // Active Nether rupture
    GoldSeam         // Excavatable finite gold seam
};

enum class HostileRole : uint8_t {
    Soldier = 0,
    Archer,
    Spellcaster,
    Tank
};

struct SpatialEnemy {
    EntityId id = 0;
    HostileRole role = HostileRole::Soldier;
    TileCoord tile{0, 0};
    int32_t hp = 100;
    int32_t maxHp = 100;
    int32_t attack = 12;
    bool blocksMovement = false;
    float moveAccum = 0.0f;
    double attackCooldownSec = 0.0;
    uint64_t portalId = 0;
};

enum class BossEncounterState : uint8_t {
    Idle = 0,
    Engaged,
    Vulnerable,
    Disengaging,
    Defeated
};

enum class BiomeId : uint8_t {
    Deephold = 0,
    SunkenRoots,
    CinderKilns,
    SaltCatacombs,
    HollowSanctum
};

enum class BossArenaNodeKind : uint8_t {
    Counterweight = 0,
    FeedingRoot,
    CoolingSluice,
    VocalPerch,
    FloodBasin,
    MotionLure,
    DebrisPile,
    ArenaBrazier,
    SluiceValve,
    SovereignPylon
};

struct BossArenaNode {
    uint64_t id = 0;
    BossArenaNodeKind kind = BossArenaNodeKind::Counterweight;
    TileCoord tile{0, 0};
    int32_t hp = 100;
    int32_t maxHp = 100;
    bool active = true;
    int32_t orderIndex = 0;
};

struct BossEncounterRuntime {
    int32_t missionNumber = 0;
    std::string bossId;
    TileCoord arenaMin{0, 0};
    TileCoord arenaMax{0, 0};
    int32_t hp = 0;
    int32_t maxHp = 0;
    int32_t phase = 1;
    int32_t maxPhases = 1;
    BossEncounterState state = BossEncounterState::Idle;
    float disengageTimerSec = 0.0f;
    float disengageDurationSec = 6.0f;
    float vulnerabilityTimerSec = 0.0f;
    int32_t revealedHintLevel = 0;
    bool gateUnlocked = false;
    TileCoord bossTile{0, 0};
    float moveAccum = 0.0f;
    float telegraphTimerSec = 0.0f;
    float attackCooldownSec = 0.0f;
    bool telegraphing = false;
    int32_t expectedOrderIndex = 0;
    std::vector<BossArenaNode> arenaNodes;
};

enum class FactionId : uint8_t {
    Neutral = 0,
    Player,
    Rival1,
    Rival2,
    Nether
};

struct EnemyPortal {
    uint64_t id = 0;
    TileCoord tile{0, 0};
    FactionId faction = FactionId::Nether;
};

enum class TrapKind : uint8_t {
    None = 0,
    Spike,
    Flame,
    Snare,
    Boulder
};

struct TrapInstance {
    uint64_t id = 0;
    TrapKind kind = TrapKind::Spike;
    FactionId owner = FactionId::Player;
    TileCoord tile{0, 0};
    int32_t charges = 3;
    int32_t damage = 45;
    float cooldownSec = 0.0f;
};

struct DoorInstance {
    uint64_t id = 0;
    FactionId owner = FactionId::Player;
    TileCoord tile{0, 0};
    uint8_t level = 1; // 1..10, scales like fortified walls
    int32_t hp = 517;
    int32_t maxHp = 517;
    bool locked = false; // Locked blocks player units too; enemies are ALWAYS blocked unless destroyed
};

enum class AttackAlertKind : uint8_t {
    None = 0,
    DungeonUnderAttack,
    WallsUnderAttack,
    DoorsUnderAttack,
    UnitsUnderAttack,
    HeartUnderAttack
};

struct AttackAlertEvent {
    AttackAlertKind kind = AttackAlertKind::None;
    TileCoord tile{0, 0};
    std::string message;
    double timestampSec = 0.0;
};

inline constexpr int32_t wallMaxHpForLevel(uint8_t wallLevel) noexcept {
    const int32_t lv = (wallLevel > 10) ? 10 : static_cast<int32_t>(wallLevel);
    return 250 + lv * 200; // Lv0=250, Lv1=450, ..., Lv10=2250
}

inline constexpr int32_t doorMaxHpForLevel(uint8_t doorLevel) noexcept {
    const uint8_t clamped = (doorLevel < 1) ? 1 : ((doorLevel > 10) ? 10 : doorLevel);
    const int32_t wallHp = wallMaxHpForLevel(clamped);
    // Doors are ~15% stronger than same-level walls so enemies attack doors rather than trivially bypassing via walls
    return wallHp + (wallHp * 15) / 100;
}

enum class Visibility : uint8_t {
    Unexplored = 0,
    Shrouded,
    Visible
};

enum class Hazard : uint8_t {
    None = 0,
    CollapseRisk,
    Gas,
    Heat,
    NetherMiasma,
    BreachActive
};

enum class ResourceType : uint8_t {
    Gold = 0,
    Stone,
    Ore,
    FungalTimber,
    Food,
    Water,
    ArcaneEssence,
    Knowledge,
    Count
};

enum class RoomType : uint8_t {
    None = 0,
    DungeonHeart,
    Treasury,
    Stockpile,
    Lair,
    AnimalPen,
    FeedHall,
    TrainingChamber,
    Archive,
    Forge,
    Infirmary,
    GuardPost,
    RitualChamber,
    Gatehouse,
    RecruitmentPortal,
    Prison
};

enum class SpeciesId : uint8_t {
    Delver = 0,
    IroncladBrute = 1,
    VeinStalker = 2,
    GlyphScribe = 3,
    CinderArbalest = 4,
    AshMarshal = 5,
    DeepSapper = 6,
    Runesmith = 7,
    BlightAlchemist = 8,
    CryptWarden = 9,
    HoundMaster = 10,
    VeilWeaver = 11,
    IronPionier = 12,
    OmenSeer = 13,
    PyreExecutioner = 14,
    Count = 15
};

struct SpawnQueueEntry {
    uint64_t queueId = 0;
    SpeciesId species = SpeciesId::Delver;
    FactionId owner = FactionId::Player;
    float totalDurationSec = 10.0f;
    float remainingSec = 10.0f;
};

struct RoomAuraUpgrade {
    std::string id = "upg_delver_heart_swiftness";
    bool researched = false;
    bool purchased = false;
    int32_t goldCost = 200;
    float speedMultiplier = 1.15f;
    float radiusTiles = 10.0f;
    bool heartCentered = true;
};

} // namespace devil::core
