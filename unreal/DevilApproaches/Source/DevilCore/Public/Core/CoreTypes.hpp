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
};

enum class FactionId : uint8_t {
    Neutral = 0,
    Player,
    Rival1,
    Rival2,
    Nether
};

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

} // namespace devil::core
