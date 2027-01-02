#include "Core/WorldGrid.hpp"
#include <algorithm>
#include <cmath>
#include <queue>

namespace devil::core {

WorldGrid::WorldGrid(int32_t width, int32_t height, int32_t tileSizeCm)
    : width_(std::max(1, width)),
      height_(std::max(1, height)),
      tileSizeCm_(std::max(1, tileSizeCm)),
      cells_(static_cast<size_t>(width_ * height_)) {}

bool WorldGrid::inBounds(int32_t x, int32_t y) const noexcept {
    return x >= 0 && x < width_ && y >= 0 && y < height_;
}

TileCoord WorldGrid::worldCmToTile(float worldXCm, float worldYCm) const noexcept {
    return {
        static_cast<int32_t>(std::floor(worldXCm / static_cast<float>(tileSizeCm_))),
        static_cast<int32_t>(std::floor(worldYCm / static_cast<float>(tileSizeCm_)))
    };
}

Material WorldGrid::getMaterial(int32_t x, int32_t y) const noexcept {
    // Matches legacy Level::getTile OOB convention: SolidRock
    return inBounds(x, y) ? cells_[idx(x, y)].material : Material::SolidRock;
}

void WorldGrid::setMaterial(int32_t x, int32_t y, Material mat) {
    if (!inBounds(x, y)) return;
    cells_[idx(x, y)].material = mat;
    markDirty(x, y);
}

FactionId WorldGrid::getOwner(int32_t x, int32_t y) const noexcept {
    return inBounds(x, y) ? cells_[idx(x, y)].owner : FactionId::Neutral;
}

void WorldGrid::setOwner(int32_t x, int32_t y, FactionId owner) {
    if (!inBounds(x, y)) return;
    cells_[idx(x, y)].owner = owner;
    markDirty(x, y);
}

RoomId WorldGrid::getRoomId(int32_t x, int32_t y) const noexcept {
    return inBounds(x, y) ? cells_[idx(x, y)].roomId : 0;
}

void WorldGrid::setRoomId(int32_t x, int32_t y, RoomId roomId) {
    if (!inBounds(x, y)) return;
    cells_[idx(x, y)].roomId = roomId;
    markDirty(x, y);
}

Visibility WorldGrid::getVisibility(int32_t x, int32_t y) const noexcept {
    return inBounds(x, y) ? cells_[idx(x, y)].visibility : Visibility::Unexplored;
}

void WorldGrid::revealRadius(int32_t cx, int32_t cy, int32_t radius) {
    if (radius < 0) return;
    const int32_t r2 = radius * radius;
    const int32_t minX = std::max(0, cx - radius);
    const int32_t maxX = std::min(width_ - 1, cx + radius);
    const int32_t minY = std::max(0, cy - radius);
    const int32_t maxY = std::min(height_ - 1, cy + radius);
    for (int32_t y = minY; y <= maxY; ++y) {
        const int32_t dy = y - cy;
        for (int32_t x = minX; x <= maxX; ++x) {
            const int32_t dx = x - cx;
            if (dx * dx + dy * dy <= r2) {
                CellState& cell = cells_[idx(x, y)];
                if (cell.visibility != Visibility::Visible) {
                    cell.visibility = Visibility::Visible;
                    markDirty(x, y);
                }
            }
        }
    }
}

const CellState* WorldGrid::getCell(int32_t x, int32_t y) const noexcept {
    return inBounds(x, y) ? &cells_[idx(x, y)] : nullptr;
}

void WorldGrid::setCell(int32_t x, int32_t y, const CellState& cell) {
    if (!inBounds(x, y)) return;
    cells_[idx(x, y)] = cell;
    markDirty(x, y);
}

bool WorldGrid::digTile(int32_t x, int32_t y, int32_t* outExtractedReserve) {
    if (!inBounds(x, y)) return false;
    CellState& cell = cells_[idx(x, y)];
    if (cell.material != Material::Dirt && cell.material != Material::OreVein &&
        cell.material != Material::GoldSeam && cell.material != Material::Rubble) {
        return false;
    }
    if (outExtractedReserve) *outExtractedReserve = cell.reserve;
    cell.reserve = 0;
    cell.fortified = false;
    cell.wallLevel = 0;
    cell.material = Material::Empty;
    cell.visibility = Visibility::Visible;
    markDirty(x, y);

    // Reveal immediate orthogonal neighbors
    constexpr int32_t dx[4] = {1, -1, 0, 0};
    constexpr int32_t dy[4] = {0, 0, 1, -1};
    for (int i = 0; i < 4; ++i) {
        int32_t nx = x + dx[i];
        int32_t ny = y + dy[i];
        if (inBounds(nx, ny) && cells_[idx(nx, ny)].visibility == Visibility::Unexplored) {
            cells_[idx(nx, ny)].visibility = Visibility::Visible;
            markDirty(nx, ny);
        }
    }
    return true;
}

bool WorldGrid::mineGoldSeamChunk(int32_t x, int32_t y, int32_t maxExtract, int32_t* outExtracted, bool* outExhausted) {
    if (!inBounds(x, y)) return false;
    CellState& cell = cells_[idx(x, y)];
    if (cell.material != Material::GoldSeam) {
        return false;
    }

    const int32_t chunk = std::max(1, maxExtract);
    const int32_t extracted = std::min(cell.reserve, chunk);
    cell.reserve = std::max(0, cell.reserve - extracted);
    if (outExtracted) *outExtracted = extracted;

    const bool exhausted = (cell.reserve <= 0);
    if (outExhausted) *outExhausted = exhausted;

    cell.visibility = Visibility::Visible;
    if (exhausted) {
        cell.fortified = false;
        cell.wallLevel = 0;
        cell.material = Material::Empty;

        constexpr int32_t dx[4] = {1, -1, 0, 0};
        constexpr int32_t dy[4] = {0, 0, 1, -1};
        for (int i = 0; i < 4; ++i) {
            const int32_t nx = x + dx[i];
            const int32_t ny = y + dy[i];
            if (inBounds(nx, ny) && cells_[idx(nx, ny)].visibility == Visibility::Unexplored) {
                cells_[idx(nx, ny)].visibility = Visibility::Visible;
                markDirty(nx, ny);
            }
        }
    }
    markDirty(x, y);
    return true;
}

bool WorldGrid::digWorldCm(float worldXCm, float worldYCm, int32_t* outExtractedReserve) {
    TileCoord tc = worldCmToTile(worldXCm, worldYCm);
    return digTile(tc.x, tc.y, outExtractedReserve);
}

bool WorldGrid::hasOwnedNeighbor(int32_t x, int32_t y, FactionId faction) const noexcept {
    constexpr int32_t dx[4] = {1, -1, 0, 0};
    constexpr int32_t dy[4] = {0, 0, 1, -1};
    for (int i = 0; i < 4; ++i) {
        int32_t nx = x + dx[i];
        int32_t ny = y + dy[i];
        if (inBounds(nx, ny) && cells_[idx(nx, ny)].owner == faction) return true;
    }
    return false;
}

bool WorldGrid::claimTile(int32_t x, int32_t y, FactionId faction, bool requireAdjacency) {
    if (!inBounds(x, y) || faction == FactionId::Neutral) return false;
    CellState& cell = cells_[idx(x, y)];
    if (cell.material == Material::Bedrock || cell.material == Material::SolidRock ||
        cell.material == Material::Lava || cell.material == Material::WaterSeep) {
        return false; // Water pockets and unbreakable stone can never be claimed
    }
    if (requireAdjacency && !hasOwnedNeighbor(x, y, faction)) {
        return false;
    }
    cell.owner = faction;
    markDirty(x, y);
    return true;
}

bool WorldGrid::fortifyTile(int32_t x, int32_t y, FactionId faction) {
    if (!inBounds(x, y) || faction == FactionId::Neutral) return false;
    CellState& cell = cells_[idx(x, y)];
    if (cell.material == Material::Empty ||
        cell.material == Material::WaterSeep ||
        cell.material == Material::Bedrock ||
        cell.material == Material::SolidRock ||
        cell.material == Material::Lava) {
        return false;
    }
    if (cell.owner != faction) {
        if (cell.owner != FactionId::Neutral || !hasOwnedNeighbor(x, y, faction)) {
            return false;
        }
        cell.owner = faction;
    }
    cell.fortified = true;
    cell.wallLevel = std::max<uint8_t>(1, std::min<uint8_t>(10, cell.wallLevel));
    cell.wallMaxHp = wallMaxHpForLevel(cell.wallLevel);
    cell.wallHp = cell.wallMaxHp;
    cell.condition = 1000;
    markDirty(x, y);
    return true;
}

bool WorldGrid::upgradeWallTile(int32_t x, int32_t y, FactionId faction) {
    if (!inBounds(x, y) || faction == FactionId::Neutral) return false;
    CellState& cell = cells_[idx(x, y)];
    if (!cell.fortified || cell.owner != faction || cell.wallLevel >= 10) return false;
    if (cell.material == Material::Empty ||
        cell.material == Material::WaterSeep ||
        cell.material == Material::Bedrock ||
        cell.material == Material::SolidRock ||
        cell.material == Material::Lava) {
        return false;
    }
    if (cell.wallLevel == 0) {
        cell.wallLevel = 1;
    }
    ++cell.wallLevel;
    cell.wallMaxHp = wallMaxHpForLevel(cell.wallLevel);
    cell.wallHp = cell.wallMaxHp;
    cell.condition = 1000;
    markDirty(x, y);
    return true;
}

bool WorldGrid::damageWallTile(int32_t x, int32_t y, int32_t damage, bool* outDestroyed) {
    if (outDestroyed) *outDestroyed = false;
    if (!inBounds(x, y) || damage <= 0) return false;
    CellState& cell = cells_[idx(x, y)];
    if (cell.material == Material::Empty || cell.material == Material::WaterSeep ||
        cell.material == Material::Bedrock || cell.material == Material::SolidRock ||
        cell.material == Material::Lava) {
        return false;
    }
    if (cell.wallMaxHp <= 0) {
        cell.wallMaxHp = wallMaxHpForLevel(cell.wallLevel);
        cell.wallHp = cell.wallMaxHp;
    }
    cell.wallHp = std::max(0, cell.wallHp - damage);
    cell.condition = static_cast<uint16_t>((cell.wallHp * 1000) / std::max(1, cell.wallMaxHp));
    if (cell.wallHp <= 0) {
        cell.material = Material::Empty;
        cell.fortified = false;
        cell.wallLevel = 0;
        cell.owner = FactionId::Neutral;
        cell.wallHp = 0;
        cell.condition = 0;
        cell.visibility = Visibility::Visible;
        if (outDestroyed) *outDestroyed = true;
    }
    markDirty(x, y);
    return true;
}

void WorldGrid::markDirty(int32_t x, int32_t y) {
    const int32_t cx = x / kChunkSize;
    const int32_t cy = y / kChunkSize;
    dirtyChunks_.insert({cx, cy});

    const int32_t lx = x % kChunkSize;
    const int32_t ly = y % kChunkSize;
    if (lx == 0 && cx > 0) dirtyChunks_.insert({cx - 1, cy});
    if (lx == kChunkSize - 1 && (cx + 1) * kChunkSize < width_) dirtyChunks_.insert({cx + 1, cy});
    if (ly == 0 && cy > 0) dirtyChunks_.insert({cx, cy - 1});
    if (ly == kChunkSize - 1 && (cy + 1) * kChunkSize < height_) dirtyChunks_.insert({cx, cy + 1});
}

std::set<ChunkCoord> WorldGrid::consumeDirtyChunks() {
    std::set<ChunkCoord> out;
    out.swap(dirtyChunks_);
    return out;
}

WorldGenReport WorldGrid::generateSeeded(uint64_t seed) {
    return generateSeededForBiome(seed, BiomeId::Deephold, 1);
}

WorldGenReport WorldGrid::generateSeededForBiome(uint64_t seed, BiomeId biome, int32_t missionNumber) {
    DeterministicRng rng(DeterministicRng::deriveStreamSeed(seed, rng_streams::kWorldGen));
    dirtyChunks_.clear();

    const double rockChance = (biome == BiomeId::SunkenRoots) ? 0.22 :
                              (biome == BiomeId::HollowSanctum) ? 0.18 : 0.14;

    // Base fill: Bedrock perimeter, Dirt interior, pockets of SolidRock
    for (int32_t y = 0; y < height_; ++y) {
        for (int32_t x = 0; x < width_; ++x) {
            CellState& c = cells_[idx(x, y)];
            c = CellState{};
            if (x == 0 || y == 0 || x == width_ - 1 || y == height_ - 1) {
                c.material = Material::Bedrock;
            } else if (rng.nextUnitDouble() < rockChance) {
                c.material = Material::SolidRock;
            } else {
                c.material = Material::Dirt;
            }
        }
    }

    // Heart cavern (5x5 carved safe start near center)
    const int32_t hx = width_ / 2;
    const int32_t hy = height_ / 2;
    for (int32_t dy = -2; dy <= 2; ++dy) {
        for (int32_t dx = -2; dx <= 2; ++dx) {
            int32_t x = hx + dx;
            int32_t y = hy + dy;
            if (inBounds(x, y)) {
                CellState& c = cells_[idx(x, y)];
                c.material = Material::Empty;
                c.owner = FactionId::Player;
                c.visibility = Visibility::Visible;
            }
        }
    }

    // Guarantee starter ore veins, fungal patch, and water seep within excavatable distance
    auto placeCluster = [&](Material mat, int32_t count, int32_t minDist, int32_t maxDist, int32_t reservePerCell) {
        int32_t attempts = 0;
        int32_t placed = 0;
        while (placed < count && attempts < 200) {
            ++attempts;
            int32_t cx = hx + rng.rangeInt(-maxDist, maxDist);
            int32_t cy = hy + rng.rangeInt(-maxDist, maxDist);
            int32_t dist = std::abs(cx - hx) + std::abs(cy - hy);
            if (dist < minDist || dist > maxDist || !inBounds(cx, cy)) continue;
            if (cx <= 1 || cy <= 1 || cx >= width_ - 2 || cy >= height_ - 2) continue;
            CellState& c = cells_[idx(cx, cy)];
            if (c.material == Material::Empty || c.material == Material::Bedrock) continue;
            c.material = mat;
            c.reserve = reservePerCell;
            ++placed;
        }
    };

    placeCluster(Material::OreVein, 6, 4, 10, 300);
    placeCluster(Material::GoldSeam, 4, 8, 22, 800);
    placeCluster(Material::FungalGround, 4, 4, 10, 200);
    placeCluster(Material::WaterSeep, 3, 4, 10, 500);

    // Starter GoldSeam 2 diggable Dirt tiles east of the Heart reveal (radius 4)
    const TileCoord starterGold{std::min(width_ - 2, hx + 6), hy};
    for (int32_t dx = 2; dx <= 5; ++dx) {
        const int32_t tx = hx + dx;
        if (inBounds(tx, hy) && cells_[idx(tx, hy)].material != Material::Empty) {
            cells_[idx(tx, hy)].material = Material::Dirt;
            cells_[idx(tx, hy)].reserve = 0;
        }
    }
    if (inBounds(starterGold.x, starterGold.y)) {
        cells_[idx(starterGold.x, starterGold.y)].material = Material::GoldSeam;
        cells_[idx(starterGold.x, starterGold.y)].reserve = 1000;
        cells_[idx(starterGold.x, starterGold.y)].visibility = Visibility::Visible;
    }

    // Random dead-end cavern pockets & shallow-water pockets (unclaimable 6-inch water or dry alcoves)
    auto carveDeadEndPocket = [&](int32_t startX, int32_t startY, int32_t steps, bool flooded) {
        int32_t px = startX;
        int32_t py = startY;
        constexpr int32_t kDx[4] = {1, -1, 0, 0};
        constexpr int32_t kDy[4] = {0, 0, 1, -1};
        int32_t dir = rng.rangeInt(0, 3);
        for (int32_t s = 0; s < steps; ++s) {
            if (px <= 2 || py <= 2 || px >= width_ - 3 || py >= height_ - 3) break;
            if (std::abs(px - hx) <= 3 && std::abs(py - hy) <= 3) break;
            CellState& c = cells_[idx(px, py)];
            if (c.material != Material::GoldSeam && c.material != Material::OreVein) {
                c.material = flooded ? Material::WaterSeep : Material::Empty;
                c.owner = FactionId::Neutral;
                c.fortified = false;
                c.wallLevel = 0;
                c.reserve = flooded ? 200 : 0;
            }
            if (rng.rangeInt(0, 2) == 0) {
                dir = rng.rangeInt(0, 3);
            }
            px += kDx[dir];
            py += kDy[dir];
        }
    };
    const int32_t pocketCount = rng.rangeInt(4, 7);
    for (int32_t p = 0; p < pocketCount; ++p) {
        const int32_t sx = rng.rangeInt(4, std::max(4, width_ - 5));
        const int32_t sy = rng.rangeInt(4, std::max(4, height_ - 5));
        const bool flooded = (p == 0) || (rng.rangeInt(0, 99) < 60);
        carveDeadEndPocket(sx, sy, rng.rangeInt(4, 8), flooded);
    }
    // Guarantee one discoverable shallow-water dead-end pocket ~5-8 tiles south of the Heart
    if (hy + 6 < height_ - 3) {
        carveDeadEndPocket(hx, hy + 5, 5, true);
    }

    // Biome-specific terrain features (beyond Shallow Holds / Deephold)
    if (biome == BiomeId::SunkenRoots) {
        // Basalt Warrens: volcanic Lava pockets + extra FungalGround
        placeCluster(Material::Lava, 4 + (missionNumber % 4), 10, 26, 0);
        placeCluster(Material::FungalGround, 4, 6, 16, 200);
    } else if (biome == BiomeId::CinderKilns) {
        // Flooded Sluices: wide WaterSeep channels + crossing causeways
        const int32_t chanY = std::clamp(hy - 8, 3, height_ - 4);
        for (int32_t x = std::max(3, hx - 14); x <= std::min(width_ - 4, hx + 14); ++x) {
            if (std::abs(x - hx) <= 1) continue; // Dry causeway
            CellState& wc = cells_[idx(x, chanY)];
            if (wc.material != Material::Bedrock && wc.material != Material::GoldSeam && wc.material != Material::OreVein) {
                wc.material = Material::WaterSeep;
                wc.reserve = 300;
            }
        }
    } else if (biome == BiomeId::SaltCatacombs) {
        // Ossuary Vaults: Rubble chambers + OreVein/GoldSeam caches
        placeCluster(Material::Rubble, 8, 8, 28, 0);
        placeCluster(Material::OreVein, 4, 10, 24, 350);
    } else if (biome == BiomeId::HollowSanctum) {
        // Nether Sanctum: Lava/Breach ribs
        placeCluster(Material::Lava, 5, 12, 30, 0);
        placeCluster(Material::Breach, 3, 14, 32, 0);
    }

    // Ensure clear excavatable corridor rays from heart toward all 4 directions so resources are never rock-sealed
    auto carveDirtIfRock = [&](int32_t x, int32_t y) {
        if (inBounds(x, y) && cells_[idx(x, y)].material == Material::SolidRock) {
            cells_[idx(x, y)].material = Material::Dirt;
        }
    };
    for (int32_t y = std::max(1, hy - 10); y <= std::min(height_ - 2, hy + 10); ++y) {
        for (int32_t x = std::max(1, hx - 10); x <= std::min(width_ - 2, hx + 10); ++x) {
            if (std::abs(x - hx) <= 2 || std::abs(y - hy) <= 2) {
                carveDirtIfRock(x, y);
            }
        }
    }

    // Also clear rock immediately touching guaranteed starter nodes
    for (int32_t y = 1; y < height_ - 1; ++y) {
        for (int32_t x = 1; x < width_ - 1; ++x) {
            Material m = cells_[idx(x, y)].material;
            if (m == Material::OreVein || m == Material::GoldSeam || m == Material::FungalGround || m == Material::WaterSeep) {
                carveDirtIfRock(x + 1, y);
                carveDirtIfRock(x - 1, y);
                carveDirtIfRock(x, y + 1);
                carveDirtIfRock(x, y - 1);
            }
        }
    }

    // Mark entire map dirty on initial gen
    for (int32_t cy = 0; cy * kChunkSize < height_; ++cy) {
        for (int32_t cx = 0; cx * kChunkSize < width_; ++cx) {
            dirtyChunks_.insert({cx, cy});
        }
    }

    return validateStarterConnectivity({hx, hy});
}

std::vector<TileCoord> WorldGrid::placeEnemyPortals(TileCoord heart, DeterministicRng& rng,
                                                    int32_t desiredCount, int32_t minStraightLineDist) {
    std::vector<TileCoord> portals;
    if (width_ < 12 || height_ < 12 || desiredCount <= 0) return portals;

    const int32_t minX = 3;
    const int32_t maxX = width_ - 4;
    const int32_t minY = 3;
    const int32_t maxY = height_ - 4;

    // Candidate corners/edges sorted by distance from heart
    std::vector<TileCoord> candidates = {
        {minX, minY},
        {maxX, maxY},
        {maxX, minY},
        {minX, maxY},
        {heart.x, minY},
        {heart.x, maxY},
        {minX, heart.y},
        {maxX, heart.y}
    };

    // Deterministic rotation based on rng
    const int32_t rot = rng.rangeInt(0, 3);
    std::rotate(candidates.begin(), candidates.begin() + rot, candidates.end());

    auto distSq = [](TileCoord a, TileCoord b) -> int64_t {
        const int64_t dx = static_cast<int64_t>(a.x - b.x);
        const int64_t dy = static_cast<int64_t>(a.y - b.y);
        return dx * dx + dy * dy;
    };
    const int64_t minDSq = static_cast<int64_t>(minStraightLineDist) * static_cast<int64_t>(minStraightLineDist);

    for (const TileCoord& cand : candidates) {
        if (static_cast<int32_t>(portals.size()) >= desiredCount) break;
        if (distSq(cand, heart) < minDSq) continue;
        bool tooCloseToOther = false;
        for (const TileCoord& existing : portals) {
            if (distSq(cand, existing) < 100) {
                tooCloseToOther = true;
                break;
            }
        }
        if (tooCloseToOther) continue;
        portals.push_back(cand);
    }

    // Fallback if grid is too small for minStraightLineDist
    if (portals.empty()) {
        TileCoord best = candidates.front();
        int64_t bestD = -1;
        for (const TileCoord& cand : candidates) {
            const int64_t d = distSq(cand, heart);
            if (d > bestD) {
                bestD = d;
                best = cand;
            }
        }
        portals.push_back(best);
    }

    // Carve 3x3 Nether portal chamber and a 1-tile subterranean approach corridor toward Heart ring
    for (const TileCoord& p : portals) {
        for (int32_t dy = -1; dy <= 1; ++dy) {
            for (int32_t dx = -1; dx <= 1; ++dx) {
                const int32_t cx = p.x + dx;
                const int32_t cy = p.y + dy;
                if (inBounds(cx, cy)) {
                    CellState& c = cells_[idx(cx, cy)];
                    if (c.material != Material::Bedrock) {
                        c.material = Material::Empty;
                        c.fortified = false;
                        c.wallLevel = 0;
                        markDirty(cx, cy);
                    }
                }
            }
        }

        // Carve 1-tile approach corridor to the edge of the 5x5 Heart cavern
        int32_t cx = p.x;
        int32_t cy = p.y;
        while (std::abs(cx - heart.x) > 2 || std::abs(cy - heart.y) > 2) {
            if (std::abs(cx - heart.x) >= std::abs(cy - heart.y) && std::abs(cx - heart.x) > 2) {
                cx += (heart.x > cx) ? 1 : -1;
            } else if (std::abs(cy - heart.y) > 2) {
                cy += (heart.y > cy) ? 1 : -1;
            } else {
                break;
            }
            if (inBounds(cx, cy)) {
                CellState& c = cells_[idx(cx, cy)];
                if (c.material != Material::Bedrock && c.owner != FactionId::Player) {
                    if (c.material != Material::WaterSeep && c.material != Material::GoldSeam && c.material != Material::OreVein) {
                        c.material = Material::Empty;
                        c.fortified = false;
                        c.wallLevel = 0;
                        markDirty(cx, cy);
                    }
                }
            }
        }
    }

    return portals;
}

WorldGenReport WorldGrid::validateStarterConnectivity(TileCoord heart) const {
    WorldGenReport report;
    report.heartCoord = heart;
    if (!inBounds(heart.x, heart.y)) return report;

    std::vector<uint8_t> visited(cells_.size(), 0);
    std::queue<TileCoord> q;
    q.push(heart);
    visited[idx(heart.x, heart.y)] = 1;

    constexpr int32_t dx[4] = {1, -1, 0, 0};
    constexpr int32_t dy[4] = {0, 0, 1, -1};

    while (!q.empty()) {
        TileCoord cur = q.front();
        q.pop();
        Material m = cells_[idx(cur.x, cur.y)].material;
        if (m == Material::OreVein) ++report.reachableOreCells;
        if (m == Material::FungalGround) ++report.reachableFungalCells;
        if (m == Material::WaterSeep) ++report.reachableWaterCells;

        for (int i = 0; i < 4; ++i) {
            int32_t nx = cur.x + dx[i];
            int32_t ny = cur.y + dy[i];
            if (!inBounds(nx, ny)) continue;
            size_t ni = idx(nx, ny);
            if (visited[ni]) continue;
            Material nm = cells_[ni].material;
            // Reachable via Empty, Dirt, Rubble, OreVein, FungalGround, WaterSeep (diggable/traversable)
            if (nm == Material::Bedrock || nm == Material::SolidRock || nm == Material::Lava) continue;
            visited[ni] = 1;
            q.push({nx, ny});
        }
    }

    report.valid = (report.reachableOreCells >= 1 &&
                    report.reachableFungalCells >= 1 &&
                    report.reachableWaterCells >= 1);
    return report;
}

} // namespace devil::core
