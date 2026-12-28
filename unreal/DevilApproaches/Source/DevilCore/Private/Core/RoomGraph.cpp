#include "Core/RoomGraph.hpp"
#include <algorithm>
#include <queue>

namespace devil::core {

RoomGraph::RoomGraph(WorldGrid& grid) : grid_(grid) {}

bool RoomGraph::isAdjacent(const TileCoord& a, const TileCoord& b) noexcept {
    return (std::abs(a.x - b.x) + std::abs(a.y - b.y)) == 1;
}

std::vector<std::set<TileCoord>> RoomGraph::connectedComponents(const std::set<TileCoord>& cells) const {
    std::vector<std::set<TileCoord>> comps;
    std::set<TileCoord> visited;
    constexpr int32_t dx[4] = {1, -1, 0, 0};
    constexpr int32_t dy[4] = {0, 0, 1, -1};

    for (const auto& start : cells) {
        if (visited.count(start)) continue;
        std::set<TileCoord> comp;
        std::queue<TileCoord> q;
        q.push(start);
        visited.insert(start);
        while (!q.empty()) {
            TileCoord cur = q.front();
            q.pop();
            comp.insert(cur);
            for (int i = 0; i < 4; ++i) {
                TileCoord nb{cur.x + dx[i], cur.y + dy[i]};
                if (cells.count(nb) && !visited.count(nb)) {
                    visited.insert(nb);
                    q.push(nb);
                }
            }
        }
        comps.push_back(std::move(comp));
    }
    return comps;
}

RoomId RoomGraph::paintTiles(RoomType type, FactionId owner, const std::vector<TileCoord>& tiles) {
    if (type == RoomType::None || owner == FactionId::Neutral) return 0;

    std::set<TileCoord> validNew;
    for (const auto& tc : tiles) {
        if (!grid_.inBounds(tc.x, tc.y)) continue;
        if (grid_.getMaterial(tc.x, tc.y) != Material::Empty) continue;
        if (grid_.getOwner(tc.x, tc.y) != owner) continue;
        if (grid_.getRoomId(tc.x, tc.y) != 0) continue; // never steal occupied tile silently
        validNew.insert(tc);
    }
    if (validNew.empty()) return 0;

    // Discover all existing compatible rooms adjacent to any validNew tile
    std::set<RoomId> touching;
    constexpr int32_t dx[4] = {1, -1, 0, 0};
    constexpr int32_t dy[4] = {0, 0, 1, -1};
    for (const auto& tc : validNew) {
        for (int i = 0; i < 4; ++i) {
            RoomId nbId = grid_.getRoomId(tc.x + dx[i], tc.y + dy[i]);
            if (nbId == 0) continue;
            auto it = rooms_.find(nbId);
            if (it != rooms_.end() && it->second.type == type && it->second.owner == owner) {
                touching.insert(nbId);
            }
        }
    }

    RoomId targetId = 0;
    if (touching.empty()) {
        targetId = nextRoomId_++;
        RoomInstance inst;
        inst.id = targetId;
        inst.type = type;
        inst.owner = owner;
        inst.level = 0;
        inst.cells = validNew;
        rooms_[targetId] = std::move(inst);
    } else {
        // ADR-006 deterministic merge: keep lowest RoomID and retain LOWEST level (no free upgrades)
        targetId = *touching.begin();
        RoomInstance& target = rooms_[targetId];
        int32_t minLevel = target.level;
        uint16_t minCond = target.condition;
        for (RoomId otherId : touching) {
            if (otherId == targetId) continue;
            RoomInstance& other = rooms_[otherId];
            minLevel = std::min(minLevel, other.level);
            minCond = std::min(minCond, other.condition);
            for (const auto& c : other.cells) {
                target.cells.insert(c);
                grid_.setRoomId(c.x, c.y, targetId);
            }
            rooms_.erase(otherId);
        }
        target.level = minLevel;
        target.condition = minCond;
        for (const auto& c : validNew) {
            target.cells.insert(c);
        }
    }

    for (const auto& c : validNew) {
        grid_.setRoomId(c.x, c.y, targetId);
    }
    return targetId;
}

bool RoomGraph::removeTiles(const std::vector<TileCoord>& tiles) {
    std::set<RoomId> affected;
    for (const auto& tc : tiles) {
        RoomId rid = grid_.getRoomId(tc.x, tc.y);
        if (rid == 0) continue;
        auto it = rooms_.find(rid);
        if (it == rooms_.end()) continue;
        if (it->second.type == RoomType::DungeonHeart) continue; // core protected
        it->second.cells.erase(tc);
        grid_.setRoomId(tc.x, tc.y, 0);
        affected.insert(rid);
    }

    for (RoomId rid : affected) {
        auto it = rooms_.find(rid);
        if (it == rooms_.end()) continue;
        if (it->second.cells.empty()) {
            rooms_.erase(it);
            continue;
        }
        auto comps = connectedComponents(it->second.cells);
        if (comps.size() <= 1) continue;

        // Deterministic sort: largest component first, tie-break by lowest cell coord
        std::sort(comps.begin(), comps.end(), [](const auto& a, const auto& b) {
            if (a.size() != b.size()) return a.size() > b.size();
            return *a.begin() < *b.begin();
        });

        it->second.cells = std::move(comps[0]);
        const RoomType rType = it->second.type;
        const FactionId rOwner = it->second.owner;
        const int32_t rLevel = it->second.level;
        const uint16_t rCond = it->second.condition;

        for (size_t i = 1; i < comps.size(); ++i) {
            RoomId newId = nextRoomId_++;
            RoomInstance split;
            split.id = newId;
            split.type = rType;
            split.owner = rOwner;
            split.level = rLevel;
            split.condition = rCond;
            split.cells = std::move(comps[i]);
            for (const auto& c : split.cells) {
                grid_.setRoomId(c.x, c.y, newId);
            }
            rooms_[newId] = std::move(split);
        }
    }
    return !affected.empty();
}

bool RoomGraph::upgradeRoom(RoomId id) {
    auto it = rooms_.find(id);
    if (it == rooms_.end() || it->second.level >= kMaxRoomLevel) return false;
    ++it->second.level;
    it->second.upgradeProgress = 0.0f;
    return true;
}

bool RoomGraph::setUpgradeProgress(RoomId id, float progress01) {
    auto it = rooms_.find(id);
    if (it == rooms_.end()) return false;
    it->second.upgradeProgress = std::clamp(progress01, 0.0f, 1.0f);
    return true;
}

bool RoomGraph::applyDamage(RoomId id, uint16_t amount) {
    auto it = rooms_.find(id);
    if (it == rooms_.end()) return false;
    it->second.condition = (amount >= it->second.condition) ? 0 : static_cast<uint16_t>(it->second.condition - amount);
    return true;
}

bool RoomGraph::repair(RoomId id, uint16_t amount) {
    auto it = rooms_.find(id);
    if (it == rooms_.end()) return false;
    uint32_t next = static_cast<uint32_t>(it->second.condition) + amount;
    it->second.condition = static_cast<uint16_t>(std::min<uint32_t>(1000, next));
    return true;
}

const RoomInstance* RoomGraph::getRoom(RoomId id) const noexcept {
    auto it = rooms_.find(id);
    return (it != rooms_.end()) ? &it->second : nullptr;
}

bool RoomGraph::verifyInvariants() const {
    for (const auto& [rid, room] : rooms_) {
        if (room.id != rid || room.cells.empty()) return false;
        if (room.level < 0 || room.level > kMaxRoomLevel) return false;
        for (const auto& c : room.cells) {
            if (grid_.getRoomId(c.x, c.y) != rid) return false;
        }
    }
    return true;
}

void RoomGraph::restoreState(const std::map<RoomId, RoomInstance>& rooms, RoomId nextRoomId) {
    rooms_ = rooms;
    nextRoomId_ = (nextRoomId == 0) ? 1 : nextRoomId;
}

} // namespace devil::core
