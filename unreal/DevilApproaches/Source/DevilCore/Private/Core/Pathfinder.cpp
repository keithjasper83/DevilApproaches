#include "Core/Pathfinder.hpp"
#include <algorithm>
#include <cmath>
#include <queue>
#include <unordered_set>

namespace devil::core {

Pathfinder::Pathfinder(const WorldGrid& grid, int32_t clusterSize)
    : grid_(grid), clusterSize_(std::max(4, clusterSize)) {
    tileToRegion_.assign(static_cast<size_t>(grid_.width() * grid_.height()), -1);
    rebuildAll();
}

bool Pathfinder::isWalkable(int32_t x, int32_t y) const noexcept {
    if (!grid_.inBounds(x, y)) return false;
    Material m = grid_.getMaterial(x, y);
    return m == Material::Empty || m == Material::FungalGround || m == Material::Rubble || m == Material::WaterSeep;
}

int32_t Pathfinder::regionIdAt(TileCoord coord) const noexcept {
    if (!grid_.inBounds(coord.x, coord.y)) return -1;
    return tileToRegion_[tileIndex(coord.x, coord.y)];
}

void Pathfinder::rebuildAll() {
    tileToRegion_.assign(static_cast<size_t>(grid_.width() * grid_.height()), -1);
    regions_.clear();
    chunkRegions_.clear();
    nextRegionId_ = 1;

    for (int32_t cy = 0; cy < clustersY(); ++cy) {
        for (int32_t cx = 0; cx < clustersX(); ++cx) {
            buildClusterRegions({cx, cy});
        }
    }
    rebuildAllPortals();
}

void Pathfinder::rebuildDirtyChunks(const std::set<ChunkCoord>& dirtyChunks) {
    if (dirtyChunks.empty()) return;
    for (const auto& c : dirtyChunks) {
        if (c.cx < 0 || c.cy < 0 || c.cx >= clustersX() || c.cy >= clustersY()) continue;
        buildClusterRegions(c);
    }
    rebuildAllPortals();
}

void Pathfinder::buildClusterRegions(ChunkCoord chunk) {
    const int32_t key = chunkKey(chunk.cx, chunk.cy);
    auto oldIt = chunkRegions_.find(key);
    if (oldIt != chunkRegions_.end()) {
        for (int32_t rid : oldIt->second) {
            regions_.erase(rid);
        }
        oldIt->second.clear();
    }

    const int32_t x0 = chunk.cx * clusterSize_;
    const int32_t y0 = chunk.cy * clusterSize_;
    const int32_t x1 = std::min(x0 + clusterSize_, grid_.width());
    const int32_t y1 = std::min(y0 + clusterSize_, grid_.height());

    for (int32_t y = y0; y < y1; ++y) {
        for (int32_t x = x0; x < x1; ++x) {
            tileToRegion_[tileIndex(x, y)] = -1;
        }
    }

    static constexpr int32_t kDx[4] = {1, -1, 0, 0};
    static constexpr int32_t kDy[4] = {0, 0, 1, -1};

    std::vector<int32_t>& created = chunkRegions_[key];
    std::queue<TileCoord> q;

    for (int32_t y = y0; y < y1; ++y) {
        for (int32_t x = x0; x < x1; ++x) {
            if (!isWalkable(x, y) || tileToRegion_[tileIndex(x, y)] != -1) continue;

            const int32_t rid = nextRegionId_++;
            RegionNode node;
            node.id = rid;
            node.chunk = chunk;
            regions_.emplace(rid, node);
            created.push_back(rid);

            tileToRegion_[tileIndex(x, y)] = rid;
            q.push({x, y});
            while (!q.empty()) {
                TileCoord cur = q.front();
                q.pop();
                for (int i = 0; i < 4; ++i) {
                    const int32_t nx = cur.x + kDx[i];
                    const int32_t ny = cur.y + kDy[i];
                    if (nx < x0 || nx >= x1 || ny < y0 || ny >= y1) continue;
                    if (!isWalkable(nx, ny)) continue;
                    size_t nidx = tileIndex(nx, ny);
                    if (tileToRegion_[nidx] == -1) {
                        tileToRegion_[nidx] = rid;
                        q.push({nx, ny});
                    }
                }
            }
        }
    }
}

void Pathfinder::rebuildAllPortals() {
    for (auto& [id, node] : regions_) {
        node.neighbors.clear();
    }

    auto linkRegions = [&](int32_t a, int32_t b) {
        if (a <= 0 || b <= 0 || a == b) return;
        auto& na = regions_[a].neighbors;
        if (std::find(na.begin(), na.end(), b) == na.end()) na.push_back(b);
        auto& nb = regions_[b].neighbors;
        if (std::find(nb.begin(), nb.end(), a) == nb.end()) nb.push_back(a);
    };

    const int32_t cxs = clustersX();
    const int32_t cys = clustersY();

    // Vertical borders between (cx, cy) and (cx + 1, cy)
    for (int32_t cy = 0; cy < cys; ++cy) {
        const int32_t y0 = cy * clusterSize_;
        const int32_t y1 = std::min(y0 + clusterSize_, grid_.height());
        for (int32_t cx = 0; cx + 1 < cxs; ++cx) {
            const int32_t borderX = (cx + 1) * clusterSize_ - 1;
            for (int32_t y = y0; y < y1; ++y) {
                if (isWalkable(borderX, y) && isWalkable(borderX + 1, y)) {
                    linkRegions(tileToRegion_[tileIndex(borderX, y)],
                                tileToRegion_[tileIndex(borderX + 1, y)]);
                }
            }
        }
    }

    // Horizontal borders between (cx, cy) and (cx, cy + 1)
    for (int32_t cy = 0; cy + 1 < cys; ++cy) {
        const int32_t borderY = (cy + 1) * clusterSize_ - 1;
        for (int32_t cx = 0; cx < cxs; ++cx) {
            const int32_t x0 = cx * clusterSize_;
            const int32_t x1 = std::min(x0 + clusterSize_, grid_.width());
            for (int32_t x = x0; x < x1; ++x) {
                if (isWalkable(x, borderY) && isWalkable(x, borderY + 1)) {
                    linkRegions(tileToRegion_[tileIndex(x, borderY)],
                                tileToRegion_[tileIndex(x, borderY + 1)]);
                }
            }
        }
    }
}

std::vector<int32_t> Pathfinder::findRegionCorridor(int32_t startRegion, int32_t goalRegion) const {
    if (startRegion <= 0 || goalRegion <= 0) return {};
    if (startRegion == goalRegion) return {startRegion};

    auto goalIt = regions_.find(goalRegion);
    if (goalIt == regions_.end() || regions_.find(startRegion) == regions_.end()) return {};
    const ChunkCoord goalChunk = goalIt->second.chunk;

    auto heuristic = [&](int32_t rid) {
        const ChunkCoord c = regions_.at(rid).chunk;
        return std::abs(c.cx - goalChunk.cx) + std::abs(c.cy - goalChunk.cy);
    };

    struct Entry {
        int32_t f;
        int32_t g;
        int32_t id;
        bool operator>(const Entry& o) const noexcept {
            return (f != o.f) ? (f > o.f) : (id > o.id);
        }
    };

    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open;
    std::unordered_map<int32_t, int32_t> gScore;
    std::unordered_map<int32_t, int32_t> parent;

    gScore[startRegion] = 0;
    open.push({heuristic(startRegion), 0, startRegion});

    while (!open.empty()) {
        Entry cur = open.top();
        open.pop();
        if (cur.id == goalRegion) {
            std::vector<int32_t> corridor;
            for (int32_t r = goalRegion; r != startRegion; r = parent[r]) {
                corridor.push_back(r);
            }
            corridor.push_back(startRegion);
            std::reverse(corridor.begin(), corridor.end());
            return corridor;
        }
        if (cur.g > gScore[cur.id]) continue;

        for (int32_t nb : regions_.at(cur.id).neighbors) {
            int32_t tentG = cur.g + 1;
            auto it = gScore.find(nb);
            if (it == gScore.end() || tentG < it->second) {
                gScore[nb] = tentG;
                parent[nb] = cur.id;
                open.push({tentG + heuristic(nb), tentG, nb});
            }
        }
    }
    return {};
}

bool Pathfinder::isReachable(TileCoord start, TileCoord goal) const {
    if (!isWalkable(start.x, start.y) || !isWalkable(goal.x, goal.y)) return false;
    int32_t sr = regionIdAt(start);
    int32_t gr = regionIdAt(goal);
    return !findRegionCorridor(sr, gr).empty();
}

std::vector<TileCoord> Pathfinder::findPath(TileCoord start, TileCoord goal) const {
    if (!isWalkable(start.x, start.y) || !isWalkable(goal.x, goal.y)) return {};
    if (start == goal) return {start};

    const int32_t sr = regionIdAt(start);
    const int32_t gr = regionIdAt(goal);
    const std::vector<int32_t> corridorVec = findRegionCorridor(sr, gr);
    if (corridorVec.empty()) return {};

    std::unordered_set<int32_t> allowedRegions(corridorVec.begin(), corridorVec.end());

    struct Node {
        int32_t f;
        int32_t g;
        TileCoord coord;
        bool operator>(const Node& o) const noexcept {
            if (f != o.f) return f > o.f;
            return (coord.y != o.coord.y) ? (coord.y > o.coord.y) : (coord.x > o.coord.x);
        }
    };

    auto manhattan = [&](TileCoord a) {
        return std::abs(a.x - goal.x) + std::abs(a.y - goal.y);
    };

    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> open;
    std::unordered_map<TileCoord, int32_t, TileCoordHash> gScore;
    std::unordered_map<TileCoord, TileCoord, TileCoordHash> cameFrom;

    gScore[start] = 0;
    open.push({manhattan(start), 0, start});

    static constexpr int32_t kDx[4] = {1, -1, 0, 0};
    static constexpr int32_t kDy[4] = {0, 0, 1, -1};

    while (!open.empty()) {
        Node cur = open.top();
        open.pop();
        if (cur.coord == goal) {
            std::vector<TileCoord> path;
            for (TileCoord c = goal; c != start; c = cameFrom[c]) {
                path.push_back(c);
            }
            path.push_back(start);
            std::reverse(path.begin(), path.end());
            return path;
        }
        auto curGIt = gScore.find(cur.coord);
        if (curGIt != gScore.end() && cur.g > curGIt->second) continue;

        for (int i = 0; i < 4; ++i) {
            TileCoord nb{cur.coord.x + kDx[i], cur.coord.y + kDy[i]};
            if (!isWalkable(nb.x, nb.y)) continue;
            if (allowedRegions.count(regionIdAt(nb)) == 0) continue;

            int32_t tentG = cur.g + 1;
            auto it = gScore.find(nb);
            if (it == gScore.end() || tentG < it->second) {
                gScore[nb] = tentG;
                cameFrom[nb] = cur.coord;
                open.push({tentG + manhattan(nb), tentG, nb});
            }
        }
    }
    return {};
}

bool Pathfinder::isReachableFiltered(TileCoord start, TileCoord goal,
                                     const std::function<bool(TileCoord)>& canTraverse) const {
    if (!isReachable(start, goal)) return false;
    return !findPathFiltered(start, goal, canTraverse, nullptr).empty();
}

std::vector<TileCoord> Pathfinder::findPathFiltered(TileCoord start, TileCoord goal,
                                                    const std::function<bool(TileCoord)>& canTraverse,
                                                    const std::function<int32_t(TileCoord)>& stepCost) const {
    if (!grid_.inBounds(start.x, start.y) || !grid_.inBounds(goal.x, goal.y)) return {};
    if (canTraverse && (!canTraverse(start) || !canTraverse(goal))) return {};
    if (start == goal) return {start};

    struct Node {
        int32_t f;
        int32_t g;
        TileCoord coord;
        bool operator>(const Node& o) const noexcept {
            if (f != o.f) return f > o.f;
            return (coord.y != o.coord.y) ? (coord.y > o.coord.y) : (coord.x > o.coord.x);
        }
    };

    auto manhattan = [&](TileCoord a) {
        return std::abs(a.x - goal.x) + std::abs(a.y - goal.y);
    };

    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> open;
    std::unordered_map<TileCoord, int32_t, TileCoordHash> gScore;
    std::unordered_map<TileCoord, TileCoord, TileCoordHash> cameFrom;

    gScore[start] = 0;
    open.push({manhattan(start), 0, start});

    static constexpr int32_t kDx[4] = {1, -1, 0, 0};
    static constexpr int32_t kDy[4] = {0, 0, 1, -1};

    while (!open.empty()) {
        Node cur = open.top();
        open.pop();
        if (cur.coord == goal) {
            std::vector<TileCoord> path;
            for (TileCoord c = goal; c != start; c = cameFrom[c]) {
                path.push_back(c);
            }
            path.push_back(start);
            std::reverse(path.begin(), path.end());
            return path;
        }
        auto curGIt = gScore.find(cur.coord);
        if (curGIt != gScore.end() && cur.g > curGIt->second) continue;

        for (int i = 0; i < 4; ++i) {
            TileCoord nb{cur.coord.x + kDx[i], cur.coord.y + kDy[i]};
            if (!grid_.inBounds(nb.x, nb.y)) continue;
            if (canTraverse && !canTraverse(nb)) continue;
            const int32_t cost = stepCost ? std::max(1, stepCost(nb)) : 1;
            const int32_t tentG = cur.g + cost;
            auto it = gScore.find(nb);
            if (it == gScore.end() || tentG < it->second) {
                gScore[nb] = tentG;
                cameFrom[nb] = cur.coord;
                open.push({tentG + manhattan(nb), tentG, nb});
            }
        }
    }
    return {};
}

std::vector<TileCoord> Pathfinder::findBreachPath(TileCoord start, TileCoord goal,
                                                  const std::function<int32_t(TileCoord)>& tileCost) const {
    if (!grid_.inBounds(start.x, start.y) || !grid_.inBounds(goal.x, goal.y) || !tileCost) return {};
    if (start == goal) return {start};

    struct Node {
        int32_t f;
        int32_t g;
        TileCoord coord;
        bool operator>(const Node& o) const noexcept {
            if (f != o.f) return f > o.f;
            return (coord.y != o.coord.y) ? (coord.y > o.coord.y) : (coord.x > o.coord.x);
        }
    };

    auto manhattan = [&](TileCoord a) {
        return std::abs(a.x - goal.x) + std::abs(a.y - goal.y);
    };

    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> open;
    std::unordered_map<TileCoord, int32_t, TileCoordHash> gScore;
    std::unordered_map<TileCoord, TileCoord, TileCoordHash> cameFrom;

    gScore[start] = 0;
    open.push({manhattan(start), 0, start});

    static constexpr int32_t kDx[4] = {1, -1, 0, 0};
    static constexpr int32_t kDy[4] = {0, 0, 1, -1};

    while (!open.empty()) {
        Node cur = open.top();
        open.pop();
        if (cur.coord == goal) {
            std::vector<TileCoord> path;
            for (TileCoord c = goal; c != start; c = cameFrom[c]) {
                path.push_back(c);
            }
            path.push_back(start);
            std::reverse(path.begin(), path.end());
            return path;
        }
        auto curGIt = gScore.find(cur.coord);
        if (curGIt != gScore.end() && cur.g > curGIt->second) continue;

        for (int i = 0; i < 4; ++i) {
            TileCoord nb{cur.coord.x + kDx[i], cur.coord.y + kDy[i]};
            if (!grid_.inBounds(nb.x, nb.y)) continue;
            const int32_t cost = tileCost(nb);
            if (cost <= 0) continue;
            const int32_t tentG = cur.g + cost;
            auto it = gScore.find(nb);
            if (it == gScore.end() || tentG < it->second) {
                gScore[nb] = tentG;
                cameFrom[nb] = cur.coord;
                open.push({tentG + manhattan(nb), tentG, nb});
            }
        }
    }
    return {};
}

} // namespace devil::core
