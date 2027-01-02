#pragma once
#include "Core/CoreTypes.hpp"
#include "Core/DeterministicRng.hpp"
#include <vector>
#include <set>

namespace devil::core {

struct CellState {
    Material material = Material::Dirt;
    bool fortified = false;
    FactionId owner = FactionId::Neutral;
    RoomId roomId = 0;
    Visibility visibility = Visibility::Unexplored;
    uint16_t condition = 1000; // 0..1000
    int32_t reserve = 0;       // finite extractable units
    Hazard hazard = Hazard::None;
    uint8_t wallLevel = 0;     // 0 = unfortified, 1..10 = fortified wall stage
    int32_t wallHp = 250;      // current wall HP (scales with wallLevel)
    int32_t wallMaxHp = 250;   // max wall HP (wallMaxHpForLevel(wallLevel))
};

struct WorldGenReport {
    bool valid = false;
    TileCoord heartCoord{0, 0};
    int32_t reachableOreCells = 0;
    int32_t reachableFungalCells = 0;
    int32_t reachableWaterCells = 0;
};

class DEVILCORE_API WorldGrid {
public:
    WorldGrid(int32_t width, int32_t height, int32_t tileSizeCm = kDefaultTileSizeCm);

    int32_t width() const noexcept { return width_; }
    int32_t height() const noexcept { return height_; }
    int32_t tileSizeCm() const noexcept { return tileSizeCm_; }
    bool inBounds(int32_t x, int32_t y) const noexcept;
    TileCoord worldCmToTile(float worldXCm, float worldYCm) const noexcept;

    // Layer getters/setters (OOB safely returns SolidRock / Neutral / RoomId 0)
    Material getMaterial(int32_t x, int32_t y) const noexcept;
    void setMaterial(int32_t x, int32_t y, Material mat);

    FactionId getOwner(int32_t x, int32_t y) const noexcept;
    void setOwner(int32_t x, int32_t y, FactionId owner);

    RoomId getRoomId(int32_t x, int32_t y) const noexcept;
    void setRoomId(int32_t x, int32_t y, RoomId roomId);

    Visibility getVisibility(int32_t x, int32_t y) const noexcept;
    void revealRadius(int32_t cx, int32_t cy, int32_t radius);

    const CellState* getCell(int32_t x, int32_t y) const noexcept;
    void setCell(int32_t x, int32_t y, const CellState& cell);

    // Domain rules (legacy-equivalent dig & claim semantics)
    bool digTile(int32_t x, int32_t y, int32_t* outExtractedReserve = nullptr);
    bool mineGoldSeamChunk(int32_t x, int32_t y, int32_t maxExtract, int32_t* outExtracted = nullptr, bool* outExhausted = nullptr);
    bool digWorldCm(float worldXCm, float worldYCm, int32_t* outExtractedReserve = nullptr);
    bool claimTile(int32_t x, int32_t y, FactionId faction, bool requireAdjacency = true);
    bool fortifyTile(int32_t x, int32_t y, FactionId faction);
    bool upgradeWallTile(int32_t x, int32_t y, FactionId faction);
    bool damageWallTile(int32_t x, int32_t y, int32_t damage, bool* outDestroyed = nullptr);

    // Dirty chunk tracking
    std::set<ChunkCoord> consumeDirtyChunks();
    size_t dirtyChunkCount() const noexcept { return dirtyChunks_.size(); }

    // Seeded generator with guaranteed reachable starter resources
    WorldGenReport generateSeeded(uint64_t seed);
    WorldGenReport generateSeededForBiome(uint64_t seed, BiomeId biome, int32_t missionNumber = 1);
    std::vector<TileCoord> placeEnemyPortals(TileCoord heart, DeterministicRng& rng,
                                             int32_t desiredCount = 2,
                                             int32_t minStraightLineDist = 30);
    WorldGenReport validateStarterConnectivity(TileCoord heart) const;

private:
    size_t idx(int32_t x, int32_t y) const noexcept { return static_cast<size_t>(y * width_ + x); }
    void markDirty(int32_t x, int32_t y);
    bool hasOwnedNeighbor(int32_t x, int32_t y, FactionId faction) const noexcept;

    int32_t width_;
    int32_t height_;
    int32_t tileSizeCm_;
    std::vector<CellState> cells_;
    std::set<ChunkCoord> dirtyChunks_;
};

} // namespace devil::core
