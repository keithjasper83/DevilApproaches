#include "Core/SaveSerializer.hpp"
#include "Core/RosterUtils.hpp"
#include <algorithm>
#include <cstring>
#include <set>
#include <string>

namespace devil::core {

namespace {
template <typename T>
void appendPOD(std::vector<uint8_t>& buf, const T& val) {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(&val);
    buf.insert(buf.end(), p, p + sizeof(T));
}

template <typename T>
bool readPOD(const std::vector<uint8_t>& buf, size_t& offset, T& out) {
    if (offset > buf.size() || sizeof(T) > buf.size() - offset) return false;
    std::memcpy(&out, buf.data() + offset, sizeof(T));
    offset += sizeof(T);
    return true;
}

bool hasRemainingBytesForCount(const std::vector<uint8_t>& buf,
                                 size_t offset,
                                 uint64_t count,
                                 size_t minBytesPerElem) noexcept {
    if (offset > buf.size() || minBytesPerElem == 0) return false;
    const size_t remaining = buf.size() - offset;
    return count <= static_cast<uint64_t>(remaining / minBytesPerElem);
}

void appendString(std::vector<uint8_t>& buf, const std::string& s) {
    const uint32_t len = static_cast<uint32_t>(s.size());
    appendPOD(buf, len);
    if (len > 0) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s.data());
        buf.insert(buf.end(), p, p + len);
    }
}

bool readString(const std::vector<uint8_t>& buf, size_t& offset, std::string& out) {
    uint32_t len = 0;
    if (!readPOD(buf, offset, len)) return false;
    if (len > 1024 * 1024 || offset > buf.size() || static_cast<size_t>(len) > buf.size() - offset) return false;
    out.assign(reinterpret_cast<const char*>(buf.data() + offset), len);
    offset += len;
    return true;
}
} // namespace

uint64_t SaveSerializer::fnv1a64(const std::vector<uint8_t>& data) noexcept {
    uint64_t hash = 14695981039346656037ULL;
    for (uint8_t b : data) {
        hash ^= b;
        hash *= 1099511628211ULL;
    }
    return hash;
}

SaveBlob SaveSerializer::serializeSnapshot(
    uint64_t masterSeed,
    double simTimeSec,
    const WorldGrid& grid,
    const Economy& economy,
    const RoomGraph& rooms,
    const std::map<EntityId, Creature>& creatures,
    const JobScheduler& scheduler,
    const PenSimulation& pens,
    const EncounterDirector& director,
    const CampaignMetaSnapshot& meta) {
    SaveBlob blob;
    blob.magic = SaveBlob::kMagic;
    blob.version = SaveBlob::kCurrentVersion;
    std::vector<uint8_t>& p = blob.payload;

    // Header metadata
    appendPOD(p, masterSeed);
    appendPOD(p, simTimeSec);

    // 1. WorldGrid (all cell layers: material, fortified, owner, roomId, visibility, condition, reserve, hazard)
    const int32_t w = grid.width();
    const int32_t h = grid.height();
    const int32_t ts = grid.tileSizeCm();
    appendPOD(p, w);
    appendPOD(p, h);
    appendPOD(p, ts);

    for (int32_t y = 0; y < h; ++y) {
        for (int32_t x = 0; x < w; ++x) {
            const CellState* c = grid.getCell(x, y);
            const uint8_t fort = c->fortified ? 1u : 0u;
            appendPOD(p, c->material);
            appendPOD(p, fort);
            appendPOD(p, c->owner);
            appendPOD(p, c->roomId);
            appendPOD(p, c->visibility);
            appendPOD(p, c->condition);
            appendPOD(p, c->reserve);
            appendPOD(p, c->hazard);
            appendPOD(p, c->wallLevel);
        }
    }

    // 2. Economy
    for (size_t i = 0; i < static_cast<size_t>(ResourceType::Count); ++i) {
        auto rt = static_cast<ResourceType>(i);
        const FixedMilli bal = economy.getBalance(rt);
        const FixedMilli cap = economy.getCapacity(rt);
        appendPOD(p, bal);
        appendPOD(p, cap);
    }

    // 3. RoomGraph
    const RoomId nextRoomId = rooms.nextRoomId();
    const uint64_t roomCount = static_cast<uint64_t>(rooms.allRooms().size());
    appendPOD(p, nextRoomId);
    appendPOD(p, roomCount);
    for (const auto& [rid, room] : rooms.allRooms()) {
        appendPOD(p, room.id);
        appendPOD(p, room.type);
        appendPOD(p, room.owner);
        appendPOD(p, room.level);
        appendPOD(p, room.upgradeProgress);
        appendPOD(p, room.condition);
        const uint64_t cellCount = static_cast<uint64_t>(room.cells.size());
        appendPOD(p, cellCount);
        for (const auto& tc : room.cells) {
            appendPOD(p, tc.x);
            appendPOD(p, tc.y);
        }
    }

    // 4. Creature roster
    const uint64_t creatureCount = static_cast<uint64_t>(creatures.size());
    appendPOD(p, creatureCount);
    for (const auto& [eid, c] : creatures) {
        appendPOD(p, eid);
        const SpeciesId species = c.species();
        const FactionId owner = c.owner();
        const int32_t level = c.level();
        const int64_t xp = c.xp();
        const int32_t morale = c.morale();
        const int32_t loyalty = c.loyalty();
        const int32_t hunger = c.hunger();
        const int32_t fatigue = c.fatigue();
        const float needsAccum = c.needsAccumSec();
        const uint8_t left = c.hasLeft() ? 1u : 0u;
        appendPOD(p, species);
        appendPOD(p, owner);
        appendPOD(p, level);
        appendPOD(p, xp);
        appendPOD(p, morale);
        appendPOD(p, loyalty);
        appendPOD(p, hunger);
        appendPOD(p, fatigue);
        appendPOD(p, needsAccum);
        appendPOD(p, left);
        appendString(p, c.name());
        appendPOD(p, c.stats());
        appendPOD(p, c.ceilings());
        const uint64_t unlockCount = static_cast<uint64_t>(c.researchUnlocks().size());
        appendPOD(p, unlockCount);
        for (const auto& u : c.researchUnlocks()) {
            appendString(p, u);
        }
    }

    // 5. JobScheduler
    const JobId nextJobId = scheduler.nextJobId();
    const uint64_t jobCount = static_cast<uint64_t>(scheduler.allJobs().size());
    appendPOD(p, nextJobId);
    appendPOD(p, jobCount);
    for (const auto& [jid, job] : scheduler.allJobs()) {
        appendPOD(p, jid);
        appendPOD(p, job.id);
        appendPOD(p, job.kind);
        appendPOD(p, job.owner);
        appendPOD(p, job.priority);
        appendPOD(p, job.target.x);
        appendPOD(p, job.target.y);
        appendPOD(p, job.roomId);
        appendPOD(p, job.requiredWork);
        appendPOD(p, job.progress);
        appendPOD(p, job.assignedWorker);
        appendPOD(p, job.state);
    }
    const uint64_t assignCount = static_cast<uint64_t>(scheduler.workerAssignments().size());
    appendPOD(p, assignCount);
    for (const auto& [wid, jid] : scheduler.workerAssignments()) {
        appendPOD(p, wid);
        appendPOD(p, jid);
    }

    // 6. PenSimulation
    const BeastId nextBeastId = pens.nextBeastId();
    const uint64_t penCount = static_cast<uint64_t>(pens.allPens().size());
    appendPOD(p, nextBeastId);
    appendPOD(p, penCount);
    for (const auto& [rid, pen] : pens.allPens()) {
        appendPOD(p, rid);
        appendPOD(p, pen.roomId);
        appendPOD(p, pen.capacity);
        appendPOD(p, pen.hygiene);
        appendPOD(p, pen.feedStored);
        appendPOD(p, pen.breedCooldown);
        appendPOD(p, pen.tickAccumSec);
        const uint64_t beastCount = static_cast<uint64_t>(pen.beasts.size());
        appendPOD(p, beastCount);
        for (const auto& b : pen.beasts) {
            appendPOD(p, b.id);
            appendPOD(p, b.ageSeconds);
            appendPOD(p, b.growth);
            appendPOD(p, b.hunger);
            appendPOD(p, b.health);
            appendPOD(p, b.stage);
        }
    }

    // 7. EncounterDirector
    const uint64_t encRng = director.rngState();
    const double nextCheck = director.nextScheduleCheckSec();
    const uint64_t nextEncId = director.nextEncounterId();
    const uint64_t schedCount = static_cast<uint64_t>(director.scheduled().size());
    appendPOD(p, encRng);
    appendPOD(p, nextCheck);
    appendPOD(p, nextEncId);
    appendPOD(p, schedCount);
    for (const auto& e : director.scheduled()) {
        appendPOD(p, e.encounterId);
        appendPOD(p, e.kind);
        appendPOD(p, e.triggerTimeSec);
        appendPOD(p, e.warnTimeSec);
        appendPOD(p, e.threatBudget);
        const uint8_t warned = e.warned ? 1u : 0u;
        const uint8_t triggered = e.triggered ? 1u : 0u;
        appendPOD(p, warned);
        appendPOD(p, triggered);
    }

    // 8. Campaign meta state (Heart HP, outcome, objectives, raiders, RNG streams)
    appendPOD(p, meta.dungeonHeartHP);
    appendPOD(p, meta.maxDungeonHeartHP);
    appendPOD(p, meta.outcome);
    appendPOD(p, meta.objectives.tilesExcavatedOrClaimed);
    appendPOD(p, meta.objectives.roomsBuilt);
    appendPOD(p, meta.objectives.creaturesHired);
    appendPOD(p, meta.objectives.raidWavesRepelled);

    const uint64_t raiderCount = static_cast<uint64_t>(meta.activeRaiders.size());
    appendPOD(p, raiderCount);
    for (const auto& r : meta.activeRaiders) {
        appendPOD(p, r.raiderId);
        appendPOD(p, r.waveKind);
        appendPOD(p, r.hp);
        appendPOD(p, r.maxHp);
        appendPOD(p, r.attack);
        appendPOD(p, r.attackCooldownSec);
        appendPOD(p, r.tile.x);
        appendPOD(p, r.tile.y);
        appendPOD(p, r.moveAccum);
        appendPOD(p, r.portalId);
    }

    const uint64_t seenCount = static_cast<uint64_t>(meta.raidsSeen.size());
    appendPOD(p, seenCount);
    for (const auto& s : meta.raidsSeen) {
        appendPOD(p, s.kind);
        appendPOD(p, s.threatBudget);
        appendPOD(p, s.spawnedAtSeconds);
    }

    appendPOD(p, meta.nextRaiderId);
    appendPOD(p, meta.nextEntityId);
    appendPOD(p, meta.tickCount);
    appendPOD(p, meta.speedMultiplier);
    const uint8_t waveActive = meta.waveActive ? 1u : 0u;
    appendPOD(p, waveActive);
    appendPOD(p, meta.desertedCount);
    appendPOD(p, meta.lootRngState);
    appendPOD(p, meta.penRngState);
    const uint8_t genValid = meta.genReport.valid ? 1u : 0u;
    appendPOD(p, genValid);
    appendPOD(p, meta.genReport.heartCoord.x);
    appendPOD(p, meta.genReport.heartCoord.y);
    appendPOD(p, meta.genReport.reachableOreCells);
    appendPOD(p, meta.genReport.reachableFungalCells);
    appendPOD(p, meta.genReport.reachableWaterCells);

    const uint64_t floorGoldCount = static_cast<uint64_t>(meta.floorGold.size());
    appendPOD(p, floorGoldCount);
    for (const auto& [coord, amount] : meta.floorGold) {
        appendPOD(p, coord.x);
        appendPOD(p, coord.y);
        appendPOD(p, amount);
    }

    appendPOD(p, meta.nameRngState);
    const uint8_t bloodDrips = meta.bloodDripsEnabled ? 1u : 0u;
    appendPOD(p, bloodDrips);

    appendPOD(p, meta.nextSpawnQueueId);
    const uint64_t spawnCount = static_cast<uint64_t>(meta.spawnQueue.size());
    appendPOD(p, spawnCount);
    for (const auto& sq : meta.spawnQueue) {
        appendPOD(p, sq.queueId);
        appendPOD(p, sq.species);
        appendPOD(p, sq.owner);
        appendPOD(p, sq.totalDurationSec);
        appendPOD(p, sq.remainingSec);
    }

    const uint64_t carryCount = static_cast<uint64_t>(meta.workerCarryGold.size());
    appendPOD(p, carryCount);
    for (const auto& [eid, amt] : meta.workerCarryGold) {
        appendPOD(p, eid);
        appendPOD(p, amt);
    }

    // 9. v5 fields: wallHp/wallMaxHp, defenses, portals, spatial enemies, unit positions, mission & boss state
    for (int32_t y = 0; y < h; ++y) {
        for (int32_t x = 0; x < w; ++x) {
            const CellState* c = grid.getCell(x, y);
            appendPOD(p, c->wallHp);
            appendPOD(p, c->wallMaxHp);
        }
    }
    appendPOD(p, meta.craftedDoors);
    const uint64_t cTrapCount = static_cast<uint64_t>(meta.craftedTraps.size());
    appendPOD(p, cTrapCount);
    for (const auto& [tk, cnt] : meta.craftedTraps) {
        appendPOD(p, tk);
        appendPOD(p, cnt);
    }
    appendPOD(p, meta.nextDefenseId);

    const uint64_t doorCount = static_cast<uint64_t>(meta.doors.size());
    appendPOD(p, doorCount);
    for (const auto& [tc, d] : meta.doors) {
        appendPOD(p, tc.x);
        appendPOD(p, tc.y);
        appendPOD(p, d.id);
        appendPOD(p, d.owner);
        appendPOD(p, d.tile.x);
        appendPOD(p, d.tile.y);
        appendPOD(p, d.level);
        appendPOD(p, d.hp);
        appendPOD(p, d.maxHp);
        const uint8_t locked = d.locked ? 1u : 0u;
        appendPOD(p, locked);
    }

    const uint64_t trapCount = static_cast<uint64_t>(meta.traps.size());
    appendPOD(p, trapCount);
    for (const auto& [tc, t] : meta.traps) {
        appendPOD(p, tc.x);
        appendPOD(p, tc.y);
        appendPOD(p, t.id);
        appendPOD(p, t.kind);
        appendPOD(p, t.owner);
        appendPOD(p, t.tile.x);
        appendPOD(p, t.tile.y);
        appendPOD(p, t.charges);
        appendPOD(p, t.damage);
        appendPOD(p, t.cooldownSec);
    }

    const uint64_t portalCount = static_cast<uint64_t>(meta.enemyPortals.size());
    appendPOD(p, portalCount);
    for (const auto& ep : meta.enemyPortals) {
        appendPOD(p, ep.id);
        appendPOD(p, ep.tile.x);
        appendPOD(p, ep.tile.y);
        appendPOD(p, ep.faction);
    }
    appendPOD(p, meta.nextPortalId);

    const uint64_t spatialCount = static_cast<uint64_t>(meta.spatialEnemies.size());
    appendPOD(p, spatialCount);
    for (const auto& se : meta.spatialEnemies) {
        appendPOD(p, se.id);
        appendPOD(p, se.role);
        appendPOD(p, se.tile.x);
        appendPOD(p, se.tile.y);
        appendPOD(p, se.hp);
        appendPOD(p, se.maxHp);
        appendPOD(p, se.attack);
        const uint8_t blk = se.blocksMovement ? 1u : 0u;
        appendPOD(p, blk);
        appendPOD(p, se.moveAccum);
        appendPOD(p, se.attackCooldownSec);
        appendPOD(p, se.portalId);
    }
    appendPOD(p, meta.nextSpatialEnemyId);

    const uint64_t wPosCount = static_cast<uint64_t>(meta.workerTilePositions.size());
    appendPOD(p, wPosCount);
    for (const auto& [eid, tc] : meta.workerTilePositions) {
        appendPOD(p, eid);
        appendPOD(p, tc.x);
        appendPOD(p, tc.y);
    }

    appendPOD(p, meta.currentMission);
    appendPOD(p, meta.currentBiome);
    appendPOD(p, meta.dungeonGateCoord.x);
    appendPOD(p, meta.dungeonGateCoord.y);
    const uint8_t gateClaimed = meta.dungeonGateClaimed ? 1u : 0u;
    appendPOD(p, gateClaimed);

    appendString(p, meta.delverSpeedUpgrade.id);
    const uint8_t upgRes = meta.delverSpeedUpgrade.researched ? 1u : 0u;
    const uint8_t upgPur = meta.delverSpeedUpgrade.purchased ? 1u : 0u;
    const uint8_t upgHeart = meta.delverSpeedUpgrade.heartCentered ? 1u : 0u;
    appendPOD(p, upgRes);
    appendPOD(p, upgPur);
    appendPOD(p, meta.delverSpeedUpgrade.goldCost);
    appendPOD(p, meta.delverSpeedUpgrade.speedMultiplier);
    appendPOD(p, meta.delverSpeedUpgrade.radiusTiles);
    appendPOD(p, upgHeart);

    const auto& be = meta.bossEncounter;
    appendPOD(p, be.missionNumber);
    appendString(p, be.bossId);
    appendPOD(p, be.arenaMin.x);
    appendPOD(p, be.arenaMin.y);
    appendPOD(p, be.arenaMax.x);
    appendPOD(p, be.arenaMax.y);
    appendPOD(p, be.hp);
    appendPOD(p, be.maxHp);
    appendPOD(p, be.phase);
    appendPOD(p, be.maxPhases);
    appendPOD(p, be.state);
    appendPOD(p, be.disengageTimerSec);
    appendPOD(p, be.disengageDurationSec);
    appendPOD(p, be.vulnerabilityTimerSec);
    appendPOD(p, be.revealedHintLevel);
    const uint8_t gateUnl = be.gateUnlocked ? 1u : 0u;
    appendPOD(p, gateUnl);
    appendPOD(p, be.bossTile.x);
    appendPOD(p, be.bossTile.y);
    appendPOD(p, be.moveAccum);
    appendPOD(p, be.telegraphTimerSec);
    appendPOD(p, be.attackCooldownSec);
    const uint8_t tele = be.telegraphing ? 1u : 0u;
    appendPOD(p, tele);
    appendPOD(p, be.expectedOrderIndex);
    const uint64_t nodeCount = static_cast<uint64_t>(be.arenaNodes.size());
    appendPOD(p, nodeCount);
    for (const auto& n : be.arenaNodes) {
        appendPOD(p, n.id);
        appendPOD(p, n.kind);
        appendPOD(p, n.tile.x);
        appendPOD(p, n.tile.y);
        appendPOD(p, n.hp);
        appendPOD(p, n.maxHp);
        const uint8_t nAct = n.active ? 1u : 0u;
        appendPOD(p, nAct);
        appendPOD(p, n.orderIndex);
    }

    blob.checksum = fnv1a64(p);
    return blob;
}

bool SaveSerializer::deserializeSnapshot(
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
    CampaignMetaSnapshot& outMeta) {
    if (blob.magic != SaveBlob::kMagic || (blob.version != 2 && blob.version != 3 && blob.version != 4 && blob.version != 5)) return false;
    if (fnv1a64(blob.payload) != blob.checksum) return false;
    const bool isV3OrNewer = (blob.version >= 3);
    const bool isV4 = (blob.version >= 4);
    const bool isV5 = (blob.version >= 5);

    size_t offset = 0;
    const auto& p = blob.payload;
    if (!readPOD(p, offset, outMasterSeed)) return false;
    if (!readPOD(p, offset, outSimTimeSec)) return false;

    // 1. WorldGrid
    int32_t w = 0, h = 0, ts = 0;
    if (!readPOD(p, offset, w) || !readPOD(p, offset, h) || !readPOD(p, offset, ts)) return false;
    if (w <= 0 || h <= 0 || ts <= 0) return false;

    constexpr size_t kMinCellBytesBase =
        sizeof(Material) + sizeof(uint8_t) + sizeof(FactionId) + sizeof(RoomId) +
        sizeof(Visibility) + sizeof(uint16_t) + sizeof(int32_t) + sizeof(Hazard);
    const size_t minCellBytes = kMinCellBytesBase + (isV4 ? sizeof(uint8_t) : 0);
    const uint64_t totalCells = static_cast<uint64_t>(w) * static_cast<uint64_t>(h);
    if (!hasRemainingBytesForCount(p, offset, totalCells, minCellBytes)) return false;

    outGrid = WorldGrid(w, h, ts);
    for (int32_t y = 0; y < h; ++y) {
        for (int32_t x = 0; x < w; ++x) {
            CellState cell{};
            uint8_t fort = 0;
            if (!readPOD(p, offset, cell.material) ||
                !readPOD(p, offset, fort) ||
                !readPOD(p, offset, cell.owner) ||
                !readPOD(p, offset, cell.roomId) ||
                !readPOD(p, offset, cell.visibility) ||
                !readPOD(p, offset, cell.condition) ||
                !readPOD(p, offset, cell.reserve) ||
                !readPOD(p, offset, cell.hazard)) {
                return false;
            }
            cell.fortified = (fort != 0);
            if (isV4) {
                if (!readPOD(p, offset, cell.wallLevel)) return false;
                if (!cell.fortified) {
                    cell.wallLevel = 0;
                } else {
                    cell.wallLevel = std::clamp<uint8_t>(cell.wallLevel, 1, 10);
                }
            } else {
                cell.wallLevel = cell.fortified ? 1 : 0;
            }
            cell.wallMaxHp = wallMaxHpForLevel(cell.wallLevel);
            cell.wallHp = std::max(1, (static_cast<int32_t>(cell.condition) * cell.wallMaxHp) / 1000);
            outGrid.setCell(x, y, cell);
        }
    }

    // 2. Economy
    outEconomy = Economy{};
    for (size_t i = 0; i < static_cast<size_t>(ResourceType::Count); ++i) {
        FixedMilli bal = 0, cap = 0;
        if (!readPOD(p, offset, bal) || !readPOD(p, offset, cap)) return false;
        auto rt = static_cast<ResourceType>(i);
        outEconomy.setCapacity(rt, cap);
        outEconomy.add(rt, bal);
    }

    // 3. RoomGraph
    RoomId nextRoomId = 1;
    uint64_t roomCount = 0;
    if (!readPOD(p, offset, nextRoomId) || !readPOD(p, offset, roomCount)) return false;
    constexpr size_t kMinRoomBytes =
        sizeof(RoomId) + sizeof(RoomType) + sizeof(FactionId) +
        sizeof(int32_t) * 2 + sizeof(uint16_t) + sizeof(uint64_t);
    if (!hasRemainingBytesForCount(p, offset, roomCount, kMinRoomBytes)) return false;
    std::map<RoomId, RoomInstance> roomsMap;
    for (uint64_t i = 0; i < roomCount; ++i) {
        RoomInstance room;
        uint64_t cellCount = 0;
        if (!readPOD(p, offset, room.id) ||
            !readPOD(p, offset, room.type) ||
            !readPOD(p, offset, room.owner) ||
            !readPOD(p, offset, room.level) ||
            !readPOD(p, offset, room.upgradeProgress) ||
            !readPOD(p, offset, room.condition) ||
            !readPOD(p, offset, cellCount)) {
            return false;
        }
        if (!hasRemainingBytesForCount(p, offset, cellCount, sizeof(int32_t) * 2)) return false;
        for (uint64_t c = 0; c < cellCount; ++c) {
            TileCoord tc{};
            if (!readPOD(p, offset, tc.x) || !readPOD(p, offset, tc.y)) return false;
            room.cells.insert(tc);
        }
        roomsMap.emplace(room.id, std::move(room));
    }
    outRooms.restoreState(roomsMap, nextRoomId);

    // 4. Creature roster
    uint64_t creatureCount = 0;
    if (!readPOD(p, offset, creatureCount)) return false;
    constexpr size_t kMinCreatureBytes =
        sizeof(EntityId) + sizeof(SpeciesId) + sizeof(FactionId) +
        sizeof(int32_t) * 5 + sizeof(int64_t) + sizeof(float) + sizeof(uint8_t) +
        sizeof(CreatureStats) * 2 + sizeof(uint64_t);
    if (!hasRemainingBytesForCount(p, offset, creatureCount, kMinCreatureBytes)) return false;
    outCreatures.clear();
    std::set<std::string> v2UsedNames;
    for (uint64_t i = 0; i < creatureCount; ++i) {
        EntityId eid = 0;
        SpeciesId species = SpeciesId::Delver;
        FactionId owner = FactionId::Player;
        int32_t level = 1, morale = 75, loyalty = 75, hunger = 0, fatigue = 0;
        int64_t xp = 0;
        float needsAccum = 0.0f;
        uint8_t left = 0;
        CreatureStats stats{}, ceilings{};
        uint64_t unlockCount = 0;
        if (!readPOD(p, offset, eid) ||
            !readPOD(p, offset, species) ||
            !readPOD(p, offset, owner) ||
            !readPOD(p, offset, level) ||
            !readPOD(p, offset, xp) ||
            !readPOD(p, offset, morale) ||
            !readPOD(p, offset, loyalty) ||
            !readPOD(p, offset, hunger) ||
            !readPOD(p, offset, fatigue) ||
            !readPOD(p, offset, needsAccum) ||
            !readPOD(p, offset, left)) {
            return false;
        }
        if (static_cast<uint8_t>(species) >= static_cast<uint8_t>(SpeciesId::Count)) {
            return false;
        }
        std::string creatureName;
        if (isV3OrNewer) {
            if (!readString(p, offset, creatureName)) return false;
        }
        if (!readPOD(p, offset, stats) ||
            !readPOD(p, offset, ceilings) ||
            !readPOD(p, offset, unlockCount)) {
            return false;
        }
        if (!hasRemainingBytesForCount(p, offset, unlockCount, sizeof(uint32_t))) return false;
        std::set<std::string> unlocks;
        for (uint64_t u = 0; u < unlockCount; ++u) {
            std::string s;
            if (!readString(p, offset, s)) return false;
            unlocks.insert(std::move(s));
        }
        if (!isV3OrNewer) {
            DeterministicRng fallbackRng(outMasterSeed ^ (eid * 0x9E3779B97F4A7C15ULL) ^ static_cast<uint64_t>(species));
            creatureName = RosterUtils::generateGothicName(fallbackRng, species, v2UsedNames);
            v2UsedNames.insert(creatureName);
        }
        outCreatures.emplace(
            eid,
            Creature::fromState(eid, species, owner, level, xp, morale, loyalty,
                                hunger, fatigue, needsAccum, stats, ceilings, unlocks,
                                left != 0, creatureName));
    }

    // 5. JobScheduler
    JobId nextJobId = 1;
    uint64_t jobCount = 0;
    if (!readPOD(p, offset, nextJobId) || !readPOD(p, offset, jobCount)) return false;
    constexpr size_t kMinJobBytes =
        sizeof(JobId) * 2 + sizeof(JobKind) + sizeof(FactionId) +
        sizeof(int32_t) * 3 + sizeof(RoomId) + sizeof(int64_t) * 2 +
        sizeof(EntityId) + sizeof(JobState);
    if (!hasRemainingBytesForCount(p, offset, jobCount, kMinJobBytes)) return false;
    std::map<JobId, JobRecord> jobsMap;
    for (uint64_t i = 0; i < jobCount; ++i) {
        JobId key = 0;
        JobRecord job{};
        if (!readPOD(p, offset, key) ||
            !readPOD(p, offset, job.id) ||
            !readPOD(p, offset, job.kind) ||
            !readPOD(p, offset, job.owner) ||
            !readPOD(p, offset, job.priority) ||
            !readPOD(p, offset, job.target.x) ||
            !readPOD(p, offset, job.target.y) ||
            !readPOD(p, offset, job.roomId) ||
            !readPOD(p, offset, job.requiredWork) ||
            !readPOD(p, offset, job.progress) ||
            !readPOD(p, offset, job.assignedWorker) ||
            !readPOD(p, offset, job.state)) {
            return false;
        }
        jobsMap.emplace(key, job);
    }
    uint64_t assignCount = 0;
    if (!readPOD(p, offset, assignCount)) return false;
    if (!hasRemainingBytesForCount(p, offset, assignCount, sizeof(EntityId) + sizeof(JobId))) return false;
    std::map<EntityId, JobId> assignsMap;
    for (uint64_t i = 0; i < assignCount; ++i) {
        EntityId wid = 0;
        JobId jid = 0;
        if (!readPOD(p, offset, wid) || !readPOD(p, offset, jid)) return false;
        assignsMap.emplace(wid, jid);
    }
    outScheduler.restoreState(jobsMap, assignsMap, nextJobId);

    // 6. PenSimulation
    BeastId nextBeastId = 1;
    uint64_t penCount = 0;
    if (!readPOD(p, offset, nextBeastId) || !readPOD(p, offset, penCount)) return false;
    constexpr size_t kMinPenBytes =
        sizeof(RoomId) * 2 + sizeof(int32_t) * 2 + sizeof(FixedMilli) +
        sizeof(float) * 2 + sizeof(uint64_t);
    if (!hasRemainingBytesForCount(p, offset, penCount, kMinPenBytes)) return false;
    std::map<RoomId, AnimalPenState> pensMap;
    for (uint64_t i = 0; i < penCount; ++i) {
        RoomId key = 0;
        AnimalPenState pen{};
        uint64_t beastCount = 0;
        if (!readPOD(p, offset, key) ||
            !readPOD(p, offset, pen.roomId) ||
            !readPOD(p, offset, pen.capacity) ||
            !readPOD(p, offset, pen.hygiene) ||
            !readPOD(p, offset, pen.feedStored) ||
            !readPOD(p, offset, pen.breedCooldown) ||
            !readPOD(p, offset, pen.tickAccumSec) ||
            !readPOD(p, offset, beastCount)) {
            return false;
        }
        constexpr size_t kMinBeastBytes =
            sizeof(BeastId) + sizeof(float) + sizeof(int32_t) * 3 + sizeof(BeastStage);
        if (!hasRemainingBytesForCount(p, offset, beastCount, kMinBeastBytes)) return false;
        pen.beasts.reserve(static_cast<size_t>(beastCount));
        for (uint64_t b = 0; b < beastCount; ++b) {
            PenBeast beast{};
            if (!readPOD(p, offset, beast.id) ||
                !readPOD(p, offset, beast.ageSeconds) ||
                !readPOD(p, offset, beast.growth) ||
                !readPOD(p, offset, beast.hunger) ||
                !readPOD(p, offset, beast.health) ||
                !readPOD(p, offset, beast.stage)) {
                return false;
            }
            pen.beasts.push_back(beast);
        }
        pensMap.emplace(key, std::move(pen));
    }
    outPens.restoreState(pensMap, nextBeastId);

    // 7. EncounterDirector
    uint64_t encRng = 0;
    double nextCheck = EncounterDirector::kEarliestProbeSec;
    uint64_t nextEncId = 1;
    uint64_t schedCount = 0;
    if (!readPOD(p, offset, encRng) ||
        !readPOD(p, offset, nextCheck) ||
        !readPOD(p, offset, nextEncId) ||
        !readPOD(p, offset, schedCount)) {
        return false;
    }
    constexpr size_t kMinSchedBytes =
        sizeof(uint64_t) + sizeof(EncounterKind) + sizeof(double) * 2 +
        sizeof(int32_t) + sizeof(uint8_t) * 2;
    if (!hasRemainingBytesForCount(p, offset, schedCount, kMinSchedBytes)) return false;
    std::vector<ScheduledEncounter> schedVec;
    schedVec.reserve(static_cast<size_t>(schedCount));
    for (uint64_t i = 0; i < schedCount; ++i) {
        ScheduledEncounter e{};
        uint8_t warned = 0, triggered = 0;
        if (!readPOD(p, offset, e.encounterId) ||
            !readPOD(p, offset, e.kind) ||
            !readPOD(p, offset, e.triggerTimeSec) ||
            !readPOD(p, offset, e.warnTimeSec) ||
            !readPOD(p, offset, e.threatBudget) ||
            !readPOD(p, offset, warned) ||
            !readPOD(p, offset, triggered)) {
            return false;
        }
        e.warned = (warned != 0);
        e.triggered = (triggered != 0);
        schedVec.push_back(e);
    }
    outDirector = EncounterDirector(outMasterSeed);
    outDirector.restoreState(encRng, schedVec, nextCheck, nextEncId);

    // 8. Campaign meta state
    outMeta = CampaignMetaSnapshot{};
    if (!readPOD(p, offset, outMeta.dungeonHeartHP) ||
        !readPOD(p, offset, outMeta.maxDungeonHeartHP) ||
        !readPOD(p, offset, outMeta.outcome) ||
        !readPOD(p, offset, outMeta.objectives.tilesExcavatedOrClaimed) ||
        !readPOD(p, offset, outMeta.objectives.roomsBuilt) ||
        !readPOD(p, offset, outMeta.objectives.creaturesHired) ||
        !readPOD(p, offset, outMeta.objectives.raidWavesRepelled)) {
        return false;
    }

    uint64_t raiderCount = 0;
    if (!readPOD(p, offset, raiderCount)) return false;
    const size_t kMinRaiderBytes =
        sizeof(uint64_t) + sizeof(EncounterKind) + sizeof(int32_t) * 3 + sizeof(double) +
        (isV5 ? (sizeof(int32_t) * 2 + sizeof(float) + sizeof(uint64_t)) : 0);
    if (!hasRemainingBytesForCount(p, offset, raiderCount, kMinRaiderBytes)) return false;
    outMeta.activeRaiders.reserve(static_cast<size_t>(raiderCount));
    for (uint64_t i = 0; i < raiderCount; ++i) {
        ActiveRaider r{};
        if (!readPOD(p, offset, r.raiderId) ||
            !readPOD(p, offset, r.waveKind) ||
            !readPOD(p, offset, r.hp) ||
            !readPOD(p, offset, r.maxHp) ||
            !readPOD(p, offset, r.attack) ||
            !readPOD(p, offset, r.attackCooldownSec)) {
            return false;
        }
        if (isV5) {
            if (!readPOD(p, offset, r.tile.x) ||
                !readPOD(p, offset, r.tile.y) ||
                !readPOD(p, offset, r.moveAccum) ||
                !readPOD(p, offset, r.portalId)) {
                return false;
            }
        }
        outMeta.activeRaiders.push_back(r);
    }

    uint64_t seenCount = 0;
    if (!readPOD(p, offset, seenCount)) return false;
    constexpr size_t kMinSeenBytes =
        sizeof(EncounterKind) + sizeof(int32_t) + sizeof(double);
    if (!hasRemainingBytesForCount(p, offset, seenCount, kMinSeenBytes)) return false;
    outMeta.raidsSeen.reserve(static_cast<size_t>(seenCount));
    for (uint64_t i = 0; i < seenCount; ++i) {
        ActiveRaidSummary s{};
        if (!readPOD(p, offset, s.kind) ||
            !readPOD(p, offset, s.threatBudget) ||
            !readPOD(p, offset, s.spawnedAtSeconds)) {
            return false;
        }
        outMeta.raidsSeen.push_back(s);
    }

    uint8_t waveActive = 0;
    uint8_t genValid = 0;
    if (!readPOD(p, offset, outMeta.nextRaiderId) ||
        !readPOD(p, offset, outMeta.nextEntityId) ||
        !readPOD(p, offset, outMeta.tickCount) ||
        !readPOD(p, offset, outMeta.speedMultiplier) ||
        !readPOD(p, offset, waveActive) ||
        !readPOD(p, offset, outMeta.desertedCount) ||
        !readPOD(p, offset, outMeta.lootRngState) ||
        !readPOD(p, offset, outMeta.penRngState) ||
        !readPOD(p, offset, genValid) ||
        !readPOD(p, offset, outMeta.genReport.heartCoord.x) ||
        !readPOD(p, offset, outMeta.genReport.heartCoord.y) ||
        !readPOD(p, offset, outMeta.genReport.reachableOreCells) ||
        !readPOD(p, offset, outMeta.genReport.reachableFungalCells) ||
        !readPOD(p, offset, outMeta.genReport.reachableWaterCells)) {
        return false;
    }
    outMeta.waveActive = (waveActive != 0);
    outMeta.genReport.valid = (genValid != 0);

    uint64_t floorGoldCount = 0;
    if (!readPOD(p, offset, floorGoldCount)) return false;
    if (!hasRemainingBytesForCount(p, offset, floorGoldCount, sizeof(int32_t) * 3)) return false;
    for (uint64_t i = 0; i < floorGoldCount; ++i) {
        TileCoord tc{};
        int32_t amount = 0;
        if (!readPOD(p, offset, tc.x) ||
            !readPOD(p, offset, tc.y) ||
            !readPOD(p, offset, amount)) {
            return false;
        }
        if (amount > 0) {
            outMeta.floorGold[tc] = amount;
        }
    }

    if (isV3OrNewer) {
        uint8_t bloodDrips = 1;
        if (!readPOD(p, offset, outMeta.nameRngState) ||
            !readPOD(p, offset, bloodDrips)) {
            return false;
        }
        outMeta.bloodDripsEnabled = (bloodDrips != 0);
    } else {
        outMeta.nameRngState = outMasterSeed ^ 0x4E414D45ULL;
        outMeta.bloodDripsEnabled = true;
    }

    if (isV4) {
        if (!readPOD(p, offset, outMeta.nextSpawnQueueId)) return false;
        if (outMeta.nextSpawnQueueId == 0) outMeta.nextSpawnQueueId = 1;

        uint64_t spawnCount = 0;
        if (!readPOD(p, offset, spawnCount)) return false;
        constexpr size_t kMinSpawnBytes =
            sizeof(uint64_t) + sizeof(SpeciesId) + sizeof(FactionId) + sizeof(float) * 2;
        if (!hasRemainingBytesForCount(p, offset, spawnCount, kMinSpawnBytes)) return false;
        outMeta.spawnQueue.reserve(static_cast<size_t>(spawnCount));
        for (uint64_t i = 0; i < spawnCount; ++i) {
            SpawnQueueEntry sq{};
            if (!readPOD(p, offset, sq.queueId) ||
                !readPOD(p, offset, sq.species) ||
                !readPOD(p, offset, sq.owner) ||
                !readPOD(p, offset, sq.totalDurationSec) ||
                !readPOD(p, offset, sq.remainingSec)) {
                return false;
            }
            if (static_cast<uint8_t>(sq.species) >= static_cast<uint8_t>(SpeciesId::Count)) {
                return false;
            }
            outMeta.spawnQueue.push_back(sq);
        }

        uint64_t carryCount = 0;
        if (!readPOD(p, offset, carryCount)) return false;
        if (!hasRemainingBytesForCount(p, offset, carryCount, sizeof(EntityId) + sizeof(int32_t))) return false;
        for (uint64_t i = 0; i < carryCount; ++i) {
            EntityId eid = 0;
            int32_t amt = 0;
            if (!readPOD(p, offset, eid) || !readPOD(p, offset, amt)) return false;
            if (amt > 0) {
                outMeta.workerCarryGold[eid] = amt;
            }
        }
    } else {
        outMeta.nextSpawnQueueId = 1;
        outMeta.spawnQueue.clear();
        outMeta.workerCarryGold.clear();
    }

    if (isV5) {
        if (!hasRemainingBytesForCount(p, offset, totalCells, sizeof(int32_t) * 2)) return false;
        for (int32_t y = 0; y < h; ++y) {
            for (int32_t x = 0; x < w; ++x) {
                CellState cell = *outGrid.getCell(x, y);
                if (!readPOD(p, offset, cell.wallHp) || !readPOD(p, offset, cell.wallMaxHp)) return false;
                outGrid.setCell(x, y, cell);
            }
        }
        if (!readPOD(p, offset, outMeta.craftedDoors)) return false;
        uint64_t cTrapCount = 0;
        if (!readPOD(p, offset, cTrapCount)) return false;
        if (!hasRemainingBytesForCount(p, offset, cTrapCount, sizeof(TrapKind) + sizeof(int32_t))) return false;
        for (uint64_t i = 0; i < cTrapCount; ++i) {
            TrapKind tk = TrapKind::None;
            int32_t cnt = 0;
            if (!readPOD(p, offset, tk) || !readPOD(p, offset, cnt)) return false;
            if (cnt > 0) outMeta.craftedTraps[tk] = cnt;
        }
        if (!readPOD(p, offset, outMeta.nextDefenseId)) return false;

        uint64_t doorCount = 0;
        if (!readPOD(p, offset, doorCount)) return false;
        constexpr size_t kMinDoorBytes = sizeof(int32_t) * 6 + sizeof(uint64_t) + sizeof(FactionId) + sizeof(uint8_t) * 2;
        if (!hasRemainingBytesForCount(p, offset, doorCount, kMinDoorBytes)) return false;
        for (uint64_t i = 0; i < doorCount; ++i) {
            TileCoord tc{};
            DoorInstance d{};
            uint8_t locked = 0;
            if (!readPOD(p, offset, tc.x) || !readPOD(p, offset, tc.y) ||
                !readPOD(p, offset, d.id) || !readPOD(p, offset, d.owner) ||
                !readPOD(p, offset, d.tile.x) || !readPOD(p, offset, d.tile.y) ||
                !readPOD(p, offset, d.level) || !readPOD(p, offset, d.hp) ||
                !readPOD(p, offset, d.maxHp) || !readPOD(p, offset, locked)) {
                return false;
            }
            d.locked = (locked != 0);
            outMeta.doors[tc] = d;
        }

        uint64_t trapCount = 0;
        if (!readPOD(p, offset, trapCount)) return false;
        constexpr size_t kMinTrapBytes = sizeof(int32_t) * 6 + sizeof(uint64_t) + sizeof(TrapKind) + sizeof(FactionId) + sizeof(float);
        if (!hasRemainingBytesForCount(p, offset, trapCount, kMinTrapBytes)) return false;
        for (uint64_t i = 0; i < trapCount; ++i) {
            TileCoord tc{};
            TrapInstance t{};
            if (!readPOD(p, offset, tc.x) || !readPOD(p, offset, tc.y) ||
                !readPOD(p, offset, t.id) || !readPOD(p, offset, t.kind) ||
                !readPOD(p, offset, t.owner) || !readPOD(p, offset, t.tile.x) ||
                !readPOD(p, offset, t.tile.y) || !readPOD(p, offset, t.charges) ||
                !readPOD(p, offset, t.damage) || !readPOD(p, offset, t.cooldownSec)) {
                return false;
            }
            outMeta.traps[tc] = t;
        }

        uint64_t portalCount = 0;
        if (!readPOD(p, offset, portalCount)) return false;
        if (!hasRemainingBytesForCount(p, offset, portalCount, sizeof(uint64_t) + sizeof(int32_t) * 2 + sizeof(FactionId))) return false;
        outMeta.enemyPortals.reserve(static_cast<size_t>(portalCount));
        for (uint64_t i = 0; i < portalCount; ++i) {
            EnemyPortal ep{};
            if (!readPOD(p, offset, ep.id) || !readPOD(p, offset, ep.tile.x) ||
                !readPOD(p, offset, ep.tile.y) || !readPOD(p, offset, ep.faction)) {
                return false;
            }
            outMeta.enemyPortals.push_back(ep);
        }
        if (!readPOD(p, offset, outMeta.nextPortalId)) return false;

        uint64_t spatialCount = 0;
        if (!readPOD(p, offset, spatialCount)) return false;
        constexpr size_t kMinSpatialBytes = sizeof(EntityId) + sizeof(HostileRole) + sizeof(int32_t) * 5 + sizeof(uint8_t) + sizeof(float) + sizeof(double) + sizeof(uint64_t);
        if (!hasRemainingBytesForCount(p, offset, spatialCount, kMinSpatialBytes)) return false;
        outMeta.spatialEnemies.reserve(static_cast<size_t>(spatialCount));
        for (uint64_t i = 0; i < spatialCount; ++i) {
            SpatialEnemy se{};
            uint8_t blk = 0;
            if (!readPOD(p, offset, se.id) || !readPOD(p, offset, se.role) ||
                !readPOD(p, offset, se.tile.x) || !readPOD(p, offset, se.tile.y) ||
                !readPOD(p, offset, se.hp) || !readPOD(p, offset, se.maxHp) ||
                !readPOD(p, offset, se.attack) || !readPOD(p, offset, blk) ||
                !readPOD(p, offset, se.moveAccum) || !readPOD(p, offset, se.attackCooldownSec) ||
                !readPOD(p, offset, se.portalId)) {
                return false;
            }
            se.blocksMovement = (blk != 0);
            outMeta.spatialEnemies.push_back(se);
        }
        if (!readPOD(p, offset, outMeta.nextSpatialEnemyId)) return false;

        uint64_t wPosCount = 0;
        if (!readPOD(p, offset, wPosCount)) return false;
        if (!hasRemainingBytesForCount(p, offset, wPosCount, sizeof(EntityId) + sizeof(int32_t) * 2)) return false;
        for (uint64_t i = 0; i < wPosCount; ++i) {
            EntityId eid = 0;
            TileCoord tc{};
            if (!readPOD(p, offset, eid) || !readPOD(p, offset, tc.x) || !readPOD(p, offset, tc.y)) return false;
            outMeta.workerTilePositions[eid] = tc;
        }

        uint8_t gateClaimed = 0;
        if (!readPOD(p, offset, outMeta.currentMission) ||
            !readPOD(p, offset, outMeta.currentBiome) ||
            !readPOD(p, offset, outMeta.dungeonGateCoord.x) ||
            !readPOD(p, offset, outMeta.dungeonGateCoord.y) ||
            !readPOD(p, offset, gateClaimed)) {
            return false;
        }
        outMeta.dungeonGateClaimed = (gateClaimed != 0);

        uint8_t upgRes = 0, upgPur = 0, upgHeart = 0;
        if (!readString(p, offset, outMeta.delverSpeedUpgrade.id) ||
            !readPOD(p, offset, upgRes) || !readPOD(p, offset, upgPur) ||
            !readPOD(p, offset, outMeta.delverSpeedUpgrade.goldCost) ||
            !readPOD(p, offset, outMeta.delverSpeedUpgrade.speedMultiplier) ||
            !readPOD(p, offset, outMeta.delverSpeedUpgrade.radiusTiles) ||
            !readPOD(p, offset, upgHeart)) {
            return false;
        }
        outMeta.delverSpeedUpgrade.researched = (upgRes != 0);
        outMeta.delverSpeedUpgrade.purchased = (upgPur != 0);
        outMeta.delverSpeedUpgrade.heartCentered = (upgHeart != 0);

        auto& be = outMeta.bossEncounter;
        uint8_t gateUnl = 0, tele = 0;
        uint64_t nodeCount = 0;
        if (!readPOD(p, offset, be.missionNumber) ||
            !readString(p, offset, be.bossId) ||
            !readPOD(p, offset, be.arenaMin.x) || !readPOD(p, offset, be.arenaMin.y) ||
            !readPOD(p, offset, be.arenaMax.x) || !readPOD(p, offset, be.arenaMax.y) ||
            !readPOD(p, offset, be.hp) || !readPOD(p, offset, be.maxHp) ||
            !readPOD(p, offset, be.phase) || !readPOD(p, offset, be.maxPhases) ||
            !readPOD(p, offset, be.state) ||
            !readPOD(p, offset, be.disengageTimerSec) || !readPOD(p, offset, be.disengageDurationSec) ||
            !readPOD(p, offset, be.vulnerabilityTimerSec) || !readPOD(p, offset, be.revealedHintLevel) ||
            !readPOD(p, offset, gateUnl) ||
            !readPOD(p, offset, be.bossTile.x) || !readPOD(p, offset, be.bossTile.y) ||
            !readPOD(p, offset, be.moveAccum) || !readPOD(p, offset, be.telegraphTimerSec) ||
            !readPOD(p, offset, be.attackCooldownSec) || !readPOD(p, offset, tele) ||
            !readPOD(p, offset, be.expectedOrderIndex) || !readPOD(p, offset, nodeCount)) {
            return false;
        }
        be.gateUnlocked = (gateUnl != 0);
        be.telegraphing = (tele != 0);
        constexpr size_t kMinNodeBytes = sizeof(uint64_t) + sizeof(BossArenaNodeKind) + sizeof(int32_t) * 5 + sizeof(uint8_t);
        if (!hasRemainingBytesForCount(p, offset, nodeCount, kMinNodeBytes)) return false;
        be.arenaNodes.reserve(static_cast<size_t>(nodeCount));
        for (uint64_t i = 0; i < nodeCount; ++i) {
            BossArenaNode n{};
            uint8_t nAct = 0;
            if (!readPOD(p, offset, n.id) || !readPOD(p, offset, n.kind) ||
                !readPOD(p, offset, n.tile.x) || !readPOD(p, offset, n.tile.y) ||
                !readPOD(p, offset, n.hp) || !readPOD(p, offset, n.maxHp) ||
                !readPOD(p, offset, nAct) || !readPOD(p, offset, n.orderIndex)) {
                return false;
            }
            n.active = (nAct != 0);
            be.arenaNodes.push_back(n);
        }
    }

    return offset == p.size() &&
           outEconomy.verifyInvariants() &&
           outRooms.verifyInvariants() &&
           outScheduler.verifyInvariants() &&
           outPens.verifyInvariants();
}

} // namespace devil::core
