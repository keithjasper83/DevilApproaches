#include "Core/CampaignSim.hpp"
#include "Core/RosterUtils.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace devil::core {

CampaignSim::CampaignSim(const SimConfig& config)
    : config_(config),
      grid_(config.width, config.height, config.tileSizeCm),
      rooms_(grid_),
      pathfinder_(grid_, kChunkSize),
      director_(config.seed ^ 0xE7C0A7E2ULL),
      lootRng_(config.seed ^ 0x10075123ULL),
      penRng_(config.seed ^ 0x9E3779B9ULL),
      nameRng_(config.seed ^ 0x4E414D45ULL) {
    newCampaign(config_.seed);
}

void CampaignSim::newCampaign(uint64_t seed) {
    inNewCampaignSetup_ = true;

    config_.seed = seed;
    grid_ = WorldGrid(config_.width, config_.height, config_.tileSizeCm);
    economy_ = Economy();
    rooms_.clear();
    scheduler_ = JobScheduler();
    pens_ = PenSimulation();
    director_ = EncounterDirector(seed ^ 0xE7C0A7E2ULL);
    lootRng_ = DeterministicRng(seed ^ 0x10075123ULL);
    penRng_ = DeterministicRng(seed ^ 0x9E3779B9ULL);
    nameRng_ = DeterministicRng(seed ^ 0x4E414D45ULL);
    creatures_.clear();
    heldCrew_ = 0;
    controlledCrew_ = 0;
    workerWorkAccum_.clear();
    creatureFoodAccumMilli_.clear();
    workerCarryGold_.clear();
    spawnQueue_.clear();
    nextSpawnQueueId_ = 1;
    recentlyEmergedIds_.clear();
    floorGold_.clear();
    visualDirtyChunks_.clear();
    visualFullRebuild_ = true;
    raidsSeen_.clear();
    activeRaiders_.clear();
    spatialEnemies_.clear();
    nextSpatialEnemyId_ = 1;
    dungeonGateCoord_ = TileCoord{-1, -1};
    dungeonGateClaimed_ = false;
    delverSpeedUpgrade_ = RoomAuraUpgrade{};
    bossEncounter_ = BossEncounterRuntime{};
    nextRaiderId_ = 1;
    nextEntityId_ = 1;
    dungeonHeartHP_ = kMaxDungeonHeartHP;
    outcome_ = CampaignOutcome::InProgress;
    objectives_ = ObjectiveProgress{};
    waveActive_ = false;
    lastGoldSeepage_ = 0;
    desertedCount_ = 0;
    simTimeSeconds_ = 0.0;
    accumulatorSeconds_ = 0.0;
    tickCount_ = 0;
    speedMultiplier_ = 1;

    genReport_ = grid_.generateSeeded(seed);
    pathfinder_.rebuildAll();

    // Starter resources (clamped to Heart base storage caps)
    recalculateStorageCapacities();
    economy_.add(ResourceType::Gold, 1000 * kMilliScale);
    economy_.add(ResourceType::Stone, 600 * kMilliScale);
    economy_.add(ResourceType::Ore, 250 * kMilliScale);
    economy_.add(ResourceType::FungalTimber, 400 * kMilliScale);
    economy_.add(ResourceType::Food, 500 * kMilliScale);
    economy_.add(ResourceType::Water, 500 * kMilliScale);
    economy_.add(ResourceType::ArcaneEssence, 100 * kMilliScale);

    // Starter Dungeon Heart room centered at generated heart coordinate
    const TileCoord h = genReport_.heartCoord;
    std::vector<TileCoord> heartCells;
    for (int32_t dy = -1; dy <= 1; ++dy) {
        for (int32_t dx = -1; dx <= 1; ++dx) {
            TileCoord c{h.x + dx, h.y + dy};
            if (grid_.inBounds(c.x, c.y)) {
                grid_.setMaterial(c.x, c.y, Material::Empty);
                grid_.setOwner(c.x, c.y, FactionId::Player);
                heartCells.push_back(c);
            }
        }
    }
    rooms_.paintTiles(RoomType::DungeonHeart, FactionId::Player, heartCells);
    grid_.revealRadius(h.x, h.y, 4);

    // Starter crew (3 Delvers + 1 Veteran IroncladBrute)
    recruitCreature(SpeciesId::Delver, FactionId::Player);
    recruitCreature(SpeciesId::Delver, FactionId::Player);
    recruitCreature(SpeciesId::Delver, FactionId::Player);
    recruitCreature(SpeciesId::IroncladBrute, FactionId::Player);

    inNewCampaignSetup_ = false;
    syncDirtyChunks();
    visualDirtyChunks_.clear();
    visualFullRebuild_ = true;
}

void CampaignSim::setSpeedMultiplier(int32_t mult) {
    if (mult == 0 || mult == 1 || mult == 2 || mult == 4) {
        speedMultiplier_ = mult;
    }
}

void CampaignSim::advanceTime(double deltaSeconds) {
    if (deltaSeconds <= 0.0 || speedMultiplier_ == 0 || outcome_ != CampaignOutcome::InProgress) return;
    accumulatorSeconds_ += deltaSeconds * static_cast<double>(speedMultiplier_);
    int32_t maxSteps = 200; // Guard against spiral-of-death frames
    while (accumulatorSeconds_ >= config_.fixedDtSeconds && maxSteps-- > 0) {
        stepFixed();
        accumulatorSeconds_ -= config_.fixedDtSeconds;
        if (outcome_ != CampaignOutcome::InProgress) break;
    }
}

void CampaignSim::stepFixed() {
    if (outcome_ != CampaignOutcome::InProgress) return;

    syncDirtyChunks();

    const float dt = static_cast<float>(config_.fixedDtSeconds);
    simTimeSeconds_ += config_.fixedDtSeconds;
    ++tickCount_;

    tickSpawnQueue(dt);
    tickWorkers(dt);
    tickCreatures(config_.fixedDtSeconds);
    pens_.tick(dt, economy_, penRng_);
    tickEncounters();
    tickCombat(dt);
    if (bossEncounter_.state == BossEncounterState::Vulnerable) {
        bossEncounter_.vulnerabilityTimerSec -= dt;
        if (bossEncounter_.vulnerabilityTimerSec <= 0.0f) {
            bossEncounter_.vulnerabilityTimerSec = 0.0f;
            bossEncounter_.state = BossEncounterState::Engaged;
        }
    } else if (bossEncounter_.state == BossEncounterState::Disengaging) {
        bossEncounter_.disengageTimerSec -= dt;
        if (bossEncounter_.disengageTimerSec <= 0.0f) {
            bossEncounter_.disengageTimerSec = 0.0f;
            bossEncounter_.hp = bossEncounter_.maxHp;
            bossEncounter_.phase = 1;
            bossEncounter_.state = BossEncounterState::Idle;
        }
    }

    evaluateOutcome();
    syncDirtyChunks();
}

void CampaignSim::spawnRaidWave(EncounterKind kind, int32_t threatBudget, double triggerTimeSec) {
    raidsSeen_.push_back({kind, threatBudget, triggerTimeSec});
    const int32_t count = std::clamp(std::max(1, threatBudget / 10), 1, 8);
    const int32_t hpPerRaider = std::clamp(25 + (threatBudget / count) * 2, 25, 250);
    const int32_t atkPerRaider = std::clamp(5 + (threatBudget / 10), 5, 45);
    for (int32_t i = 0; i < count; ++i) {
        ActiveRaider r;
        r.raiderId = nextRaiderId_++;
        r.waveKind = kind;
        r.maxHp = hpPerRaider;
        r.hp = hpPerRaider;
        r.attack = atkPerRaider;
        r.attackCooldownSec = 1.0;
        activeRaiders_.push_back(r);
    }
    waveActive_ = true;
}

void CampaignSim::spawnTestRaid(EncounterKind kind, int32_t threatBudget) {
    if (outcome_ != CampaignOutcome::InProgress) return;
    spawnRaidWave(kind, threatBudget, simTimeSeconds_);
}

void CampaignSim::damageDungeonHeart(int32_t amount) {
    if (amount <= 0 || outcome_ != CampaignOutcome::InProgress) return;
    dungeonHeartHP_ = std::max(0, dungeonHeartHP_ - amount);
    evaluateOutcome();
}

bool CampaignSim::queueDigAndClaim(TileCoord coord, int32_t priority) {
    if (!grid_.inBounds(coord.x, coord.y)) return false;
    if (scheduler_.hasActiveJobAt(coord)) return false;
    Material m = grid_.getMaterial(coord.x, coord.y);
    if (m == Material::Bedrock || m == Material::SolidRock) return false;
    if (m != Material::Empty) {
        const int32_t digPrio = std::max(priority, kDigPriority);
        scheduler_.enqueue(JobKind::Dig, FactionId::Player, digPrio, coord, 0, 500);
    } else if (grid_.getOwner(coord.x, coord.y) != FactionId::Player) {
        scheduler_.enqueue(JobKind::Claim, FactionId::Player, kClaimPriority, coord, 0, kClaimRequiredWork);
    } else {
        return false;
    }
    return true;
}

bool CampaignSim::queueWallUpgrade(TileCoord coord, int32_t priority) {
    if (!grid_.inBounds(coord.x, coord.y)) return false;
    if (scheduler_.hasActiveJobAt(coord)) return false;
    const CellState* cell = grid_.getCell(coord.x, coord.y);
    if (!cell) return false;
    if (cell->material == Material::Empty ||
        cell->material == Material::Bedrock ||
        cell->material == Material::SolidRock ||
        cell->material == Material::Lava) {
        return false;
    }
    if (!cell->fortified) {
        if (cell->owner != FactionId::Neutral && cell->owner != FactionId::Player) {
            return false;
        }
        scheduler_.enqueue(JobKind::Fortify, FactionId::Player, priority, coord, 0, kFortifyRequiredWork);
        return true;
    }
    if (cell->owner != FactionId::Player || cell->wallLevel >= 10) {
        return false;
    }
    const int32_t nextLv = std::clamp(static_cast<int32_t>(cell->wallLevel) + 1, 2, 10);
    const int64_t requiredWork = std::max<int64_t>(
        kFortifyRequiredWork,
        static_cast<int64_t>(std::llround(Creature::wallUpgradeDurationSeconds(nextLv) * 100.0f)));
    scheduler_.enqueue(JobKind::Fortify, FactionId::Player, priority, coord, 0, requiredWork);
    return true;
}

void CampaignSim::spawnEnemyClaimedTile(TileCoord coord, FactionId faction) {
    if (!grid_.inBounds(coord.x, coord.y)) return;
    if (faction == FactionId::Neutral || faction == FactionId::Player) return;
    grid_.setMaterial(coord.x, coord.y, Material::Empty);
    grid_.setOwner(coord.x, coord.y, faction);
    grid_.revealRadius(coord.x, coord.y, 0);
}

RoomId CampaignSim::buildRoom(RoomType type, FactionId owner, const std::vector<TileCoord>& tiles) {
    RoomId id = rooms_.paintTiles(type, owner, tiles);
    if (id != 0) {
        if (!inNewCampaignSetup_ && owner == FactionId::Player) {
            ++objectives_.roomsBuilt;
            evaluateOutcome();
        }
        if (type == RoomType::AnimalPen) {
            if (const RoomInstance* r = rooms_.getRoom(id)) {
                if (!pens_.getPen(id)) {
                    pens_.registerPen(id, static_cast<int32_t>(r->cells.size()), r->level);
                    pens_.stockFeed(id, 20000);
                    pens_.addBeast(id, BeastStage::Mature);
                    pens_.addBeast(id, BeastStage::Mature);
                } else {
                    pens_.updatePenCapacity(id, static_cast<int32_t>(r->cells.size()), r->level);
                }
            }
        }
        recalculateStorageCapacities();
    }
    syncDirtyChunks();
    return id;
}

RoomId CampaignSim::buildRoomWithCost(RoomType type, FactionId owner, const std::vector<TileCoord>& tiles,
                                      FixedMilli goldCostMilli, FixedMilli stoneCostMilli) {
    if (goldCostMilli < 0 || stoneCostMilli < 0) return 0;
    if (economy_.getAvailable(ResourceType::Gold) < goldCostMilli ||
        economy_.getAvailable(ResourceType::Stone) < stoneCostMilli) {
        return 0;
    }
    const RoomId id = buildRoom(type, owner, tiles);
    if (id == 0) return 0;
    economy_.spendBatch({{ResourceType::Gold, goldCostMilli}, {ResourceType::Stone, stoneCostMilli}});
    return id;
}

bool CampaignSim::removeRoomTiles(const std::vector<TileCoord>& tiles) {
    const bool removed = rooms_.removeTiles(tiles);
    if (removed) {
        recalculateStorageCapacities();
        syncDirtyChunks();
    }
    return removed;
}

bool CampaignSim::upgradeRoom(RoomId roomId) {
    const RoomInstance* r = rooms_.getRoom(roomId);
    if (!r) return false;
    const FixedMilli goldCost = static_cast<FixedMilli>((r->level + 1) * 100) * kMilliScale;
    const FixedMilli stoneCost = static_cast<FixedMilli>((r->level + 1) * 40) * kMilliScale;
    if (!economy_.spendBatch({{ResourceType::Gold, goldCost}, {ResourceType::Stone, stoneCost}})) {
        return false;
    }
    bool ok = rooms_.upgradeRoom(roomId);
    if (ok) {
        if (r->type == RoomType::AnimalPen) {
            pens_.updatePenCapacity(roomId, static_cast<int32_t>(r->cells.size()), r->level);
        }
        recalculateStorageCapacities();
    }
    return ok;
}

void CampaignSim::recalculateStorageCapacities() {
    FixedMilli goldCap = 1000 * kMilliScale;
    FixedMilli stoneCap = 1000 * kMilliScale;
    FixedMilli oreCap = 1000 * kMilliScale;
    FixedMilli timberCap = 400 * kMilliScale;

    for (const auto& [rid, room] : rooms_.allRooms()) {
        (void)rid;
        if (room.owner != FactionId::Player || room.cells.empty()) continue;
        const double mult = 1.0 + 0.25 * static_cast<double>(std::max(0, room.level));
        const int64_t cellCount = static_cast<int64_t>(room.cells.size());
        if (room.type == RoomType::Treasury) {
            goldCap += cellCount * static_cast<FixedMilli>(std::llround(250.0 * mult * static_cast<double>(kMilliScale)));
            stoneCap += cellCount * 50 * kMilliScale;
            oreCap += cellCount * 50 * kMilliScale;
        } else if (room.type == RoomType::Stockpile) {
            stoneCap += cellCount * static_cast<FixedMilli>(std::llround(300.0 * mult * static_cast<double>(kMilliScale)));
            oreCap += cellCount * static_cast<FixedMilli>(std::llround(300.0 * mult * static_cast<double>(kMilliScale)));
            timberCap += cellCount * static_cast<FixedMilli>(std::llround(150.0 * mult * static_cast<double>(kMilliScale)));
        }
    }

    economy_.setCapacity(ResourceType::Gold, goldCap);
    economy_.setCapacity(ResourceType::Stone, stoneCap);
    economy_.setCapacity(ResourceType::Ore, oreCap);
    economy_.setCapacity(ResourceType::FungalTimber, timberCap);
    economy_.setCapacity(ResourceType::Food, 800 * kMilliScale);
    economy_.setCapacity(ResourceType::Water, 800 * kMilliScale);
    economy_.setCapacity(ResourceType::ArcaneEssence, 400 * kMilliScale);
    economy_.setCapacity(ResourceType::Knowledge, -1);
}

int32_t CampaignSim::maxCrewCapacity() const noexcept {
    int32_t cap = 4; // Base dungeon heart crew capacity
    for (const auto& [rid, pen] : pens_.allPens()) {
        cap += std::max(0, pen.capacity);
    }
    return cap;
}

int32_t CampaignSim::activeCrewCount() const noexcept {
    int32_t count = 0;
    for (const auto& [eid, creature] : creatures_) {
        if (creature.owner() == FactionId::Player && creature.isAlive() && !creature.hasLeft()) {
            ++count;
        }
    }
    return count;
}

EntityId CampaignSim::recruitCreature(SpeciesId species, FactionId owner, bool enforceCap) {
    if (enforceCap && owner == FactionId::Player && !canRecruitCreature()) {
        return 0;
    }
    std::set<std::string> usedNames;
    for (const auto& [eid, existing] : creatures_) {
        (void)eid;
        if (!existing.name().empty()) {
            usedNames.insert(existing.name());
        }
    }
    const EntityId id = nextEntityId_++;
    Creature c(id, species, owner);
    c.setName(RosterUtils::generateGothicName(nameRng_, species, usedNames));
    creatures_.emplace(id, std::move(c));
    if (!inNewCampaignSetup_ && owner == FactionId::Player) {
        ++objectives_.creaturesHired;
        evaluateOutcome();
    }
    return id;
}

FixedMilli CampaignSim::minFoodReserveForSpawn(SpeciesId species) noexcept {
    const int32_t minUnits = std::max<int32_t>(10, static_cast<int32_t>(std::ceil(RosterUtils::speciesFoodPerMin(species))));
    return static_cast<FixedMilli>(minUnits) * kMilliScale;
}

bool CampaignSim::canQueueUnitSpawn(SpeciesId species, FactionId owner, FixedMilli goldCostMilli) const noexcept {
    if (goldCostMilli < 0) return false;
    if (owner == FactionId::Player) {
        if (activeCrewCount() + queuedSpawnCount() >= maxCrewCapacity()) return false;
        if (economy_.getBalance(ResourceType::Food) < minFoodReserveForSpawn(species)) return false;
    }
    if (goldCostMilli > 0 && economy_.getAvailable(ResourceType::Gold) < goldCostMilli) return false;
    return true;
}

uint64_t CampaignSim::enqueueUnitSpawn(SpeciesId species, FactionId owner, FixedMilli goldCostMilli) {
    if (!canQueueUnitSpawn(species, owner, goldCostMilli)) return 0;
    if (goldCostMilli > 0 && !economy_.spend(ResourceType::Gold, goldCostMilli)) return 0;

    SpawnQueueEntry entry;
    entry.queueId = nextSpawnQueueId_++;
    entry.species = species;
    entry.owner = owner;
    entry.totalDurationSec = RosterUtils::speciesSpawnDurationSec(species);
    entry.remainingSec = entry.totalDurationSec;
    spawnQueue_.push_back(entry);
    return entry.queueId;
}

int32_t CampaignSim::queuedSpawnCount() const noexcept {
    int32_t count = 0;
    for (const auto& entry : spawnQueue_) {
        if (entry.owner == FactionId::Player) ++count;
    }
    return count;
}

std::vector<EntityId> CampaignSim::consumeRecentlyEmergedIds() {
    std::vector<EntityId> out;
    out.swap(recentlyEmergedIds_);
    return out;
}

FixedMilli CampaignSim::foodConsumptionPerMinMilli() const noexcept {
    FixedMilli total = 0;
    for (const auto& [eid, creature] : creatures_) {
        (void)eid;
        if (creature.owner() == FactionId::Player && creature.isAlive() && !creature.hasLeft()) {
            total += static_cast<FixedMilli>(std::llround(
                static_cast<double>(RosterUtils::speciesFoodPerMin(creature.species())) * static_cast<double>(kMilliScale)));
        }
    }
    return total;
}

double CampaignSim::foodRunwaySeconds() const noexcept {
    const FixedMilli ratePerMinMilli = foodConsumptionPerMinMilli();
    if (ratePerMinMilli <= 0) return -1.0;
    const FixedMilli foodMilli = economy_.getBalance(ResourceType::Food);
    return static_cast<double>(foodMilli) / (static_cast<double>(ratePerMinMilli) / 60.0);
}

void CampaignSim::tickSpawnQueue(float dt) {
    if (spawnQueue_.empty() || dt <= 0.0f) return;
    spawnQueue_.front().remainingSec -= dt;
    if (spawnQueue_.front().remainingSec <= 0.0f) {
        const SpawnQueueEntry done = spawnQueue_.front();
        spawnQueue_.erase(spawnQueue_.begin());
        const EntityId newId = recruitCreature(done.species, done.owner, false);
        if (newId != 0) {
            recentlyEmergedIds_.push_back(newId);
        }
    }
}

bool CampaignSim::pickUpCrew(EntityId id) {
    if (heldCrew_ != 0 || controlledCrew_ != 0 || outcome_ != CampaignOutcome::InProgress) return false;
    const auto it = creatures_.find(id);
    if (it == creatures_.end()) return false;
    const Creature& creature = it->second;
    if (creature.owner() != FactionId::Player || !creature.isAlive() || creature.hasLeft()) return false;

    const JobId activeJid = scheduler_.activeJobForWorker(id);
    const JobRecord* activeJob = scheduler_.getJob(activeJid);
    const TileCoord dropHint = (activeJob && pathfinder_.isWalkable(activeJob->target.x, activeJob->target.y))
        ? activeJob->target
        : genReport_.heartCoord;
    if (activeJob && activeJob->kind == JobKind::Deposit) {
        scheduler_.cancelJob(activeJid);
    } else {
        scheduler_.releaseWorker(id);
    }
    dropCarriedGold(id, dropHint);
    workerWorkAccum_.erase(id);
    heldCrew_ = id;
    return true;
}

bool CampaignSim::dropCrew(TileCoord coord) {
    if (heldCrew_ == 0 || outcome_ != CampaignOutcome::InProgress) return false;
    if (!pathfinder_.isWalkable(coord.x, coord.y) || grid_.getOwner(coord.x, coord.y) != FactionId::Player) {
        return false;
    }
    heldCrew_ = 0;
    return true;
}

bool CampaignSim::beginCrewControl(EntityId id) {
    if (controlledCrew_ != 0 || (heldCrew_ != 0 && heldCrew_ != id) ||
        outcome_ != CampaignOutcome::InProgress) return false;
    const auto it = creatures_.find(id);
    if (it == creatures_.end() || it->second.owner() != FactionId::Player ||
        !it->second.isAlive() || it->second.hasLeft()) return false;

    const JobId activeJid = scheduler_.activeJobForWorker(id);
    const JobRecord* activeJob = scheduler_.getJob(activeJid);
    const TileCoord dropHint = (activeJob && pathfinder_.isWalkable(activeJob->target.x, activeJob->target.y))
        ? activeJob->target
        : genReport_.heartCoord;
    if (activeJob && activeJob->kind == JobKind::Deposit) {
        scheduler_.cancelJob(activeJid);
    } else {
        scheduler_.releaseWorker(id);
    }
    dropCarriedGold(id, dropHint);
    workerWorkAccum_.erase(id);
    heldCrew_ = 0;
    controlledCrew_ = id;
    return true;
}

int32_t CampaignSim::scanAndQueueAutoFortify() {
    if (outcome_ != CampaignOutcome::InProgress) {
        return 0;
    }

    // Only auto-fortify when no Dig, Haul, Deposit, Claim, TendPen, or Fortify jobs are queued or assigned for Player.
    for (const auto& [jid, job] : scheduler_.allJobs()) {
        (void)jid;
        if (job.owner != FactionId::Player) continue;
        if (job.state != JobState::Queued && job.state != JobState::Assigned) continue;
        if (job.kind == JobKind::Dig ||
            job.kind == JobKind::Haul ||
            job.kind == JobKind::Deposit ||
            job.kind == JobKind::Claim ||
            job.kind == JobKind::TendPen ||
            job.kind == JobKind::Fortify) {
            return 0;
        }
    }

    TileCoord origin{-1, -1};
    bool hasOrigin = false;
    if (pathfinder_.isWalkable(genReport_.heartCoord.x, genReport_.heartCoord.y)) {
        origin = genReport_.heartCoord;
        hasOrigin = true;
    } else {
        for (const auto& [rid, room] : rooms_.allRooms()) {
            (void)rid;
            if (room.type == RoomType::DungeonHeart) {
                for (const TileCoord& cell : room.cells) {
                    if (pathfinder_.isWalkable(cell.x, cell.y)) {
                        origin = cell;
                        hasOrigin = true;
                        break;
                    }
                }
            }
            if (hasOrigin) break;
        }
        if (!hasOrigin) {
            for (int32_t y = 0; y < grid_.height() && !hasOrigin; ++y) {
                for (int32_t x = 0; x < grid_.width(); ++x) {
                    if (grid_.getOwner(x, y) == FactionId::Player && pathfinder_.isWalkable(x, y)) {
                        origin = {x, y};
                        hasOrigin = true;
                        break;
                    }
                }
            }
        }
    }

    if (!hasOrigin) {
        return 0;
    }

    const TileCoord refHeart = grid_.inBounds(genReport_.heartCoord.x, genReport_.heartCoord.y)
        ? genReport_.heartCoord
        : origin;

    static constexpr int32_t kDx[4] = {1, -1, 0, 0};
    static constexpr int32_t kDy[4] = {0, 0, 1, -1};

    bool found = false;
    TileCoord bestCoord{0, 0};
    int32_t bestDist = std::numeric_limits<int32_t>::max();

    for (int32_t y = 0; y < grid_.height(); ++y) {
        for (int32_t x = 0; x < grid_.width(); ++x) {
            const CellState* cell = grid_.getCell(x, y);
            if (!cell || cell->material != Material::Dirt || cell->fortified) continue;
            if (cell->owner != FactionId::Neutral && cell->owner != FactionId::Player) continue;
            if (scheduler_.hasActiveJobAt({x, y})) continue;

            bool hasReachablePlayerFloorNeighbor = false;
            for (int i = 0; i < 4; ++i) {
                const int32_t nx = x + kDx[i];
                const int32_t ny = y + kDy[i];
                if (!grid_.inBounds(nx, ny)) continue;
                if (grid_.getOwner(nx, ny) == FactionId::Player &&
                    pathfinder_.isWalkable(nx, ny) &&
                    pathfinder_.isReachable(origin, {nx, ny})) {
                    hasReachablePlayerFloorNeighbor = true;
                    break;
                }
            }
            if (!hasReachablePlayerFloorNeighbor) continue;

            const int32_t dist = std::abs(x - refHeart.x) + std::abs(y - refHeart.y);
            if (!found || dist < bestDist) {
                found = true;
                bestDist = dist;
                bestCoord = {x, y};
            }
        }
    }

    if (found) {
        scheduler_.enqueue(JobKind::Fortify, FactionId::Player, kFortifyPriority, bestCoord, 0, kFortifyRequiredWork);
        return 1;
    }

    // Pass 2: upgrade existing Player fortified walls from wallLevel 1..9 -> 10 (lowest level first)
    bool foundUpgrade = false;
    TileCoord bestUpgradeCoord{0, 0};
    uint8_t bestWallLevel = 10;
    int32_t bestUpgradeDist = std::numeric_limits<int32_t>::max();
    for (int32_t y = 0; y < grid_.height(); ++y) {
        for (int32_t x = 0; x < grid_.width(); ++x) {
            const CellState* cell = grid_.getCell(x, y);
            if (!cell || !cell->fortified || cell->owner != FactionId::Player) continue;
            if (cell->wallLevel >= 10) continue;
            if (cell->material == Material::Empty ||
                cell->material == Material::Bedrock ||
                cell->material == Material::SolidRock ||
                cell->material == Material::Lava) {
                continue;
            }
            if (scheduler_.hasActiveJobAt({x, y})) continue;

            bool hasReachablePlayerFloorNeighbor = false;
            for (int i = 0; i < 4; ++i) {
                const int32_t nx = x + kDx[i];
                const int32_t ny = y + kDy[i];
                if (!grid_.inBounds(nx, ny)) continue;
                if (grid_.getOwner(nx, ny) == FactionId::Player &&
                    pathfinder_.isWalkable(nx, ny) &&
                    pathfinder_.isReachable(origin, {nx, ny})) {
                    hasReachablePlayerFloorNeighbor = true;
                    break;
                }
            }
            if (!hasReachablePlayerFloorNeighbor) continue;

            const uint8_t curLv = std::max<uint8_t>(1, cell->wallLevel);
            const int32_t dist = std::abs(x - refHeart.x) + std::abs(y - refHeart.y);
            if (!foundUpgrade || curLv < bestWallLevel || (curLv == bestWallLevel && dist < bestUpgradeDist)) {
                foundUpgrade = true;
                bestWallLevel = curLv;
                bestUpgradeDist = dist;
                bestUpgradeCoord = {x, y};
            }
        }
    }

    if (!foundUpgrade) {
        return 0;
    }

    const int32_t nextLv = std::clamp(static_cast<int32_t>(bestWallLevel) + 1, 2, 10);
    const int64_t requiredWork = std::max<int64_t>(
        kFortifyRequiredWork,
        static_cast<int64_t>(std::llround(Creature::wallUpgradeDurationSeconds(nextLv) * 100.0f)));
    scheduler_.enqueue(JobKind::Fortify, FactionId::Player, kFortifyPriority, bestUpgradeCoord, 0, requiredWork);
    return 1;
}

TileCoord CampaignSim::findNearestTreasuryOrHeart(TileCoord from) const {
    bool foundTreasury = false;
    TileCoord bestTreasury{0, 0};
    int32_t bestDist = std::numeric_limits<int32_t>::max();
    for (const auto& [rid, room] : rooms_.allRooms()) {
        (void)rid;
        if (room.owner != FactionId::Player || room.type != RoomType::Treasury) continue;
        for (const TileCoord& c : room.cells) {
            if (!pathfinder_.isWalkable(c.x, c.y)) continue;
            const int32_t d = std::abs(c.x - from.x) + std::abs(c.y - from.y);
            if (!foundTreasury || d < bestDist || (d == bestDist && c < bestTreasury)) {
                foundTreasury = true;
                bestDist = d;
                bestTreasury = c;
            }
        }
    }
    if (foundTreasury) return bestTreasury;

    if (pathfinder_.isWalkable(genReport_.heartCoord.x, genReport_.heartCoord.y)) {
        return genReport_.heartCoord;
    }
    for (const auto& [rid, room] : rooms_.allRooms()) {
        (void)rid;
        if (room.owner != FactionId::Player || room.type != RoomType::DungeonHeart) continue;
        for (const TileCoord& c : room.cells) {
            if (pathfinder_.isWalkable(c.x, c.y)) return c;
        }
    }
    return genReport_.heartCoord;
}

void CampaignSim::dropCarriedGold(EntityId eid, TileCoord preferredTile) {
    auto carryIt = workerCarryGold_.find(eid);
    if (carryIt == workerCarryGold_.end()) return;
    const int32_t amt = carryIt->second;
    workerCarryGold_.erase(carryIt);
    if (amt <= 0) return;

    TileCoord dropTile = preferredTile;
    if (!pathfinder_.isWalkable(dropTile.x, dropTile.y)) {
        if (pathfinder_.isWalkable(genReport_.heartCoord.x, genReport_.heartCoord.y)) {
            dropTile = genReport_.heartCoord;
        } else {
            bool found = false;
            for (int32_t y = 0; y < grid_.height() && !found; ++y) {
                for (int32_t x = 0; x < grid_.width(); ++x) {
                    if (grid_.getOwner(x, y) == FactionId::Player && pathfinder_.isWalkable(x, y)) {
                        dropTile = {x, y};
                        found = true;
                        break;
                    }
                }
            }
        }
    }

    floorGold_[dropTile] += amt;
    bool hasHaul = false;
    for (const auto& [jid, job] : scheduler_.allJobs()) {
        (void)jid;
        if (job.kind == JobKind::Haul &&
            job.target == dropTile &&
            (job.state == JobState::Queued || job.state == JobState::Assigned)) {
            hasHaul = true;
            break;
        }
    }
    if (!hasHaul) {
        scheduler_.enqueue(JobKind::Haul, FactionId::Player, kHaulPriority, dropTile, 0, 250);
    }
}

void CampaignSim::tickWorkers(float dt) {
    syncDirtyChunks();
    scanAndQueueAutoFortify();

    for (auto& [eid, creature] : creatures_) {
        if (!creature.isAlive() || creature.hasLeft() || creature.owner() != FactionId::Player) {
            if (workerCarryGold_.contains(eid)) {
                const JobId activeJid = scheduler_.activeJobForWorker(eid);
                const JobRecord* activeJob = scheduler_.getJob(activeJid);
                const TileCoord dropHint = (activeJob && pathfinder_.isWalkable(activeJob->target.x, activeJob->target.y))
                    ? activeJob->target
                    : genReport_.heartCoord;
                if (activeJob && activeJob->kind == JobKind::Deposit) {
                    scheduler_.cancelJob(activeJid);
                } else {
                    scheduler_.releaseWorker(eid);
                }
                dropCarriedGold(eid, dropHint);
            }
            workerWorkAccum_.erase(eid);
            continue;
        }
        if (eid == heldCrew_ || eid == controlledCrew_) {
            workerWorkAccum_.erase(eid);
            continue;
        }
        JobId jid = scheduler_.activeJobForWorker(eid);
        const JobRecord* active = scheduler_.getJob(jid);
        if (active && active->kind == JobKind::Claim && floorGold_.contains(active->target)) {
            scheduler_.releaseWorker(eid);
            workerWorkAccum_.erase(eid);
            jid = 0;
            active = nullptr;
        }
        if (!active || active->priority < kDigPriority) {
            static const std::vector<JobKind> workKinds{
                JobKind::Dig, JobKind::Haul, JobKind::Deposit, JobKind::Claim, JobKind::Fortify, JobKind::TendPen
            };
            const JobId prevJid = jid;
            const JobKind prevKind = active ? active->kind : JobKind::Dig;
            const TileCoord prevTarget = active ? active->target : genReport_.heartCoord;
            const JobId newJob = scheduler_.assignNextJob(
                eid, FactionId::Player,
                workKinds,
                [this, eid](const JobRecord& job) {
                    if (job.kind == JobKind::Deposit) {
                        return workerCarryGold_.contains(eid) && isJobReachable(job);
                    }
                    return (job.kind != JobKind::Claim || !floorGold_.contains(job.target)) &&
                        isJobReachable(job);
                },
                true);
            if (newJob != 0) {
                if (prevJid != 0 && prevKind == JobKind::Deposit) {
                    scheduler_.cancelJob(prevJid);
                    dropCarriedGold(eid, prevTarget);
                }
                workerWorkAccum_.erase(eid);
                jid = newJob;
            }
        }
        if (jid == 0) {
            if (workerCarryGold_.contains(eid)) {
                dropCarriedGold(eid, genReport_.heartCoord);
            }
            continue;
        }

        const JobRecord* job = scheduler_.getJob(jid);
        if (!job) {
            workerWorkAccum_.erase(eid);
            continue;
        }

        const float rate = 120.0f + static_cast<float>(creature.stats().digging) * 20.0f;
        float& accum = workerWorkAccum_[eid];
        accum += dt * rate;
        const int64_t workDelta = static_cast<int64_t>(accum);
        if (workDelta <= 0) continue;
        accum -= static_cast<float>(workDelta);
        scheduler_.advanceJob(jid, eid, workDelta);

        const JobRecord* after = scheduler_.getJob(jid);
        if (after && after->state == JobState::Completed) {
            workerWorkAccum_.erase(eid);
            if (after->kind == JobKind::Dig) {
                const Material dugMat = grid_.getMaterial(after->target.x, after->target.y);
                int32_t extracted = 0;
                if (grid_.digTile(after->target.x, after->target.y, &extracted)) {
                    // Leave dug dirt unclaimed (Neutral) so Delver must Haul then Claim.
                    grid_.revealRadius(after->target.x, after->target.y, 3);
                    economy_.add(ResourceType::Stone, 15 * kMilliScale);
                    if (extracted > 0) {
                        if (dugMat == Material::GoldSeam) {
                            floorGold_[after->target] += extracted;
                        } else {
                            economy_.add(ResourceType::Ore, static_cast<FixedMilli>(extracted) * kMilliScale);
                        }
                    }
                    // Deterministic Gold seepage dropped onto the floor (boosted near OreVein).
                    bool nearOreVein = (extracted > 0);
                    if (!nearOreVein) {
                        for (int32_t dy = -3; dy <= 3 && !nearOreVein; ++dy) {
                            for (int32_t dx = -3; dx <= 3; ++dx) {
                                const int32_t nx = after->target.x + dx;
                                const int32_t ny = after->target.y + dy;
                                if (grid_.inBounds(nx, ny) && grid_.getMaterial(nx, ny) == Material::OreVein) {
                                    nearOreVein = true;
                                    break;
                                }
                            }
                        }
                    }
                    const int32_t seepageGold = nearOreVein
                        ? lootRng_.rangeInt(25, 65)
                        : lootRng_.rangeInt(5, 20);
                    floorGold_[after->target] += seepageGold;
                    scheduler_.enqueue(JobKind::Haul, FactionId::Player, kHaulPriority, after->target, 0, 250);
                    scheduler_.enqueue(JobKind::Claim, FactionId::Player, kClaimPriority, after->target, 0, kClaimRequiredWork);
                    creature.grantXp(25, true);
                    ++objectives_.tilesExcavatedOrClaimed;
                }
            } else if (after->kind == JobKind::Haul) {
                auto it = floorGold_.find(after->target);
                if (it != floorGold_.end() && it->second > 0) {
                    const int32_t cap = std::max(1, creature.goldCarryCapacity());
                    const int32_t amt = std::min(it->second, cap);
                    workerCarryGold_[eid] += amt;
                    it->second -= amt;
                    if (it->second <= 0) {
                        floorGold_.erase(it);
                    } else {
                        scheduler_.enqueue(JobKind::Haul, FactionId::Player, kHaulPriority, after->target, 0, 250);
                    }
                    const TileCoord depositTarget = findNearestTreasuryOrHeart(after->target);
                    const int32_t dist = std::abs(depositTarget.x - after->target.x) + std::abs(depositTarget.y - after->target.y);
                    const int64_t depositWork = std::max<int64_t>(100, static_cast<int64_t>(dist) * 120);
                    const JobId depId = scheduler_.enqueue(JobKind::Deposit, FactionId::Player, kHaulPriority, depositTarget, 0, depositWork);
                    scheduler_.assignNextJob(
                        eid, FactionId::Player,
                        {JobKind::Deposit},
                        [depId](const JobRecord& j) { return j.id == depId; },
                        false);
                }
            } else if (after->kind == JobKind::Deposit) {
                auto carryIt = workerCarryGold_.find(eid);
                if (carryIt != workerCarryGold_.end() && carryIt->second > 0) {
                    const int32_t amt = carryIt->second;
                    economy_.add(ResourceType::Gold, static_cast<FixedMilli>(amt) * kMilliScale);
                    lastGoldSeepage_ = amt;
                    workerCarryGold_.erase(carryIt);
                    creature.grantXp(1, true);
                }
            } else if (after->kind == JobKind::Claim) {
                const FactionId curOwner = grid_.getOwner(after->target.x, after->target.y);
                if (curOwner == FactionId::Neutral) {
                    if (grid_.claimTile(after->target.x, after->target.y, FactionId::Player, false)) {
                        grid_.revealRadius(after->target.x, after->target.y, 2);
                        creature.grantXp(10, true);
                        ++objectives_.tilesExcavatedOrClaimed;
                    }
                } else if (curOwner != FactionId::Player) {
                    // First pass strips enemy ownership -> Neutral, then re-enqueues second Claim pass.
                    grid_.setOwner(after->target.x, after->target.y, FactionId::Neutral);
                    scheduler_.enqueue(JobKind::Claim, FactionId::Player, kClaimPriority, after->target, 0, kClaimRequiredWork);
                    creature.grantXp(10, true);
                }
            } else if (after->kind == JobKind::Fortify) {
                const CellState* cell = grid_.getCell(after->target.x, after->target.y);
                if (cell && cell->fortified) {
                    if (grid_.upgradeWallTile(after->target.x, after->target.y, FactionId::Player)) {
                        creature.grantXp(15, true);
                    }
                } else {
                    if (grid_.fortifyTile(after->target.x, after->target.y, FactionId::Player)) {
                        creature.grantXp(10, true);
                    }
                }
            }
        }
    }
}

void CampaignSim::tickCreatures(double dt) {
    // Continuous per-species Food consumption via double accumulator + periodic return check every 5s (100 ticks)
    const bool feedTick = (tickCount_ % 100 == 0);
    for (auto& [eid, creature] : creatures_) {
        if (!creature.isAlive()) {
            creatureFoodAccumMilli_.erase(eid);
            continue;
        }

        if (creature.hasLeft()) {
            creatureFoodAccumMilli_.erase(eid);
            const FixedMilli foodBalance = economy_.getBalance(ResourceType::Food);
            if (feedTick && foodBalance >= 50 * kMilliScale) {
                if (creature.hunger() >= 50) {
                    creature.feed(25);
                }
                if (creature.readyToReturn(foodBalance)) {
                    creature.setLeft(false);
                    creature.feed(20);
                    if (creature.morale() < 25) {
                        creature.boostMorale(25 - creature.morale());
                    }
                }
            }
            continue;
        }

        bool fed = true;
        if (creature.owner() == FactionId::Player) {
            double& accum = creatureFoodAccumMilli_[eid];
            accum += (dt / 60.0) *
                     static_cast<double>(RosterUtils::speciesFoodPerMin(creature.species())) *
                     static_cast<double>(kMilliScale);
            constexpr double kFoodEps = 1e-9;
            if (accum + kFoodEps >= static_cast<double>(kMilliScale)) {
                const int64_t wholeUnits = static_cast<int64_t>((accum + kFoodEps) / static_cast<double>(kMilliScale));
                const FixedMilli spendMilli = wholeUnits * kMilliScale;
                if (economy_.spend(ResourceType::Food, spendMilli)) {
                    accum -= static_cast<double>(spendMilli);
                    if (creature.hunger() > 0) {
                        creature.feed(static_cast<int32_t>(std::min<int64_t>(25, wholeUnits * 5)));
                    }
                } else {
                    const FixedMilli availFood = economy_.getBalance(ResourceType::Food);
                    const int64_t partialUnits = availFood / kMilliScale;
                    if (partialUnits > 0 && economy_.spend(ResourceType::Food, partialUnits * kMilliScale)) {
                        accum -= static_cast<double>(partialUnits * kMilliScale);
                        if (creature.hunger() > 0) {
                            creature.feed(static_cast<int32_t>(std::min<int64_t>(25, partialUnits * 5)));
                        }
                    } else {
                        accum = std::min(accum, static_cast<double>(kMilliScale));
                        fed = false;
                    }
                }
            } else {
                fed = (economy_.getBalance(ResourceType::Food) >= kMilliScale);
            }
        }
        creature.tickNeeds(static_cast<float>(dt), fed, true);

        if (creature.wantsToLeave()) {
            if (heldCrew_ == eid) heldCrew_ = 0;
            if (controlledCrew_ == eid) controlledCrew_ = 0;
            const JobId activeJid = scheduler_.activeJobForWorker(eid);
            const JobRecord* activeJob = scheduler_.getJob(activeJid);
            const TileCoord dropHint = (activeJob && pathfinder_.isWalkable(activeJob->target.x, activeJob->target.y))
                ? activeJob->target
                : genReport_.heartCoord;
            if (activeJob && activeJob->kind == JobKind::Deposit) {
                scheduler_.cancelJob(activeJid);
            } else {
                scheduler_.releaseWorker(eid);
            }
            dropCarriedGold(eid, dropHint);
            creature.setLeft(true);
            ++desertedCount_;
            workerWorkAccum_.erase(eid);
            creatureFoodAccumMilli_.erase(eid);
        }
    }
}

void CampaignSim::tickEncounters() {
    int32_t avgLevel = 1;
    if (!rooms_.allRooms().empty()) {
        int32_t sum = 0;
        for (const auto& [rid, r] : rooms_.allRooms()) sum += r.level;
        avgLevel = std::max(1, sum / static_cast<int32_t>(rooms_.allRooms().size()));
    }
    const int32_t wealth = static_cast<int32_t>(economy_.getBalance(ResourceType::Gold) / kMilliScale);
    auto spawned = director_.tick(simTimeSeconds_, avgLevel, wealth);
    for (const auto& ev : spawned) {
        spawnRaidWave(ev.kind, ev.threatBudget, ev.triggerTimeSec);
    }
}

void CampaignSim::tickCombat(float dt) {
    if (activeRaiders_.empty()) {
        if (waveActive_) {
            waveActive_ = false;
            ++objectives_.raidWavesRepelled;
        }
        return;
    }

    // 1. Alive player defenders strike frontmost raider once per simulated second (20 ticks).
    if (tickCount_ % 20 == 0) {
        for (auto& [eid, creature] : creatures_) {
            if (eid == heldCrew_ || !creature.isAlive() || creature.hasLeft() || creature.owner() != FactionId::Player) continue;
            if (activeRaiders_.empty()) break;
            const int32_t dmg = std::max(1, creature.stats().combat);
            ActiveRaider& target = activeRaiders_.front();
            target.hp -= dmg;
            if (target.hp <= 0) {
                creature.grantXp(30, true);
                activeRaiders_.erase(activeRaiders_.begin());
            }
        }
    }

    // 2. Remaining raiders attack frontmost alive defender, or the Dungeon Heart if undefended.
    for (auto& r : activeRaiders_) {
        r.attackCooldownSec -= static_cast<double>(dt);
        if (r.attackCooldownSec > 0.0) continue;
        r.attackCooldownSec = 1.0;

        Creature* defender = nullptr;
        for (auto& [eid, creature] : creatures_) {
            if (eid != heldCrew_ && creature.isAlive() && !creature.hasLeft() && creature.owner() == FactionId::Player) {
                defender = &creature;
                break;
            }
        }
        if (defender) {
            defender->takeDamage(r.attack);
            if (!defender->isAlive()) {
                const EntityId deadId = defender->id();
                const JobId activeJid = scheduler_.activeJobForWorker(deadId);
                const JobRecord* activeJob = scheduler_.getJob(activeJid);
                const TileCoord dropHint = (activeJob && pathfinder_.isWalkable(activeJob->target.x, activeJob->target.y))
                    ? activeJob->target
                    : genReport_.heartCoord;
                if (activeJob && activeJob->kind == JobKind::Deposit) {
                    scheduler_.cancelJob(activeJid);
                } else {
                    scheduler_.releaseWorker(deadId);
                }
                dropCarriedGold(deadId, dropHint);
                workerWorkAccum_.erase(deadId);
                creatureFoodAccumMilli_.erase(deadId);
            }
        } else {
            dungeonHeartHP_ = std::max(0, dungeonHeartHP_ - r.attack);
            if (dungeonHeartHP_ <= 0) break;
        }
    }

    if (activeRaiders_.empty() && waveActive_ && dungeonHeartHP_ > 0) {
        waveActive_ = false;
        ++objectives_.raidWavesRepelled;
    }
}

void CampaignSim::evaluateOutcome() {
    if (outcome_ != CampaignOutcome::InProgress) return;
    if (dungeonHeartHP_ <= 0) {
        outcome_ = CampaignOutcome::Defeat;
    } else if (config_.useGateWinCondition) {
        if (dungeonGateClaimed_) {
            outcome_ = CampaignOutcome::Victory;
        }
    } else if (objectives_.allComplete()) {
        outcome_ = CampaignOutcome::Victory;
    } else if (config_.skirmishTimeLimitSeconds > 0.0 && simTimeSeconds_ >= config_.skirmishTimeLimitSeconds) {
        outcome_ = (dungeonHeartHP_ > 0) ? CampaignOutcome::Victory : CampaignOutcome::Defeat;
    }
}

bool CampaignSim::spawnDevEnemy(HostileRole role, TileCoord coord) {
    if (!grid_.inBounds(coord.x, coord.y)) return false;
    if (grid_.getMaterial(coord.x, coord.y) != Material::Empty) return false;
    SpatialEnemy e;
    e.id = nextSpatialEnemyId_++;
    e.role = role;
    e.tile = coord;
    switch (role) {
        case HostileRole::Soldier:     e.maxHp = 120; e.attack = 14; e.blocksMovement = false; break;
        case HostileRole::Archer:      e.maxHp = 80;  e.attack = 18; e.blocksMovement = false; break;
        case HostileRole::Spellcaster: e.maxHp = 75;  e.attack = 22; e.blocksMovement = false; break;
        case HostileRole::Tank:        e.maxHp = 260; e.attack = 10; e.blocksMovement = true;  break;
    }
    e.hp = e.maxHp;
    spatialEnemies_.push_back(e);
    return true;
}

bool CampaignSim::claimDungeonGate(TileCoord coord) {
    if (dungeonGateCoord_.x < 0 || coord != dungeonGateCoord_) return false;
    if (bossEncounter_.missionNumber > 0 && !bossEncounter_.gateUnlocked) return false;
    if (grid_.getOwner(coord.x, coord.y) != FactionId::Player) return false;
    for (const auto& e : spatialEnemies_) {
        if (e.hp > 0 && std::abs(e.tile.x - coord.x) <= 4 && std::abs(e.tile.y - coord.y) <= 4) {
            return false; // Gate still defended
        }
    }
    dungeonGateClaimed_ = true;
    evaluateOutcome();
    return true;
}

bool CampaignSim::purchaseDelverSpeedUpgrade() {
    if (!delverSpeedUpgrade_.researched || delverSpeedUpgrade_.purchased) return false;
    const FixedMilli cost = static_cast<FixedMilli>(delverSpeedUpgrade_.goldCost) * kMilliScale;
    if (!economy_.spend(ResourceType::Gold, cost)) return false;
    delverSpeedUpgrade_.purchased = true;
    return true;
}

float CampaignSim::delverSpeedMultiplierAt(TileCoord coord) const noexcept {
    if (!delverSpeedUpgrade_.purchased) return 1.0f;
    if (delverSpeedUpgrade_.heartCentered) {
        const float dx = static_cast<float>(coord.x - genReport_.heartCoord.x);
        const float dy = static_cast<float>(coord.y - genReport_.heartCoord.y);
        if ((dx * dx + dy * dy) <= (delverSpeedUpgrade_.radiusTiles * delverSpeedUpgrade_.radiusTiles)) {
            return delverSpeedUpgrade_.speedMultiplier;
        }
    }
    return 1.0f;
}

void CampaignSim::configureBossEncounter(int32_t missionNumber, const std::string& bossId,
                                         TileCoord arenaMin, TileCoord arenaMax,
                                         int32_t maxHp, int32_t maxPhases, float disengageSec) {
    bossEncounter_ = BossEncounterRuntime{};
    bossEncounter_.missionNumber = missionNumber;
    bossEncounter_.bossId = bossId;
    bossEncounter_.arenaMin = arenaMin;
    bossEncounter_.arenaMax = arenaMax;
    bossEncounter_.maxHp = std::max(1, maxHp);
    bossEncounter_.hp = bossEncounter_.maxHp;
    bossEncounter_.maxPhases = std::max(1, maxPhases);
    bossEncounter_.disengageDurationSec = std::max(1.0f, disengageSec);
}

bool CampaignSim::engageBoss(TileCoord attackerTile) {
    if (bossEncounter_.missionNumber <= 0 || bossEncounter_.state == BossEncounterState::Defeated) return false;
    if (attackerTile.x < bossEncounter_.arenaMin.x || attackerTile.x > bossEncounter_.arenaMax.x ||
        attackerTile.y < bossEncounter_.arenaMin.y || attackerTile.y > bossEncounter_.arenaMax.y) {
        return false; // Prevent safe-side engagement outside arena
    }
    if (bossEncounter_.state == BossEncounterState::Idle || bossEncounter_.state == BossEncounterState::Disengaging) {
        bossEncounter_.state = BossEncounterState::Engaged;
        bossEncounter_.disengageTimerSec = 0.0f;
    }
    return true;
}

bool CampaignSim::triggerBossOpening(float openingDamageRatio, float vulnWindowSec) {
    if (bossEncounter_.state != BossEncounterState::Engaged && bossEncounter_.state != BossEncounterState::Vulnerable) {
        return false;
    }
    const int32_t burstDmg = static_cast<int32_t>(std::round(static_cast<float>(bossEncounter_.maxHp) * std::clamp(openingDamageRatio, 0.0f, 1.0f)));
    bossEncounter_.hp = std::max(0, bossEncounter_.hp - burstDmg);
    if (bossEncounter_.hp <= 0) {
        bossEncounter_.state = BossEncounterState::Defeated;
        bossEncounter_.gateUnlocked = true;
    } else {
        bossEncounter_.state = BossEncounterState::Vulnerable;
        bossEncounter_.vulnerabilityTimerSec = std::max(1.0f, vulnWindowSec);
        if (bossEncounter_.phase < bossEncounter_.maxPhases) {
            ++bossEncounter_.phase;
        }
    }
    return true;
}

bool CampaignSim::damageBoss(int32_t amount, TileCoord attackerTile) {
    if (amount <= 0 || !engageBoss(attackerTile)) return false;
    const int32_t effective = (bossEncounter_.state == BossEncounterState::Vulnerable) ? amount : std::max(1, amount / 2);
    bossEncounter_.hp = std::max(0, bossEncounter_.hp - effective);
    if (bossEncounter_.hp <= 0) {
        bossEncounter_.state = BossEncounterState::Defeated;
        bossEncounter_.gateUnlocked = true;
    }
    return true;
}

void CampaignSim::withdrawFromBossArena() {
    if (bossEncounter_.state == BossEncounterState::Engaged || bossEncounter_.state == BossEncounterState::Vulnerable) {
        bossEncounter_.state = BossEncounterState::Disengaging;
        bossEncounter_.disengageTimerSec = bossEncounter_.disengageDurationSec;
        bossEncounter_.vulnerabilityTimerSec = 0.0f;
    }
}

bool CampaignSim::revealNextBossHint() {
    if (bossEncounter_.missionNumber <= 0 || bossEncounter_.revealedHintLevel >= 3) return false;
    ++bossEncounter_.revealedHintLevel;
    return true;
}

bool CampaignSim::trainCreatureInRoom(EntityId creatureId, RoomId roomId) {
    auto it = creatures_.find(creatureId);
    if (it == creatures_.end()) return false;
    const RoomInstance* room = rooms_.getRoom(roomId);
    if (!room || room->owner != it->second.owner()) return false;
    if (!it->second.canUpgradeInRoom(room->type, room->level)) return false;

    if (room->type == RoomType::Archive || room->type == RoomType::RitualChamber) {
        it->second.study(1, true);
        it->second.grantXp(room->type == RoomType::RitualChamber ? 55 : 40, true);
    } else {
        const std::string statName = (room->type == RoomType::Forge) ? "crafting" : "combat";
        it->second.trainStat(statName, 1, true);
        it->second.grantXp(room->type == RoomType::Forge ? 45 : 40, true);
    }
    return true;
}

bool CampaignSim::chooseCreatureSpecialization(EntityId creatureId, const std::string& specId) {
    auto it = creatures_.find(creatureId);
    if (it == creatures_.end()) return false;
    return it->second.chooseSpecialization(specId);
}

bool CampaignSim::isJobReachable(const JobRecord& job) const {
    if (!grid_.inBounds(job.target.x, job.target.y)) {
        return false;
    }

    TileCoord origin{-1, -1};
    bool hasOrigin = false;
    if (pathfinder_.isWalkable(genReport_.heartCoord.x, genReport_.heartCoord.y)) {
        origin = genReport_.heartCoord;
        hasOrigin = true;
    } else {
        for (const auto& [rid, room] : rooms_.allRooms()) {
            (void)rid;
            if (room.type == RoomType::DungeonHeart) {
                for (const TileCoord& cell : room.cells) {
                    if (pathfinder_.isWalkable(cell.x, cell.y)) {
                        origin = cell;
                        hasOrigin = true;
                        break;
                    }
                }
            }
            if (hasOrigin) break;
        }
        if (!hasOrigin) {
            for (int32_t y = 0; y < grid_.height() && !hasOrigin; ++y) {
                for (int32_t x = 0; x < grid_.width(); ++x) {
                    if (grid_.getOwner(x, y) == FactionId::Player && pathfinder_.isWalkable(x, y)) {
                        origin = {x, y};
                        hasOrigin = true;
                        break;
                    }
                }
            }
        }
    }

    if (!hasOrigin) {
        return false;
    }

    if (pathfinder_.isWalkable(job.target.x, job.target.y)) {
        return pathfinder_.isReachable(origin, job.target);
    }

    static constexpr int32_t kDx[4] = {1, -1, 0, 0};
    static constexpr int32_t kDy[4] = {0, 0, 1, -1};
    for (int i = 0; i < 4; ++i) {
        const TileCoord nb{job.target.x + kDx[i], job.target.y + kDy[i]};
        if (pathfinder_.isWalkable(nb.x, nb.y) && pathfinder_.isReachable(origin, nb)) {
            return true;
        }
    }
    return false;
}

std::set<ChunkCoord> CampaignSim::consumeVisualDirtyChunks() {
    std::set<ChunkCoord> out;
    out.swap(visualDirtyChunks_);
    return out;
}

bool CampaignSim::consumeVisualFullRebuild() {
    const bool out = visualFullRebuild_;
    visualFullRebuild_ = false;
    return out;
}

void CampaignSim::syncDirtyChunks() {
    auto dirty = grid_.consumeDirtyChunks();
    if (!dirty.empty()) {
        visualDirtyChunks_.insert(dirty.begin(), dirty.end());
        pathfinder_.rebuildDirtyChunks(dirty);
    }
}

SaveBlob CampaignSim::saveSnapshot() const {
    CampaignMetaSnapshot meta;
    meta.dungeonHeartHP = dungeonHeartHP_;
    meta.maxDungeonHeartHP = kMaxDungeonHeartHP;
    meta.outcome = outcome_;
    meta.objectives = objectives_;
    meta.activeRaiders = activeRaiders_;
    meta.raidsSeen = raidsSeen_;
    meta.nextRaiderId = nextRaiderId_;
    meta.nextEntityId = nextEntityId_;
    meta.tickCount = tickCount_;
    meta.speedMultiplier = speedMultiplier_;
    meta.waveActive = waveActive_;
    meta.desertedCount = desertedCount_;
    meta.lootRngState = lootRng_.state();
    meta.penRngState = penRng_.state();
    meta.nameRngState = nameRng_.state();
    meta.bloodDripsEnabled = bloodDripsEnabled_;
    meta.genReport = genReport_;
    meta.floorGold = floorGold_;
    meta.nextSpawnQueueId = nextSpawnQueueId_;
    meta.spawnQueue = spawnQueue_;
    meta.workerCarryGold = workerCarryGold_;

    return SaveSerializer::serializeSnapshot(
        config_.seed, simTimeSeconds_, grid_, economy_, rooms_,
        creatures_, scheduler_, pens_, director_, meta);
}

bool CampaignSim::loadSnapshot(const SaveBlob& blob) {
    uint64_t seedOut = 0;
    double timeOut = 0.0;
    WorldGrid gridOut(1, 1, config_.tileSizeCm);
    Economy econOut;
    RoomGraph roomsOut(gridOut);
    std::map<EntityId, Creature> creaturesOut;
    JobScheduler schedOut;
    PenSimulation pensOut;
    EncounterDirector dirOut(0);
    CampaignMetaSnapshot metaOut;

    if (!SaveSerializer::deserializeSnapshot(
            blob, seedOut, timeOut, gridOut, econOut, roomsOut,
            creaturesOut, schedOut, pensOut, dirOut, metaOut)) {
        return false;
    }

    config_.seed = seedOut;
    config_.width = gridOut.width();
    config_.height = gridOut.height();
    config_.tileSizeCm = gridOut.tileSizeCm();
    simTimeSeconds_ = timeOut;
    accumulatorSeconds_ = 0.0;

    grid_ = std::move(gridOut);
    economy_ = std::move(econOut);
    rooms_.restoreState(roomsOut.allRooms(), roomsOut.nextRoomId());
    creatures_ = std::move(creaturesOut);
    heldCrew_ = 0;
    controlledCrew_ = 0;
    scheduler_ = std::move(schedOut);
    pens_ = std::move(pensOut);
    director_ = std::move(dirOut);

    dungeonHeartHP_ = std::clamp(metaOut.dungeonHeartHP, 0, kMaxDungeonHeartHP);
    outcome_ = metaOut.outcome;
    objectives_ = metaOut.objectives;
    activeRaiders_ = std::move(metaOut.activeRaiders);
    raidsSeen_ = std::move(metaOut.raidsSeen);
    nextRaiderId_ = (metaOut.nextRaiderId == 0) ? 1 : metaOut.nextRaiderId;
    nextEntityId_ = (metaOut.nextEntityId == 0) ? 1 : metaOut.nextEntityId;
    tickCount_ = metaOut.tickCount;
    speedMultiplier_ = (metaOut.speedMultiplier == 0 || metaOut.speedMultiplier == 1 ||
                        metaOut.speedMultiplier == 2 || metaOut.speedMultiplier == 4)
                           ? metaOut.speedMultiplier
                           : 1;
    waveActive_ = metaOut.waveActive;
    desertedCount_ = metaOut.desertedCount;
    lootRng_.setState(metaOut.lootRngState);
    penRng_.setState(metaOut.penRngState);
    nameRng_.setState(metaOut.nameRngState);
    bloodDripsEnabled_ = metaOut.bloodDripsEnabled;
    genReport_ = metaOut.genReport;
    floorGold_ = std::move(metaOut.floorGold);
    spawnQueue_ = std::move(metaOut.spawnQueue);
    nextSpawnQueueId_ = (metaOut.nextSpawnQueueId == 0) ? 1 : metaOut.nextSpawnQueueId;
    workerCarryGold_ = std::move(metaOut.workerCarryGold);
    recentlyEmergedIds_.clear();
    creatureFoodAccumMilli_.clear();
    if (blob.version >= 4) {
        recalculateStorageCapacities();
    }

    pathfinder_.rebuildAll();
    (void)grid_.consumeDirtyChunks();
    visualDirtyChunks_.clear();
    visualFullRebuild_ = true;
    workerWorkAccum_.clear();
    return verifyInvariants();
}

bool CampaignSim::verifyInvariants() const {
    if (dungeonHeartHP_ < 0 || dungeonHeartHP_ > kMaxDungeonHeartHP) return false;
    if (!economy_.verifyInvariants() ||
        !rooms_.verifyInvariants() ||
        !scheduler_.verifyInvariants() ||
        !pens_.verifyInvariants()) {
        return false;
    }
    for (const auto& [eid, amt] : workerCarryGold_) {
        if (amt <= 0) return false;
        const auto cit = creatures_.find(eid);
        if (cit == creatures_.end() || !cit->second.isAlive() || cit->second.hasLeft()) return false;
        if (eid == heldCrew_ || eid == controlledCrew_) return false;
    }
    return true;
}

} // namespace devil::core

namespace devil::core {

void CampaignSim::startMission(int32_t missionNumber) {
    currentMission_ = std::clamp(missionNumber, 1, 100);
    if (currentMission_ <= 20) currentBiome_ = BiomeId::Deephold;
    else if (currentMission_ <= 40) currentBiome_ = BiomeId::SunkenRoots;
    else if (currentMission_ <= 60) currentBiome_ = BiomeId::CinderKilns;
    else if (currentMission_ <= 80) currentBiome_ = BiomeId::SaltCatacombs;
    else currentBiome_ = BiomeId::HollowSanctum;

    if (currentMission_ == 1) {
        config_.width = 24;
        config_.height = 24;
    } else if (currentMission_ == 2) {
        config_.width = 32;
        config_.height = 84;
    } else {
        config_.width = std::min(128, 24 + (currentMission_ / 4) * 2);
        config_.height = std::min(128, 24 + (currentMission_ / 3) * 2);
    }
    config_.useGateWinCondition = true;
    newCampaign(20261226ULL + static_cast<uint64_t>(currentMission_) * 997ULL);

    const TileCoord h = genReport_.heartCoord;
    const TileCoord gate{h.x, std::max(2, h.y - std::min(h.y - 2, 8 + currentMission_ / 2))};
    grid_.setMaterial(gate.x, gate.y, Material::Empty);
    setDungeonGate(gate);

    // Spawn scaled SpatialEnemy defenders along the approach
    const int32_t enemyCount = 2 + (currentMission_ / 5);
    for (int32_t i = 0; i < enemyCount; ++i) {
        const TileCoord et{
            std::clamp(gate.x + ((i % 3) - 1), 2, config_.width - 3),
            std::clamp(gate.y + 1 + (i / 3), 2, config_.height - 3)
        };
        grid_.setMaterial(et.x, et.y, Material::Empty);
        const HostileRole role = static_cast<HostileRole>(i % 4);
        spawnDevEnemy(role, et);
    }

    // Configure milestone boss on every 10th mission (10, 20, ..., 100)
    if (currentMission_ % 10 == 0) {
        const int32_t tier = currentMission_ / 10;
        const int32_t bossHp = 1200 + (tier - 1) * 750;
        const int32_t phases = std::min(4, 1 + (tier / 3));
        const TileCoord aMin{std::max(1, gate.x - 6), std::max(1, gate.y - 4)};
        const TileCoord aMax{std::min(config_.width - 2, gate.x + 6), std::min(config_.height - 2, gate.y + 8)};
        configureBossEncounter(
            currentMission_,
            "boss_mission_" + std::to_string(currentMission_),
            aMin, aMax, bossHp, phases, 6.0f);
    }
}
} // namespace devil::core
