#pragma once
#include "Core/CoreTypes.hpp"
#include "Core/WorldGrid.hpp"
#include <map>
#include <set>
#include <vector>

namespace devil::core {

struct RoomInstance {
    RoomId id = 0;
    RoomType type = RoomType::None;
    FactionId owner = FactionId::Neutral;
    int32_t level = 0; // 0..10 inclusive
    float upgradeProgress = 0.0f; // 0..1
    uint16_t condition = 1000;    // 0..1000 structural health
    std::set<TileCoord> cells;
};

class DEVILCORE_API RoomGraph {
public:
    explicit RoomGraph(WorldGrid& grid);

    // Creates a new room or expands/merges adjacent compatible rooms.
    // Merge policy (ADR-006): lower RoomID kept, LOWER level retained (no free upgrade).
    RoomId paintTiles(RoomType type, FactionId owner, const std::vector<TileCoord>& tiles);

    // Removes tiles from existing room(s). If removal disconnects a room,
    // BFS splits components deterministically; largest retains original RoomID.
    bool removeTiles(const std::vector<TileCoord>& tiles);

    // Upgrades room level by 1 up to kMaxRoomLevel (10).
    bool upgradeRoom(RoomId id);
    bool setUpgradeProgress(RoomId id, float progress01);

    // Damage overlays any level; repair restores condition without resetting level.
    bool applyDamage(RoomId id, uint16_t amount);
    bool repair(RoomId id, uint16_t amount);

    const RoomInstance* getRoom(RoomId id) const noexcept;
    const std::map<RoomId, RoomInstance>& allRooms() const noexcept { return rooms_; }
    size_t roomCount() const noexcept { return rooms_.size(); }
    RoomId nextRoomId() const noexcept { return nextRoomId_; }

    // Structural invariant check: every room cell agrees with WorldGrid::getRoomId.
    bool verifyInvariants() const;

    // Restores serialized room graph state (caller must restore WorldGrid cells first).
    void restoreState(const std::map<RoomId, RoomInstance>& rooms, RoomId nextRoomId);

    // Clears all room records and resets nextRoomId_ (does not modify grid cells).
    void clear() noexcept {
        rooms_.clear();
        nextRoomId_ = 1;
    }

private:
    static bool isAdjacent(const TileCoord& a, const TileCoord& b) noexcept;
    std::vector<std::set<TileCoord>> connectedComponents(const std::set<TileCoord>& cells) const;

    WorldGrid& grid_;
    std::map<RoomId, RoomInstance> rooms_;
    RoomId nextRoomId_ = 1;
};

} // namespace devil::core
