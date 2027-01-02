#pragma once
#include "Core/CoreTypes.hpp"
#include "Core/WorldGrid.hpp"
#include <cstdint>
#include <functional>
#include <set>
#include <unordered_map>
#include <vector>

namespace devil::core {

/**
 * Hierarchical region pathfinder (Cluster A*) over WorldGrid.
 * Partitions the grid into kChunkSize x kChunkSize clusters, tracks connected
 * walkable regions per cluster, and links adjacent regions via border portals.
 * Mutations only rebuild dirty clusters via rebuildDirtyChunks().
 */
class DEVILCORE_API Pathfinder {
public:
    explicit Pathfinder(const WorldGrid& grid, int32_t clusterSize = kChunkSize);

    // Full build across all clusters.
    void rebuildAll();

    // Incremental rebuild for chunks mutated in WorldGrid.
    void rebuildDirtyChunks(const std::set<ChunkCoord>& dirtyChunks);

    // Returns true if tile material is traversable.
    bool isWalkable(int32_t x, int32_t y) const noexcept;

    // Fast cluster-region connectivity check.
    bool isReachable(TileCoord start, TileCoord goal) const;

    // Hierarchical A* path from start to goal (inclusive). Returns empty if unreachable.
    std::vector<TileCoord> findPath(TileCoord start, TileCoord goal) const;

    // Faction/door-aware traversal helpers (returns empty/false if unreachable).
    bool isReachableFiltered(TileCoord start, TileCoord goal,
                             const std::function<bool(TileCoord)>& canTraverse) const;
    std::vector<TileCoord> findPathFiltered(TileCoord start, TileCoord goal,
                                            const std::function<bool(TileCoord)>& canTraverse,
                                            const std::function<int32_t(TileCoord)>& stepCost = nullptr) const;
    // Breach-aware A*: tileCost(coord) <= 0 means impassable; > 0 is traversal/breach cost.
    std::vector<TileCoord> findBreachPath(TileCoord start, TileCoord goal,
                                          const std::function<int32_t(TileCoord)>& tileCost) const;

    int32_t clusterSize() const noexcept { return clusterSize_; }
    size_t regionCount() const noexcept { return regions_.size(); }
    int32_t regionIdAt(TileCoord coord) const noexcept;

private:
    struct RegionNode {
        int32_t id = -1;
        ChunkCoord chunk{0, 0};
        std::vector<int32_t> neighbors; // Adjacent region IDs across cluster portals
    };

    int32_t clustersX() const noexcept { return (grid_.width() + clusterSize_ - 1) / clusterSize_; }
    int32_t clustersY() const noexcept { return (grid_.height() + clusterSize_ - 1) / clusterSize_; }
    size_t tileIndex(int32_t x, int32_t y) const noexcept {
        return static_cast<size_t>(y * grid_.width() + x);
    }
    int32_t chunkKey(int32_t cx, int32_t cy) const noexcept { return cy * clustersX() + cx; }

    void buildClusterRegions(ChunkCoord chunk);
    void rebuildAllPortals();
    std::vector<int32_t> findRegionCorridor(int32_t startRegion, int32_t goalRegion) const;

    const WorldGrid& grid_;
    int32_t clusterSize_;
    std::vector<int32_t> tileToRegion_;
    std::unordered_map<int32_t, RegionNode> regions_;
    std::unordered_map<int32_t, std::vector<int32_t>> chunkRegions_;
    int32_t nextRegionId_ = 1;
};

} // namespace devil::core
