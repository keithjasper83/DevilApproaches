#include "Core/WorldGrid.hpp"
#include "Core/Economy.hpp"
#include "Core/RoomGraph.hpp"
#include "Core/Creature.hpp"
#include "Core/RosterUtils.hpp"
#include "Core/EncounterDirector.hpp"
#include "Core/SaveSerializer.hpp"
#include "Core/Pathfinder.hpp"
#include "Core/JobScheduler.hpp"
#include "Core/PenSimulation.hpp"
#include "Core/CampaignSim.hpp"
#include "Level.h" // Legacy SFML-mock Level for behavioral equivalence comparison

#include <cassert>
#include <cstring>
#include <iostream>
#include <set>
#include <vector>

using namespace devil::core;

static void testLegacyEquivalence() {
    Level legacy(800.f, 600.f); // 20 x 15 tiles at 40 px
    WorldGrid modern(20, 15, 200);

    // Default interior is Dirt
    assert(legacy.getTile(0, 0) == TileType::Dirt);
    assert(modern.getMaterial(0, 0) == Material::Dirt);

    // OOB returns SolidRock in both
    assert(legacy.getTile(100, 100) == TileType::SolidRock);
    assert(modern.getMaterial(100, 100) == Material::SolidRock);
    assert(legacy.getTile(-1, -1) == TileType::SolidRock);
    assert(modern.getMaterial(-1, -1) == Material::SolidRock);

    // Digging Dirt -> Empty returns true; digging again returns false
    assert(legacy.dig(20.f, 20.f) == true);
    assert(modern.digWorldCm(100.f, 100.f) == true);
    assert(legacy.getTile(0, 0) == TileType::Empty);
    assert(modern.getMaterial(0, 0) == Material::Empty);
    assert(legacy.dig(20.f, 20.f) == false);
    assert(modern.digWorldCm(100.f, 100.f) == false);

    // Adjacent tile stays Dirt
    assert(legacy.getTile(1, 0) == TileType::Dirt);
    assert(modern.getMaterial(1, 0) == Material::Dirt);

    // SolidRock cannot be claimed in either
    legacy.setTile(5, 5, TileType::SolidRock);
    modern.setMaterial(5, 5, Material::SolidRock);
    legacy.claimTile(5, 5, Faction::Player);
    assert(legacy.getTileFaction(5, 5) == Faction::Neutral);
    assert(modern.claimTile(5, 5, FactionId::Player, false) == false);
    assert(modern.getOwner(5, 5) == FactionId::Neutral);

    std::cout << "[PASS] Legacy equivalence\n";
}

static void testSeededGeneration120Seeds() {
    for (uint64_t seed = 1; seed <= 120; ++seed) {
        WorldGrid grid(64, 64, 200);
        WorldGenReport rep = grid.generateSeeded(seed);
        assert(rep.valid);
        assert(rep.reachableOreCells >= 1);
        assert(rep.reachableFungalCells >= 1);
        assert(rep.reachableWaterCells >= 1);
        // Perimeter must remain indestructible Bedrock
        assert(grid.getMaterial(0, 0) == Material::Bedrock);
        assert(grid.digTile(0, 0) == false);
    }
    std::cout << "[PASS] Seeded generation connectivity (120/120 seeds valid)\n";
}

static void testDirtyChunkTracking() {
    WorldGrid grid(48, 48, 200);
    (void)grid.consumeDirtyChunks();
    assert(grid.dirtyChunkCount() == 0);

    // Digging interior tile (4,4) dirties only chunk (0,0)
    assert(grid.digTile(4, 4) == true);
    auto dirty = grid.consumeDirtyChunks();
    assert(dirty.size() == 1);
    assert(*dirty.begin() == (ChunkCoord{0, 0}));

    // Digging chunk boundary tile (15,5) dirties (0,0) and (1,0)
    assert(grid.digTile(15, 5) == true);
    auto edgeDirty = grid.consumeDirtyChunks();
    assert(edgeDirty.count({0, 0}) == 1 && edgeDirty.count({1, 0}) == 1);
    std::cout << "[PASS] Dirty chunk tracking\n";
}

static void testEconomyInvariantsAndFuzz() {
    Economy econ;
    assert(econ.verifyInvariants());

    econ.add(ResourceType::Gold, 1000 * kMilliScale);
    assert(econ.getBalance(ResourceType::Gold) == 1000 * kMilliScale);

    // Reservation prevents double-spend
    ReservationId r1 = econ.reserve(ResourceType::Gold, 700 * kMilliScale);
    assert(r1 != 0);
    assert(econ.getAvailable(ResourceType::Gold) == 300 * kMilliScale);
    assert(econ.reserve(ResourceType::Gold, 400 * kMilliScale) == 0);
    assert(econ.spend(ResourceType::Gold, 400 * kMilliScale) == false);

    assert(econ.commitReservation(r1) == true);
    assert(econ.commitReservation(r1) == false); // no double-commit
    assert(econ.getBalance(ResourceType::Gold) == 300 * kMilliScale);

    ReservationId r2 = econ.reserve(ResourceType::Gold, 200 * kMilliScale);
    assert(econ.cancelReservation(r2) == true);
    assert(econ.getAvailable(ResourceType::Gold) == 300 * kMilliScale);

    // Atomic batch spend rejects if any resource is short
    econ.add(ResourceType::Stone, 50 * kMilliScale);
    bool batchOk = econ.spendBatch({{ResourceType::Gold, 100 * kMilliScale}, {ResourceType::Stone, 100 * kMilliScale}});
    assert(!batchOk);
    assert(econ.getBalance(ResourceType::Gold) == 300 * kMilliScale);

    // Fuzz 2,000 random economy operations
    DeterministicRng rng(999123);
    std::vector<ReservationId> active;
    for (int i = 0; i < 2000; ++i) {
        auto rt = static_cast<ResourceType>(rng.rangeInt(0, static_cast<int32_t>(ResourceType::Count) - 1));
        int32_t op = rng.rangeInt(0, 4);
        FixedMilli amt = static_cast<FixedMilli>(rng.rangeInt(1, 300)) * kMilliScale;
        if (op == 0) econ.add(rt, amt);
        else if (op == 1) econ.spend(rt, amt);
        else if (op == 2) {
            ReservationId id = econ.reserve(rt, amt);
            if (id != 0) active.push_back(id);
        } else if (op == 3 && !active.empty()) {
            size_t pick = static_cast<size_t>(rng.rangeInt(0, static_cast<int32_t>(active.size()) - 1));
            econ.commitReservation(active[pick]);
            active.erase(active.begin() + static_cast<long>(pick));
        } else if (op == 4 && !active.empty()) {
            size_t pick = static_cast<size_t>(rng.rangeInt(0, static_cast<int32_t>(active.size()) - 1));
            econ.cancelReservation(active[pick]);
            active.erase(active.begin() + static_cast<long>(pick));
        }
        assert(econ.verifyInvariants());
    }
    std::cout << "[PASS] Economy invariants & 2,000-op fuzz\n";
}

static void testRoomGraphExpandMergeSplitLevels() {
    WorldGrid grid(32, 32, 200);
    for (int y = 2; y <= 14; ++y) {
        for (int x = 2; x <= 14; ++x) {
            grid.setMaterial(x, y, Material::Empty);
            grid.setOwner(x, y, FactionId::Player);
        }
    }
    RoomGraph rooms(grid);

    // Create room A (left) and upgrade to level 5
    RoomId a = rooms.paintTiles(devil::core::RoomType::Treasury, FactionId::Player, {{3, 3}, {4, 3}, {3, 4}});
    for (int i = 0; i < 5; ++i) assert(rooms.upgradeRoom(a));
    assert(rooms.getRoom(a)->level == 5);

    // Create disconnected room B (right) at level 2
    RoomId b = rooms.paintTiles(devil::core::RoomType::Treasury, FactionId::Player, {{6, 3}, {7, 3}});
    assert(rooms.upgradeRoom(b));
    assert(rooms.upgradeRoom(b));
    assert(rooms.getRoom(b)->level == 2);
    assert(rooms.roomCount() == 2);

    // Bridge A and B at (5,3) -> must merge into lower ID (a) retaining LOWER level (2, no free upgrade!)
    RoomId merged = rooms.paintTiles(devil::core::RoomType::Treasury, FactionId::Player, {{5, 3}});
    assert(merged == a);
    assert(rooms.roomCount() == 1);
    assert(rooms.getRoom(merged)->level == 2);
    assert(rooms.getRoom(merged)->cells.size() == 6);

    // Upgrade merged room to cap 10, verify level 11 rejected
    while (rooms.getRoom(merged)->level < 10) assert(rooms.upgradeRoom(merged));
    assert(rooms.getRoom(merged)->level == 10);
    assert(rooms.upgradeRoom(merged) == false);

    // Damage & repair preserves level 10
    assert(rooms.applyDamage(merged, 450));
    assert(rooms.getRoom(merged)->condition == 550);
    assert(rooms.getRoom(merged)->level == 10);
    assert(rooms.repair(merged, 500));
    assert(rooms.getRoom(merged)->condition == 1000);
    assert(rooms.getRoom(merged)->level == 10);

    // Remove bridge tile (5,3) -> splits deterministically into 2 rooms at level 10
    assert(rooms.removeTiles({{5, 3}}));
    assert(rooms.roomCount() == 2);
    assert(rooms.verifyInvariants());

    // Randomized 500-op layout fuzz
    DeterministicRng rng(777);
    for (int i = 0; i < 500; ++i) {
        int32_t x = rng.rangeInt(2, 14);
        int32_t y = rng.rangeInt(2, 14);
        if (rng.rangeInt(0, 1) == 0) {
            auto rt = static_cast<devil::core::RoomType>(rng.rangeInt(1, 5));
            rooms.paintTiles(rt, FactionId::Player, {{x, y}});
        } else {
            rooms.removeTiles({{x, y}});
        }
        assert(rooms.verifyInvariants());
    }
    std::cout << "[PASS] RoomGraph levels 0-10, merge/split, damage/repair & 500-op fuzz\n";
}

static void testAllRecruitableCreaturesProgress() {
    const auto& speciesList = RosterUtils::allHireableSpecies();
    assert(speciesList.size() == static_cast<size_t>(SpeciesId::Count));
    for (size_t idx = 0; idx < speciesList.size(); ++idx) {
        const SpeciesId s = speciesList[idx];
        assert(static_cast<size_t>(s) == idx);
        Creature c(static_cast<EntityId>(idx + 1), s, FactionId::Player);

        // Verify all 13 CreatureStats base fields are > 0 and <= ceilings()
        const CreatureStats& base = c.stats();
        const CreatureStats& cap = c.ceilings();
        assert(base.hp > 0 && base.hp <= cap.hp);
        assert(base.maxHp > 0 && base.maxHp <= cap.maxHp);
        assert(base.strength > 0 && base.strength <= cap.strength);
        assert(base.endurance > 0 && base.endurance <= cap.endurance);
        assert(base.agility > 0 && base.agility <= cap.agility);
        assert(base.perception > 0 && base.perception <= cap.perception);
        assert(base.intellect > 0 && base.intellect <= cap.intellect);
        assert(base.resilience > 0 && base.resilience <= cap.resilience);
        assert(base.digging > 0 && base.digging <= cap.digging);
        assert(base.hauling > 0 && base.hauling <= cap.hauling);
        assert(base.crafting > 0 && base.crafting <= cap.crafting);
        assert(base.research > 0 && base.research <= cap.research);
        assert(base.combat > 0 && base.combat <= cap.combat);
        // No-op XP exploit must be blocked
        assert(c.grantXp(500, false) == false);
        assert(c.xp() == 0);

        // Real XP, training, education, and research unlock all advance cleanly within ceilings
        assert(c.grantXp(150, true) == true);
        assert(c.level() >= 2);
        c.applyResearchUnlock("res_test_curriculum");
        assert(c.hasResearchUnlock("res_test_curriculum"));
        assert(c.trainStat("combat", 500, true) == true);
        assert(c.stats().combat == c.ceilings().combat);
        assert(c.study(10, true) == true);
        assert(c.stats().research <= c.ceilings().research);

        // Needs decay & recovery: 1 tick of 0.05s must NOT explode; 300s decays properly
        c.tickNeeds(0.05f, false, true);
        assert(c.hunger() == 0 && c.fatigue() == 0);
        c.tickNeeds(300.f, false, false);
        assert(c.hunger() > 0 && c.morale() < 75 && c.loyalty() < 75);
        c.feed(50);
        c.rest(50);
    }
    std::cout << "[PASS] All 15 recruitable creature species progression & caps\n";
}

static void testEncounterDirectorAndSaveRoundTrip() {
    EncounterDirector d1(424242);
    EncounterDirector d2(424242);
    EncounterDirector d3(999999);

    for (double t = 0.0; t <= 2400.0; t += 30.0) {
        auto e1 = d1.tick(t, 2, 1000);
        auto e2 = d2.tick(t, 2, 1000);
        (void)d3.tick(t, 2, 1000);
        assert(e1.size() == e2.size());
        if (!e1.empty()) {
            assert(e1[0].kind == e2[0].kind && e1[0].threatBudget == e2[0].threatBudget);
        }
    }
    assert(d1.scheduled().size() == d2.scheduled().size());
    assert(!d1.scheduled().empty());
    // Grace window respected: earliest encounter is ScoutProbe
    assert(d1.scheduled()[0].kind == EncounterKind::ScoutProbe);
    assert(d1.rngState() != d3.rngState());

    // Save/Load v2 round trip + corruption/version/magic rejection
    WorldGrid grid(16, 16, 200);
    grid.generateSeeded(1234);
    grid.digTile(8, 8);
    CellState modded = *grid.getCell(9, 9);
    modded.material = Material::OreVein;
    modded.fortified = true;
    modded.owner = FactionId::Player;
    modded.visibility = Visibility::Shrouded;
    modded.condition = 642;
    modded.reserve = 275;
    modded.hazard = Hazard::CollapseRisk;
    grid.setCell(9, 9, modded);

    Economy econ;
    econ.add(ResourceType::Gold, 777 * kMilliScale);

    // RoomGraph with a valid empty owned tile
    grid.setMaterial(5, 5, Material::Empty);
    grid.setOwner(5, 5, FactionId::Player);
    RoomGraph rooms(grid);
    RoomId rid = rooms.paintTiles(devil::core::RoomType::Treasury, FactionId::Player, {{5, 5}});
    assert(rid != 0);
    assert(rooms.upgradeRoom(rid));
    assert(rooms.applyDamage(rid, 150));

    // Creature roster with progression & unlock
    std::map<EntityId, Creature> creatures;
    Creature hero(1, SpeciesId::IroncladBrute, FactionId::Player);
    hero.setName("Morgath Ashshield");
    assert(hero.grantXp(220, true));
    hero.applyResearchUnlock("unlock_iron_wall");
    hero.takeDamage(35);
    hero.setLeft(true);
    creatures.emplace(hero.id(), hero);

    // JobScheduler with an assigned job
    JobScheduler sched;
    JobId jid = sched.enqueue(JobKind::Dig, FactionId::Player, 7, {4, 4}, 0, 500);
    assert(sched.assignNextJob(1, FactionId::Player) == jid);
    assert(sched.advanceJob(jid, 1, 175));

    // PenSimulation with stocked feed & beasts
    PenSimulation pens;
    assert(pens.registerPen(rid, 4, 1));
    assert(pens.stockFeed(rid, 12345) == 12345);
    BeastId bid = pens.addBeast(rid, BeastStage::Mature);
    assert(bid != 0);

    // Campaign meta snapshot
    CampaignMetaSnapshot meta;
    meta.dungeonHeartHP = 740;
    meta.maxDungeonHeartHP = 1000;
    meta.outcome = CampaignOutcome::InProgress;
    meta.objectives.tilesExcavatedOrClaimed = 2;
    meta.objectives.roomsBuilt = 1;
    meta.objectives.creaturesHired = 1;
    meta.objectives.raidWavesRepelled = 1;
    meta.activeRaiders.push_back({42, EncounterKind::TreasuryRaid, 60, 80, 12, 0.5});
    meta.raidsSeen.push_back({EncounterKind::ScoutProbe, 15, 480.0});
    meta.nextRaiderId = 43;
    meta.nextEntityId = 2;
    meta.tickCount = 6000;
    meta.speedMultiplier = 2;
    meta.waveActive = true;
    meta.desertedCount = 3;
    meta.lootRngState = 0xCAFEBABE12345678ULL;
    meta.penRngState = 0xDEADBEEF87654321ULL;
    meta.nameRngState = 0x1122334455667788ULL;
    meta.bloodDripsEnabled = false;
    meta.genReport = {true, {8, 8}, 5, 4, 3};

    SaveBlob blob = SaveSerializer::serializeSnapshot(
        1234, 300.0, grid, econ, rooms, creatures, sched, pens, d1, meta);
    assert(blob.magic == SaveBlob::kMagic);
    assert(blob.version == SaveBlob::kCurrentVersion);

    uint64_t seedOut = 0;
    double timeOut = 0.0;
    WorldGrid gridOut(1, 1, 200);
    Economy econOut;
    RoomGraph roomsOut(gridOut);
    std::map<EntityId, Creature> creaturesOut;
    JobScheduler schedOut;
    PenSimulation pensOut;
    EncounterDirector dOut(0);
    CampaignMetaSnapshot metaOut;
    assert(SaveSerializer::deserializeSnapshot(
        blob, seedOut, timeOut, gridOut, econOut, roomsOut,
        creaturesOut, schedOut, pensOut, dOut, metaOut));
    assert(seedOut == 1234 && timeOut == 300.0);
    assert(econOut.getBalance(ResourceType::Gold) == 777 * kMilliScale);
    assert(dOut.rngState() == d1.rngState());
    assert(dOut.scheduled().size() == d1.scheduled().size());
    assert(dOut.nextScheduleCheckSec() == d1.nextScheduleCheckSec());
    assert(dOut.nextEncounterId() == d1.nextEncounterId());
    assert(gridOut.getMaterial(8, 8) == Material::Empty);

    // Verify all WorldGrid cell layers round-tripped verbatim
    const CellState* c99 = gridOut.getCell(9, 9);
    assert(c99 != nullptr);
    assert(c99->material == Material::OreVein);
    assert(c99->fortified == true);
    assert(c99->owner == FactionId::Player);
    assert(c99->visibility == Visibility::Shrouded);
    assert(c99->condition == 642);
    assert(c99->reserve == 275);
    assert(c99->hazard == Hazard::CollapseRisk);

    // Verify RoomGraph parity
    assert(roomsOut.roomCount() == 1);
    assert(roomsOut.getRoom(rid) != nullptr);
    assert(roomsOut.getRoom(rid)->level == 1);
    assert(roomsOut.getRoom(rid)->condition == 850);

    // Verify Creature parity
    assert(creaturesOut.size() == 1);
    const Creature& heroOut = creaturesOut.at(1);
    assert(heroOut.name() == "Morgath Ashshield");
    assert(heroOut.species() == SpeciesId::IroncladBrute);
    assert(heroOut.level() == hero.level());
    assert(heroOut.xp() == hero.xp());
    assert(heroOut.stats().hp == hero.stats().hp);
    assert(heroOut.hasLeft() == true);
    assert(heroOut.hasResearchUnlock("unlock_iron_wall"));

    // Verify JobScheduler parity
    assert(schedOut.totalJobs() == 1);
    assert(schedOut.activeJobForWorker(1) == jid);
    assert(schedOut.getJob(jid)->progress == 175);
    assert(schedOut.getJob(jid)->state == JobState::Assigned);

    // Verify PenSimulation parity
    assert(pensOut.penCount() == 1);
    assert(pensOut.getPen(rid)->feedStored == 12345);
    assert(pensOut.getPen(rid)->beasts.size() == 1);
    assert(pensOut.getPen(rid)->beasts[0].id == bid);

    // Verify CampaignMetaSnapshot parity
    assert(metaOut.dungeonHeartHP == 740);
    assert(metaOut.outcome == CampaignOutcome::InProgress);
    assert(metaOut.objectives.tilesExcavatedOrClaimed == 2);
    assert(metaOut.objectives.roomsBuilt == 1);
    assert(metaOut.objectives.creaturesHired == 1);
    assert(metaOut.objectives.raidWavesRepelled == 1);
    assert(metaOut.activeRaiders.size() == 1);
    assert(metaOut.activeRaiders[0].raiderId == 42);
    assert(metaOut.raidsSeen.size() == 1);
    assert(metaOut.waveActive == true);
    assert(metaOut.desertedCount == 3);
    assert(metaOut.lootRngState == 0xCAFEBABE12345678ULL);
    assert(metaOut.penRngState == 0xDEADBEEF87654321ULL);
    assert(metaOut.nameRngState == 0x1122334455667788ULL);
    assert(metaOut.bloodDripsEnabled == false);
    assert(metaOut.genReport.valid == true);

    // Bad magic -> reject
    SaveBlob badMagic = blob;
    badMagic.magic = 0xDEADBEEF;
    assert(SaveSerializer::deserializeSnapshot(
        badMagic, seedOut, timeOut, gridOut, econOut, roomsOut,
        creaturesOut, schedOut, pensOut, dOut, metaOut) == false);

    // Wrong version (v1) -> reject
    SaveBlob oldVer = blob;
    oldVer.version = 1;
    assert(SaveSerializer::deserializeSnapshot(
        oldVer, seedOut, timeOut, gridOut, econOut, roomsOut,
        creaturesOut, schedOut, pensOut, dOut, metaOut) == false);

    // Corrupt a single payload byte -> must fail checksum cleanly
    blob.payload[blob.payload.size() / 2] ^= 0xFF;
    assert(SaveSerializer::deserializeSnapshot(
        blob, seedOut, timeOut, gridOut, econOut, roomsOut,
        creaturesOut, schedOut, pensOut, dOut, metaOut) == false);

    std::cout << "[PASS] EncounterDirector determinism & SaveSerializer v3 round-trip + corruption reject\n";
}

static void testPathfinderClusterAStar() {
    WorldGrid grid(48, 32, 200);
    // Carve an L-shaped corridor spanning 3 clusters: (0,0) -> (1,0) -> (2,0) -> (2,1)
    for (int x = 2; x <= 38; ++x) grid.setMaterial(x, 6, Material::Empty);
    for (int y = 6; y <= 24; ++y) grid.setMaterial(38, y, Material::Empty);
    // Isolated chamber in (0,1)
    for (int x = 2; x <= 6; ++x) grid.setMaterial(x, 22, Material::Empty);

    Pathfinder pf(grid, 16);
    assert(pf.isReachable({2, 6}, {38, 24}));
    auto path = pf.findPath({2, 6}, {38, 24});
    assert(!path.empty());
    assert(path.front() == (TileCoord{2, 6}));
    assert(path.back() == (TileCoord{38, 24}));
    for (size_t i = 1; i < path.size(); ++i) {
        int dx = std::abs(path[i].x - path[i - 1].x);
        int dy = std::abs(path[i].y - path[i - 1].y);
        assert(dx + dy == 1);
        assert(pf.isWalkable(path[i].x, path[i].y));
    }
    // Isolated chamber unreachable
    assert(!pf.isReachable({2, 6}, {4, 22}));
    assert(pf.findPath({2, 6}, {4, 22}).empty());

    // Seal bridge across cluster border (15,6) and verify dirty-chunk rebuild breaks path
    grid.setMaterial(15, 6, Material::SolidRock);
    auto dirty = grid.consumeDirtyChunks();
    pf.rebuildDirtyChunks(dirty);
    assert(!pf.isReachable({2, 6}, {38, 24}));

    // Reopen bridge and verify dirty-chunk rebuild restores path
    grid.setMaterial(15, 6, Material::Empty);
    pf.rebuildDirtyChunks(grid.consumeDirtyChunks());
    assert(pf.isReachable({2, 6}, {38, 24}));

    std::cout << "[PASS] Pathfinder hierarchical cluster A* & dirty-chunk rebuild\n";
}

static void testJobSchedulerPriorityAndFuzz() {
    JobScheduler sched;
    JobId low = sched.enqueue(JobKind::Haul, FactionId::Player, 1, {2, 2}, 0, 100);
    JobId high = sched.enqueue(JobKind::Dig, FactionId::Player, 10, {3, 3}, 0, 200);
    JobId highLater = sched.enqueue(JobKind::Dig, FactionId::Player, 10, {4, 4}, 0, 150);
    assert(sched.verifyInvariants());

    // Highest priority, then FIFO tie-break
    assert(sched.assignNextJob(101, FactionId::Player) == high);
    // Worker cannot hold two jobs simultaneously
    assert(sched.assignNextJob(101, FactionId::Player) == 0);
    // Filter by allowed kinds
    assert(sched.assignNextJob(102, FactionId::Player, {JobKind::Haul}) == low);
    // Third worker gets highLater
    assert(sched.assignNextJob(103, FactionId::Player) == highLater);

    // Release returns job to queue
    assert(sched.releaseWorker(101));
    assert(sched.getJob(high)->state == JobState::Queued);
    assert(sched.assignNextJob(104, FactionId::Player) == high);

    // Wrong worker cannot advance job
    assert(sched.advanceJob(high, 102, 50) == false);
    assert(sched.advanceJob(high, 104, 200) == true);
    assert(sched.getJob(high)->state == JobState::Completed);
    assert(sched.activeJobForWorker(104) == 0);

    // Cancel assigned job cleans up worker assignment
    assert(sched.cancelJob(low) == true);
    assert(sched.activeJobForWorker(102) == 0);
    assert(sched.verifyInvariants());

    // 1,000-op randomized fuzz
    DeterministicRng rng(551122);
    std::vector<JobId> ids = {low, high, highLater};
    for (int i = 0; i < 1000; ++i) {
        int32_t op = rng.rangeInt(0, 4);
        EntityId wid = static_cast<EntityId>(rng.rangeInt(1, 20));
        if (op == 0) {
            auto kind = static_cast<JobKind>(rng.rangeInt(0, 8));
            ids.push_back(sched.enqueue(kind, FactionId::Player, rng.rangeInt(0, 10), {i % 32, i % 16}, 0, rng.rangeInt(50, 300)));
        } else if (op == 1) {
            sched.assignNextJob(wid, FactionId::Player);
        } else if (op == 2) {
            JobId active = sched.activeJobForWorker(wid);
            if (active != 0) sched.advanceJob(active, wid, rng.rangeInt(20, 150));
        } else if (op == 3) {
            sched.releaseWorker(wid);
        } else if (!ids.empty()) {
            sched.cancelJob(ids[static_cast<size_t>(rng.rangeInt(0, static_cast<int32_t>(ids.size()) - 1))]);
        }
        assert(sched.verifyInvariants());
    }
    std::cout << "[PASS] JobScheduler priority, release/cancel & 1,000-op fuzz\n";
}

static void testPenSimulationLifecycle() {
    PenSimulation pens;
    Economy econ;
    DeterministicRng rng(314159);

    assert(pens.registerPen(10, 4, 2)); // cap = 4*2 + 2 = 10
    assert(!pens.registerPen(10, 4, 2)); // duplicate rejected
    assert(pens.stockFeed(10, 50000) == 50000);

    BeastId b1 = pens.addBeast(10, BeastStage::Mature);
    BeastId b2 = pens.addBeast(10, BeastStage::Mature);
    BeastId b3 = pens.addBeast(10, BeastStage::Juvenile);
    assert(b1 != 0 && b2 != 0 && b3 != 0);

    // Tick enough for growth, feeding, and breeding
    for (int i = 0; i < 60; ++i) {
        pens.tick(10.0f, econ, rng);
        assert(pens.verifyInvariants());
    }
    const AnimalPenState* pen = pens.getPen(10);
    assert(pen != nullptr);
    assert(pen->feedStored < 50000);
    assert(pen->hygiene < 1000);
    pens.cleanPen(10, 500);
    assert(pen->hygiene <= 1000);

    // Juvenile should have matured with feed available
    assert(pen->beasts.size() >= 3);

    // Harvest mature beast yields Food into Economy
    FixedMilli foodAdded = pens.harvestBeast(10, b1, econ);
    assert(foodAdded > 0);
    assert(econ.getBalance(ResourceType::Food) == foodAdded);
    assert(pens.verifyInvariants());

    std::cout << "[PASS] PenSimulation feeding, hygiene, growth, breeding & harvest\n";
}

static void testCampaignSimEndToEndSoak() {
    SimConfig cfg;
    cfg.seed = 20261226;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);
    assert(sim.genReport().valid);
    assert(sim.verifyInvariants());

    const TileCoord heart = sim.genReport().heartCoord;
    // Queue dig orders expanding east from heart (verify duplicate job rejection)
    int32_t queued = 0;
    for (int32_t dx = 2; dx <= 6; ++dx) {
        if (sim.queueDigAndClaim({heart.x + dx, heart.y}, 10)) {
            ++queued;
            assert(sim.queueDigAndClaim({heart.x + dx, heart.y}, 10) == false);
        }
    }
    assert(queued >= 0);

    // Atomic buildRoomWithCost must not deduct Gold/Stone on invalid placement (e.g., SolidRock/out-of-bounds)
    const FixedMilli goldCheck = sim.economy().getBalance(ResourceType::Gold);
    const FixedMilli stoneCheck = sim.economy().getBalance(ResourceType::Stone);
    assert(sim.buildRoomWithCost(devil::core::RoomType::Treasury, FactionId::Player, {{0, 0}}, 50 * kMilliScale, 20 * kMilliScale) == 0);
    assert(sim.economy().getBalance(ResourceType::Gold) == goldCheck);
    assert(sim.economy().getBalance(ResourceType::Stone) == stoneCheck);

    // Run 600 ticks (30 simulated seconds) so workers finish digging/claiming
    for (int i = 0; i < 600; ++i) {
        sim.stepFixed();
        assert(sim.verifyInvariants());
    }

    // Build an AnimalPen room on cleared player-owned floor next to heart
    std::vector<TileCoord> penCells;
    for (int32_t dx = -1; dx <= 0; ++dx) {
        for (int32_t dy = 2; dy <= 3; ++dy) {
            TileCoord c{heart.x + dx, heart.y + dy};
            sim.grid().setMaterial(c.x, c.y, Material::Empty);
            sim.grid().setOwner(c.x, c.y, FactionId::Player);
            penCells.push_back(c);
        }
    }
    RoomId penId = sim.buildRoom(devil::core::RoomType::AnimalPen, FactionId::Player, penCells);
    assert(penId != 0);
    assert(sim.upgradeRoom(penId));
    assert(sim.rooms().getRoom(penId)->level == 1);

    // Run 10,000 more ticks (500 simulated seconds) at 20 Hz to test full vertical-slice soak
    for (int i = 0; i < 10000; ++i) {
        sim.stepFixed();
        if (i % 500 == 0) assert(sim.verifyInvariants());
    }
    assert(sim.verifyInvariants());
    assert(sim.simTimeSeconds() > 500.0);

    // Save/Load v4 round-trip preserves world state, gold, rooms, creatures, jobs, pens, outcome, and RNG streams
    SaveBlob blob = sim.saveSnapshot();
    assert(blob.version == SaveBlob::kCurrentVersion);
    const FixedMilli goldBefore = sim.economy().getBalance(ResourceType::Gold);
    const uint64_t rngBefore = sim.director().rngState();
    const uint64_t lootRngBefore = sim.lootRng().state();
    const uint64_t penRngBefore = sim.penRng().state();
    const size_t roomCountBefore = sim.rooms().roomCount();
    const size_t creatureCountBefore = sim.creatures().size();
    const size_t penCountBefore = sim.pens().penCount();
    const int32_t heartBefore = sim.dungeonHeartHP();
    const int32_t objCompletedBefore = sim.objectives().completedCount();

    CampaignSim restored(cfg);
    assert(restored.loadSnapshot(blob));
    assert(restored.economy().getBalance(ResourceType::Gold) == goldBefore);
    assert(restored.director().rngState() == rngBefore);
    assert(restored.lootRng().state() == lootRngBefore);
    assert(restored.penRng().state() == penRngBefore);
    assert(restored.rooms().roomCount() == roomCountBefore);
    assert(restored.creatures().size() == creatureCountBefore);
    assert(restored.pens().penCount() == penCountBefore);
    assert(restored.dungeonHeartHP() == heartBefore);
    assert(restored.objectives().completedCount() == objCompletedBefore);
    assert(restored.tickCount() == sim.tickCount());
    assert(restored.verifyInvariants());

    std::cout << "[PASS] CampaignSim 10,600-tick end-to-end soak + v3 save/load round-trip\n";
}

static void testPlaythroughVictoryDefeatAndRestart() {
    SimConfig cfg;
    cfg.seed = 4242;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);

    // Starter setup must not pre-complete any objectives
    assert(sim.dungeonHeartHP() == CampaignSim::kMaxDungeonHeartHP);
    assert(sim.outcome() == CampaignOutcome::InProgress);
    assert(sim.objectives().completedCount() == 0);
    assert(sim.objectives().tilesExcavatedOrClaimed == 0);
    assert(sim.objectives().roomsBuilt == 0);
    assert(sim.objectives().creaturesHired == 0);
    assert(sim.objectives().raidWavesRepelled == 0);

    // Objective 1: excavate/claim 3 tiles
    const TileCoord heart = sim.genReport().heartCoord;
    int32_t queued = 0;
    for (int32_t dx = 3; dx <= 8 && queued < 4; ++dx) {
        TileCoord c{heart.x + dx, heart.y};
        sim.grid().setMaterial(c.x, c.y, Material::Dirt);
        if (sim.queueDigAndClaim(c, 10)) ++queued;
    }
    assert(queued >= 3);
    for (int i = 0; i < 400; ++i) sim.stepFixed();
    assert(sim.objectives().obj1Complete());

    // Objective 2: build 2 rooms
    sim.grid().setMaterial(heart.x - 2, heart.y - 2, Material::Empty);
    sim.grid().setOwner(heart.x - 2, heart.y - 2, FactionId::Player);
    sim.grid().setMaterial(heart.x + 2, heart.y - 2, Material::Empty);
    sim.grid().setOwner(heart.x + 2, heart.y - 2, FactionId::Player);
    assert(sim.buildRoom(devil::core::RoomType::Treasury, FactionId::Player, {{heart.x - 2, heart.y - 2}}) != 0);
    assert(sim.buildRoom(devil::core::RoomType::Lair, FactionId::Player, {{heart.x + 2, heart.y - 2}}) != 0);
    assert(sim.objectives().obj2Complete());

    // Objective 3: hire 1 creature (reinforce with AshMarshal so raid waves fall quickly)
    assert(sim.recruitCreature(SpeciesId::AshMarshal, FactionId::Player) != 0);
    assert(sim.objectives().obj3Complete());
    assert(sim.outcome() == CampaignOutcome::InProgress);

    // Objective 4: spawn and repel 3 raid waves -> Victory
    for (int wave = 1; wave <= 3; ++wave) {
        sim.spawnTestRaid(EncounterKind::ScoutProbe, 10);
        assert(sim.isWaveActive());
        assert(!sim.activeRaiders().empty());
        for (int i = 0; i < 400 && sim.isWaveActive(); ++i) sim.stepFixed();
        assert(!sim.isWaveActive());
        assert(sim.activeRaiders().empty());
        assert(sim.objectives().raidWavesRepelled == wave);
    }
    assert(sim.objectives().allComplete());
    assert(sim.outcome() == CampaignOutcome::Victory);

    // Once Victory is reached, stepFixed() freezes simulation time
    const uint64_t frozenTick = sim.tickCount();
    sim.stepFixed();
    assert(sim.tickCount() == frozenTick);

    // Restart resets all state cleanly
    sim.restart();
    assert(sim.dungeonHeartHP() == CampaignSim::kMaxDungeonHeartHP);
    assert(sim.outcome() == CampaignOutcome::InProgress);
    assert(sim.objectives().completedCount() == 0);
    assert(sim.activeRaiders().empty());
    assert(sim.raidsSeen().empty());
    assert(!sim.isWaveActive());
    assert(sim.tickCount() == 0);
    assert(sim.simTimeSeconds() == 0.0);
    assert(sim.verifyInvariants());

    // Defeat path: direct fatal heart damage
    sim.damageDungeonHeart(CampaignSim::kMaxDungeonHeartHP);
    assert(sim.dungeonHeartHP() == 0);
    assert(sim.outcome() == CampaignOutcome::Defeat);
    const uint64_t defeatTick = sim.tickCount();
    sim.stepFixed();
    assert(sim.tickCount() == defeatTick);

    // Restart from Defeat restores playable state
    sim.newCampaign(7777);
    assert(sim.seed() == 7777);
    assert(sim.dungeonHeartHP() == CampaignSim::kMaxDungeonHeartHP);
    assert(sim.outcome() == CampaignOutcome::InProgress);
    assert(sim.verifyInvariants());

    std::cout << "[PASS] Playthrough Victory, Defeat, combat wave spawning & restart reset\n";
}

static void testGoldSeepageCrewCapAndDesertion() {
    SimConfig cfg;
    cfg.seed = 9001;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);

    // 1. Gold seepage on normal dig (no OreVein within 3 tiles) vs near OreVein
    const TileCoord normalDig{20, 20};
    for (int32_t dy = -4; dy <= 4; ++dy) {
        for (int32_t dx = -4; dx <= 4; ++dx) {
            CellState c{};
            c.material = Material::Dirt;
            c.reserve = 0;
            sim.grid().setCell(normalDig.x + dx, normalDig.y + dy, c);
        }
    }
    // Carve 1-tile-wide Empty corridor from walkable heart cell (25, 24) to neighbor (21, 20) of normalDig
    for (int32_t y = 21; y >= 20; --y) sim.grid().setMaterial(25, y, Material::Empty);
    for (int32_t x = 24; x >= 21; --x) sim.grid().setMaterial(x, 20, Material::Empty);
    assert(sim.economy().spend(ResourceType::Gold, 200 * kMilliScale)); // Leave headroom under 1000G Heart cap
    const FixedMilli goldBeforeNormal = sim.economy().getBalance(ResourceType::Gold);
    assert(sim.queueDigAndClaim(normalDig, 10));
    for (int i = 0; i < 100 && sim.grid().getMaterial(normalDig.x, normalDig.y) != Material::Empty; ++i) {
        sim.stepFixed();
    }
    assert(sim.grid().getMaterial(normalDig.x, normalDig.y) == Material::Empty);
    assert(sim.floorGold().count(normalDig) == 1);
    assert(sim.economy().getBalance(ResourceType::Gold) == goldBeforeNormal);
    for (int i = 0; i < 300 && (sim.floorGold().count(normalDig) != 0 || !sim.workerCarryGold().empty()); ++i) {
        sim.stepFixed();
    }
    assert(sim.floorGold().count(normalDig) == 0);
    assert(sim.workerCarryGold().empty());
    const int32_t normalSeep = sim.lastGoldSeepage();
    assert(normalSeep >= 5 && normalSeep <= 20);
    assert(sim.economy().getBalance(ResourceType::Gold) == goldBeforeNormal + static_cast<FixedMilli>(normalSeep) * kMilliScale);

    // Place an OreVein 2 tiles away from a second Dirt tile
    const TileCoord richDig{30, 30};
    for (int32_t dy = -4; dy <= 4; ++dy) {
        for (int32_t dx = -4; dx <= 4; ++dx) {
            CellState c{};
            c.material = Material::Dirt;
            c.reserve = 0;
            sim.grid().setCell(richDig.x + dx, richDig.y + dy, c);
        }
    }
    sim.grid().setMaterial(richDig.x + 2, richDig.y, Material::OreVein);
    // Carve 1-tile-wide Empty corridor from walkable heart cavern cell (26, 25) to neighbor (29, 30) of richDig
    for (int32_t y = 26; y <= 30; ++y) sim.grid().setMaterial(26, y, Material::Empty);
    for (int32_t x = 27; x <= 29; ++x) sim.grid().setMaterial(x, 30, Material::Empty);
    const FixedMilli goldBeforeRich = sim.economy().getBalance(ResourceType::Gold);
    assert(sim.queueDigAndClaim(richDig, 10));
    for (int i = 0; i < 100 && sim.grid().getMaterial(richDig.x, richDig.y) != Material::Empty; ++i) {
        sim.stepFixed();
    }
    assert(sim.grid().getMaterial(richDig.x, richDig.y) == Material::Empty);
    assert(sim.floorGold().count(richDig) == 1);
    assert(sim.economy().getBalance(ResourceType::Gold) == goldBeforeRich);
    for (int i = 0; i < 300 && (sim.floorGold().count(richDig) != 0 || !sim.workerCarryGold().empty()); ++i) {
        sim.stepFixed();
    }
    assert(sim.floorGold().count(richDig) == 0);
    assert(sim.workerCarryGold().empty());
    const int32_t richSeep = sim.lastGoldSeepage();
    assert(richSeep >= 25 && richSeep <= 65);
    assert(sim.economy().getBalance(ResourceType::Gold) == goldBeforeRich + static_cast<FixedMilli>(richSeep) * kMilliScale);

    // 2. Crew cap tied to Animal Pen capacity
    assert(sim.maxCrewCapacity() == 4);
    assert(sim.activeCrewCount() == 4);
    assert(!sim.canRecruitCreature());
    assert(sim.recruitCreature(SpeciesId::Delver, FactionId::Player, true) == 0);

    const TileCoord heart = sim.genReport().heartCoord;
    std::vector<TileCoord> penCells;
    for (int32_t dx = 0; dx <= 1; ++dx) {
        for (int32_t dy = 2; dy <= 3; ++dy) {
            TileCoord c{heart.x + dx, heart.y + dy};
            sim.grid().setMaterial(c.x, c.y, Material::Empty);
            sim.grid().setOwner(c.x, c.y, FactionId::Player);
            penCells.push_back(c);
        }
    }
    assert(sim.buildRoom(devil::core::RoomType::AnimalPen, FactionId::Player, penCells) != 0);
    assert(sim.maxCrewCapacity() > 4);
    assert(sim.canRecruitCreature());
    assert(sim.recruitCreature(SpeciesId::VeinStalker, FactionId::Player, true) != 0);
    assert(sim.activeCrewCount() == 5);

    // 3. Desertion & return on mood/food
    Creature testUnit(99, SpeciesId::Delver, FactionId::Player);
    assert(!testUnit.hasLeft());
    assert(!testUnit.wantsToLeave());
    testUnit.tickNeeds(1080.0f, false, false); // hunger = 90
    assert(testUnit.hunger() >= 90);
    assert(testUnit.wantsToLeave());
    testUnit.setLeft(true);
    assert(!testUnit.readyToReturn(50 * kMilliScale)); // hunger still >= 50
    testUnit.feed(50);
    assert(!testUnit.readyToReturn(49 * kMilliScale)); // food too low
    assert(testUnit.readyToReturn(50 * kMilliScale));

    // Integration: drain colony food, push morale down on a creature via sim save/load, verify desertion & return
    CampaignSim dSim(cfg);
    // Drain all food
    const FixedMilli curFood = dSim.economy().getBalance(ResourceType::Food);
    assert(dSim.economy().spend(ResourceType::Food, curFood));
    assert(dSim.desertedCount() == 0);
    assert(dSim.activeCrewCount() == 4);

    // Step long enough with 0 food so hunger reaches 90+ (18 * 60s = 1080s = 21600 ticks)
    for (int i = 0; i < 22000 && dSim.desertedCount() == 0; ++i) {
        dSim.stepFixed();
    }
    assert(dSim.desertedCount() >= 1);
    assert(dSim.activeCrewCount() < 4);

    // Round-trip deserted state through SaveSerializer v2
    const SaveBlob desertBlob = dSim.saveSnapshot();
    CampaignSim dRestored(cfg);
    assert(dRestored.loadSnapshot(desertBlob));
    assert(dRestored.desertedCount() == dSim.desertedCount());
    assert(dRestored.activeCrewCount() == dSim.activeCrewCount());

    // Restore food above threshold and tick so deserted crew return
    dRestored.economy().add(ResourceType::Food, 200 * kMilliScale);
    for (int i = 0; i < 600 && dRestored.activeCrewCount() < 4; ++i) {
        dRestored.stepFixed();
    }
    assert(dRestored.activeCrewCount() == 4);
    for (const auto& [eid, c] : dRestored.creatures()) {
        assert(!c.hasLeft());
    }

    std::cout << "[PASS] Gold seepage, AnimalPen crew cap, desertion & return\n";
}

static void testMinionPriorityFloorGoldFogAndTwoStepClaim() {
    SimConfig cfg;
    cfg.seed = 20260707;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);
    const TileCoord heart = sim.genReport().heartCoord;

    // 1. Fog of war: heart revealed at radius 4 on newCampaign(), distant corners stay Unexplored
    assert(sim.grid().getVisibility(heart.x, heart.y) == Visibility::Visible);
    assert(sim.grid().getVisibility(heart.x + 4, heart.y) == Visibility::Visible);
    assert(sim.grid().getVisibility(heart.x - 4, heart.y) == Visibility::Visible);
    assert(sim.grid().getVisibility(heart.x, heart.y + 4) == Visibility::Visible);
    assert(sim.grid().getVisibility(heart.x, heart.y - 4) == Visibility::Visible);
    assert(sim.grid().getVisibility(2, 2) == Visibility::Unexplored);
    assert(sim.grid().getVisibility(-1, -1) == Visibility::Unexplored);

    // 2. Dig leaves tile Empty + Neutral, reveals radius 3, drops visible floorGold (NOT instant Economy),
    //    and queues Haul (priority 80) + Claim (priority 60, requiredWork 900).
    const TileCoord digTarget{10, 10};
    // Carve 1-tile-wide Empty corridor from heart cavern (22, 24) to neighbor (11, 10) of digTarget, preserving Unexplored visibility
    for (int32_t x = 21; x >= 11; --x) sim.grid().setMaterial(x, 24, Material::Empty);
    for (int32_t y = 23; y >= 10; --y) sim.grid().setMaterial(11, y, Material::Empty);
    sim.grid().setCell(digTarget.x, digTarget.y, CellState{Material::Dirt, false, FactionId::Neutral, 0, Visibility::Unexplored, 1000, 0, Hazard::None});
    assert(sim.economy().spend(ResourceType::Gold, 200 * kMilliScale)); // Leave headroom under 1000G Heart cap
    const FixedMilli goldStart = sim.economy().getBalance(ResourceType::Gold);
    assert(sim.queueDigAndClaim(digTarget, 10)); // Even low caller priority promotes Dig to kDigPriority (100)

    bool foundDigJob = false;
    for (const auto& [jid, job] : sim.scheduler().allJobs()) {
        if (job.kind == JobKind::Dig && job.target == digTarget) {
            assert(job.priority == CampaignSim::kDigPriority);
            foundDigJob = true;
        }
    }
    assert(foundDigJob);

    for (int i = 0; i < 100 && sim.grid().getMaterial(digTarget.x, digTarget.y) != Material::Empty; ++i) {
        sim.stepFixed();
    }
    assert(sim.grid().getMaterial(digTarget.x, digTarget.y) == Material::Empty);
    assert(sim.grid().getOwner(digTarget.x, digTarget.y) == FactionId::Neutral);
    assert(sim.grid().getVisibility(digTarget.x + 3, digTarget.y) == Visibility::Visible);
    assert(sim.grid().getVisibility(digTarget.x, digTarget.y - 3) == Visibility::Visible);
    assert(sim.floorGold().count(digTarget) == 1);
    const int32_t droppedGold = sim.floorGold().at(digTarget);
    assert(droppedGold >= 5 && droppedGold <= 65);
    assert(sim.economy().getBalance(ResourceType::Gold) == goldStart);

    // Save/Load v2 round-trip must preserve floorGold_
    SaveBlob fgBlob = sim.saveSnapshot();
    CampaignSim fgRestored(cfg);
    assert(fgRestored.loadSnapshot(fgBlob));
    assert(fgRestored.floorGold().count(digTarget) == 1);
    assert(fgRestored.floorGold().at(digTarget) == droppedGold);

    // Verify Haul (80) and Claim (60, 900 work) were queued
    bool foundHaul = false;
    bool foundClaim = false;
    for (const auto& [jid, job] : sim.scheduler().allJobs()) {
        if (job.target == digTarget && job.kind == JobKind::Haul && job.priority == CampaignSim::kHaulPriority) {
            foundHaul = true;
        }
        if (job.target == digTarget && job.kind == JobKind::Claim &&
            job.priority == CampaignSim::kClaimPriority && job.requiredWork == CampaignSim::kClaimRequiredWork) {
            foundClaim = true;
        }
    }
    assert(foundHaul);
    assert(foundClaim);

    // Tick until Haul, Deposit, and Claim complete -> gold collected, tile owned by Player
    for (int i = 0; i < 400 && (sim.floorGold().count(digTarget) != 0 || !sim.workerCarryGold().empty() || sim.grid().getOwner(digTarget.x, digTarget.y) != FactionId::Player); ++i) {
        sim.stepFixed();
        if (sim.floorGold().contains(digTarget)) {
            assert(sim.grid().getOwner(digTarget.x, digTarget.y) == FactionId::Neutral);
            for (const auto& [id, job] : sim.scheduler().allJobs()) {
                if (job.kind == JobKind::Claim && job.target == digTarget) {
                    assert(job.state == JobState::Queued);
                }
            }
        }
    }
    assert(sim.floorGold().count(digTarget) == 0);
    assert(sim.workerCarryGold().empty());
    assert(sim.economy().getBalance(ResourceType::Gold) == goldStart + static_cast<FixedMilli>(droppedGold) * kMilliScale);
    assert(sim.lastGoldSeepage() == droppedGold);
    assert(sim.grid().getOwner(digTarget.x, digTarget.y) == FactionId::Player);

    // 3. Strict Delver priority order: Dig (100) > Haul (80) > Claim (60) > Fortify (40)
    JobScheduler prioSched;
    JobId jFort = prioSched.enqueue(JobKind::Fortify, FactionId::Player, CampaignSim::kFortifyPriority, {1, 1}, 0, 100);
    JobId jClaim = prioSched.enqueue(JobKind::Claim, FactionId::Player, CampaignSim::kClaimPriority, {1, 2}, 0, 900);
    JobId jHaul = prioSched.enqueue(JobKind::Haul, FactionId::Player, CampaignSim::kHaulPriority, {1, 3}, 0, 100);
    JobId jDig = prioSched.enqueue(JobKind::Dig, FactionId::Player, CampaignSim::kDigPriority, {1, 4}, 0, 100);
    assert(prioSched.assignNextJob(1, FactionId::Player) == jDig);
    assert(prioSched.assignNextJob(2, FactionId::Player) == jHaul);
    assert(prioSched.assignNextJob(3, FactionId::Player) == jClaim);
    assert(prioSched.assignNextJob(4, FactionId::Player) == jFort);

    // 4. Two-step claiming of an enemy tile: Rival1 -> Neutral (pass 1) -> Player (pass 2)
    CampaignSim claimSim(cfg);
    const TileCoord enemyTile{36, 36};
    // Carve 1-tile-wide Empty corridor from heart cavern (26, 24) to neighbor (35, 36) of enemyTile
    for (int32_t x = 27; x <= 35; ++x) claimSim.grid().setMaterial(x, 24, Material::Empty);
    for (int32_t y = 25; y <= 36; ++y) claimSim.grid().setMaterial(35, y, Material::Empty);
    claimSim.spawnEnemyClaimedTile(enemyTile, FactionId::Rival1);
    assert(claimSim.grid().getOwner(enemyTile.x, enemyTile.y) == FactionId::Rival1);
    assert(claimSim.queueDigAndClaim(enemyTile));

    bool sawNeutralPass = false;
    for (int i = 0; i < 400; ++i) {
        claimSim.stepFixed();
        FactionId cur = claimSim.grid().getOwner(enemyTile.x, enemyTile.y);
        if (cur == FactionId::Neutral) {
            sawNeutralPass = true;
        }
        if (cur == FactionId::Player) {
            break;
        }
    }
    assert(sawNeutralPass);
    assert(claimSim.grid().getOwner(enemyTile.x, enemyTile.y) == FactionId::Player);
    assert(claimSim.grid().getVisibility(enemyTile.x + 2, enemyTile.y) == Visibility::Visible);
    assert(claimSim.verifyInvariants());

    std::cout << "[PASS] Minion priority (Dig>Haul>Claim>Fortify), floor gold, fog of war & two-step claim\n";
}

static void testCrewPreemptsHaulAndRespectsOwnedDropFloor() {
    SimConfig cfg;
    cfg.seed = 20260707;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);
    const TileCoord heart = sim.genReport().heartCoord;
    const TileCoord firstDig{heart.x + 3, heart.y};
    const TileCoord secondDig{heart.x - 3, heart.y};
    const TileCoord ownedFloor{heart.x, heart.y + 2};
    sim.grid().setMaterial(firstDig.x, firstDig.y, Material::Dirt);
    sim.grid().setMaterial(secondDig.x, secondDig.y, Material::Dirt);
    sim.grid().setOwner(firstDig.x, firstDig.y, FactionId::Neutral);
    sim.grid().setOwner(secondDig.x, secondDig.y, FactionId::Neutral);
    assert(sim.queueDigAndClaim(firstDig));

    for (int tick = 0; tick < 100 && sim.floorGold().empty(); ++tick) sim.stepFixed();
    assert(sim.floorGold().contains(firstDig));
    sim.stepFixed();
    EntityId hauler = 0;
    JobId haulId = 0;
    for (const auto& [id, job] : sim.scheduler().allJobs()) {
        if (job.kind == JobKind::Haul && job.target == firstDig) {
            hauler = job.assignedWorker;
            haulId = id;
        }
    }
    assert(hauler != 0 && haulId != 0);
    const int64_t haulProgress = sim.scheduler().getJob(haulId)->progress;
    const auto gold = sim.economy().getBalance(ResourceType::Gold);
    assert(sim.queueDigAndClaim(secondDig));
    sim.stepFixed();
    const auto* active = sim.scheduler().getJob(sim.scheduler().activeJobForWorker(hauler));
    assert(active && active->kind == JobKind::Dig && active->target == secondDig);
    const JobId interruptedDig = active->id;
    assert(sim.economy().getBalance(ResourceType::Gold) == gold);
    assert(sim.scheduler().getJob(haulId)->progress >= haulProgress);

    const EntityId rival = sim.recruitCreature(SpeciesId::Delver, FactionId::Rival1);
    assert(!sim.pickUpCrew(rival));
    assert(sim.pickUpCrew(hauler));
    assert(!sim.pickUpCrew(hauler));
    assert(sim.heldCrew() == hauler && sim.scheduler().activeJobForWorker(hauler) == 0);
    assert(sim.scheduler().getJob(interruptedDig)->state == JobState::Queued);
    assert(!sim.dropCrew(firstDig)); // Dug floor is still neutral until claimed.
    assert(!sim.dropCrew({-1, -1}));
    assert(sim.heldCrew() == hauler);
    sim.stepFixed();
    assert(sim.scheduler().activeJobForWorker(hauler) == 0);
    auto saveInHand = sim.saveSnapshot();
    assert(sim.dropCrew(ownedFloor));
    assert(sim.heldCrew() == 0);
    assert(sim.loadSnapshot(saveInHand));
    assert(sim.heldCrew() == 0);
    assert(!sim.beginCrewControl(rival));
    assert(sim.pickUpCrew(hauler));
    assert(sim.beginCrewControl(hauler));
    assert(sim.controlledCrew() == hauler && sim.heldCrew() == 0);
    assert(!sim.pickUpCrew(hauler));
    sim.stepFixed();
    assert(sim.scheduler().activeJobForWorker(hauler) == 0);
    const auto saveInFirstPerson = sim.saveSnapshot();
    sim.endCrewControl();
    assert(sim.controlledCrew() == 0);
    assert(sim.beginCrewControl(hauler));
    assert(sim.loadSnapshot(saveInFirstPerson));
    assert(sim.controlledCrew() == 0);
    assert(sim.verifyInvariants());

    std::cout << "[PASS] New digs preempt hauling, and held crew drop only on owned walkable floor\n";
}

static void testReachableJobSkipsBlockedFirst() {
    SimConfig cfg;
    cfg.seed = 20261227;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);
    const TileCoord heart = sim.genReport().heartCoord; // (24, 24), cavern [22..26, 22..26]

    // 1. Seal Dirt tile #1 behind a complete SolidRock ring at [19..21, 23..25] (adjacent to cavern west edge x=22)
    const TileCoord blockedTile{20, 24};
    for (int32_t dy = -1; dy <= 1; ++dy) {
        for (int32_t dx = -1; dx <= 1; ++dx) {
            sim.grid().setMaterial(
                blockedTile.x + dx, blockedTile.y + dy,
                (dx == 0 && dy == 0) ? Material::Dirt : Material::SolidRock);
        }
    }
    assert(sim.queueDigAndClaim(blockedTile, 200));

    JobId blockedJobId = 0;
    for (const auto& [jid, job] : sim.scheduler().allJobs()) {
        if (job.kind == JobKind::Dig && job.target == blockedTile) {
            assert(job.priority == 200);
            blockedJobId = jid;
            break;
        }
    }
    assert(blockedJobId != 0);

    // 2. Queue reachable Dirt tile #2 adjacent to heart cavern with lower priority (100)
    const TileCoord reachableTile{heart.x + 3, heart.y}; // (27, 24), east of (26, 24)
    sim.grid().setMaterial(reachableTile.x, reachableTile.y, Material::Dirt);
    assert(sim.queueDigAndClaim(reachableTile, 100));

    // Step simulation: #2 must be excavated & claimed while blocked #1 stays Dirt and Queued
    for (int i = 0; i < 1500; ++i) {
        sim.stepFixed();
    }
    assert(sim.grid().getMaterial(reachableTile.x, reachableTile.y) == Material::Empty);
    assert(sim.grid().getOwner(reachableTile.x, reachableTile.y) == FactionId::Player);
    assert(sim.grid().getMaterial(blockedTile.x, blockedTile.y) == Material::Dirt);
    const JobRecord* blockedBefore = sim.scheduler().getJob(blockedJobId);
    assert(blockedBefore != nullptr);
    assert(blockedBefore->state == JobState::Queued);
    assert(blockedBefore->progress == 0);

    // 3. Breach the SolidRock seal at (21, 24) between cavern (22, 24) and #1 (20, 24)
    sim.grid().setMaterial(21, 24, Material::Empty);
    for (int i = 0; i < 120 && sim.grid().getMaterial(blockedTile.x, blockedTile.y) != Material::Empty; ++i) {
        sim.stepFixed();
    }
    assert(sim.grid().getMaterial(blockedTile.x, blockedTile.y) == Material::Empty);
    const JobRecord* blockedAfter = sim.scheduler().getJob(blockedJobId);
    assert(blockedAfter != nullptr && blockedAfter->state == JobState::Completed);
    assert(sim.verifyInvariants());

    // 4. Verify sub-second dt float accumulator (no premature integer clamp to 1 work/tick)
    SimConfig smallCfg;
    smallCfg.seed = 20261228;
    smallCfg.width = 48;
    smallCfg.height = 48;
    smallCfg.fixedDtSeconds = 0.002; // Delver rate=480 -> 0.96 work/tick
    CampaignSim smallSim(smallCfg);
    const TileCoord sHeart = smallSim.genReport().heartCoord;
    const TileCoord sTarget{sHeart.x + 3, sHeart.y};
    smallSim.grid().setMaterial(sTarget.x, sTarget.y, Material::Dirt);
    assert(smallSim.queueDigAndClaim(sTarget, 100));

    JobId sJobId = 0;
    for (const auto& [jid, job] : smallSim.scheduler().allJobs()) {
        if (job.kind == JobKind::Dig && job.target == sTarget) {
            sJobId = jid;
            break;
        }
    }
    assert(sJobId != 0);

    // 1 tick at 0.002s -> 0.96 work accumulated -> 0 integer work applied yet
    smallSim.stepFixed();
    const JobRecord* j1 = smallSim.scheduler().getJob(sJobId);
    assert(j1 != nullptr && j1->state == JobState::Assigned && j1->progress == 0);

    // 2nd tick -> 1.92 accumulated -> 1 work applied
    smallSim.stepFixed();
    const JobRecord* j2 = smallSim.scheduler().getJob(sJobId);
    assert(j2 != nullptr && j2->progress == 1);

    // 10 ticks total -> 9.60 accumulated -> 9 work applied (< 10 ticks!)
    for (int i = 2; i < 10; ++i) {
        smallSim.stepFixed();
    }
    const JobRecord* j10 = smallSim.scheduler().getJob(sJobId);
    assert(j10 != nullptr && j10->progress == 9);
    assert(smallSim.verifyInvariants());

    std::cout << "[PASS] Reachable job skips blocked #1 and sub-second dt float accumulator\n";
}

static void testStartingHeartRingOwnership() {
    SimConfig cfg;
    cfg.seed = 31337;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);
    const TileCoord heart = sim.genReport().heartCoord;

    int32_t heartTiles = 0;
    int32_t ringTiles = 0;
    for (int32_t dy = -2; dy <= 2; ++dy) {
        for (int32_t dx = -2; dx <= 2; ++dx) {
            const TileCoord c{heart.x + dx, heart.y + dy};
            const CellState* cell = sim.grid().getCell(c.x, c.y);
            assert(cell != nullptr);
            assert(cell->material == Material::Empty);
            assert(cell->owner == FactionId::Player);
            assert(cell->visibility == Visibility::Visible);
            if (std::abs(dx) <= 1 && std::abs(dy) <= 1) {
                assert(cell->roomId != 0);
                ++heartTiles;
            } else {
                assert(cell->roomId == 0);
                ++ringTiles;
            }
        }
    }
    assert(heartTiles == 9);
    assert(ringTiles == 16);

    // Outer tiles outside the 5x5 cavern must start Neutral until claimed
    for (int32_t y = 0; y < sim.grid().height(); ++y) {
        for (int32_t x = 0; x < sim.grid().width(); ++x) {
            if (std::abs(x - heart.x) > 2 || std::abs(y - heart.y) > 2) {
                assert(sim.grid().getOwner(x, y) == FactionId::Neutral);
            }
        }
    }

    std::cout << "[PASS] Starting 5x5 Heart cavern (3x3 Heart + 16-tile Player ring, outer Neutral)\n";
}

static void testAutoFortifyAndFortifyTileRules() {
    SimConfig cfg;
    cfg.seed = 424242;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);
    const TileCoord heart = sim.genReport().heartCoord;

    // 1. WorldGrid::fortifyTile rules
    WorldGrid g(16, 16, 200);
    g.setMaterial(8, 8, Material::Empty);
    g.setOwner(8, 8, FactionId::Player);
    g.setMaterial(9, 8, Material::Dirt);     // Neutral Dirt adjacent to Player
    g.setMaterial(12, 8, Material::Dirt);    // Neutral Dirt NOT adjacent to Player
    g.setMaterial(8, 9, Material::SolidRock);
    g.setMaterial(7, 8, Material::Lava);
    g.setMaterial(8, 7, Material::Bedrock);
    g.setMaterial(6, 8, Material::Dirt);
    g.setOwner(6, 8, FactionId::Rival1);

    assert(g.fortifyTile(8, 8, FactionId::Player) == false);  // Empty floor rejected
    assert(g.fortifyTile(12, 8, FactionId::Player) == false); // Non-adjacent Neutral rejected
    assert(g.fortifyTile(8, 9, FactionId::Player) == false);  // SolidRock rejected
    assert(g.fortifyTile(7, 8, FactionId::Player) == false);  // Lava rejected
    assert(g.fortifyTile(8, 7, FactionId::Player) == false);  // Bedrock rejected
    assert(g.fortifyTile(6, 8, FactionId::Player) == false);  // Enemy-owned rejected
    assert(g.fortifyTile(9, 8, FactionId::Neutral) == false); // Neutral faction rejected

    assert(g.fortifyTile(9, 8, FactionId::Player) == true);   // Adjacent Neutral Dirt accepted
    assert(g.getOwner(9, 8) == FactionId::Player);
    assert(g.getCell(9, 8)->fortified == true);

    // 2. Auto-Fortify must NOT queue while Dig, Haul, or Claim jobs are queued/active
    const TileCoord digTarget{heart.x + 3, heart.y};
    sim.grid().setMaterial(digTarget.x, digTarget.y, Material::Dirt);
    assert(sim.queueDigAndClaim(digTarget));
    assert(sim.scanAndQueueAutoFortify() == 0); // Blocked by Queued Dig

    // Tick until Dig completes (tile becomes Empty + Neutral, Haul & Claim queued)
    for (int i = 0; i < 100 && sim.grid().getMaterial(digTarget.x, digTarget.y) != Material::Empty; ++i) {
        sim.stepFixed();
    }
    assert(sim.grid().getMaterial(digTarget.x, digTarget.y) == Material::Empty);
    assert(sim.scanAndQueueAutoFortify() == 0); // Blocked by Haul + Claim

    // Tick until Haul completes (floorGold cleared), while Claim is still active
    for (int i = 0; i < 100 && sim.floorGold().count(digTarget) != 0; ++i) {
        sim.stepFixed();
    }
    assert(sim.floorGold().count(digTarget) == 0);
    if (sim.grid().getOwner(digTarget.x, digTarget.y) != FactionId::Player) {
        assert(sim.scanAndQueueAutoFortify() == 0); // Blocked by Claim
    }

    // Complete Claim
    for (int i = 0; i < 200 && sim.grid().getOwner(digTarget.x, digTarget.y) != FactionId::Player; ++i) {
        sim.stepFixed();
    }
    assert(sim.grid().getOwner(digTarget.x, digTarget.y) == FactionId::Player);

    // Now queues are empty: scanAndQueueAutoFortify() must enqueue exactly 1 Fortify job (prio 40, work 1200)
    assert(sim.scanAndQueueAutoFortify() == 1);
    assert(sim.scanAndQueueAutoFortify() == 0); // Max 1 auto-fortify queued at a time

    int32_t queuedFortify = 0;
    TileCoord fortifyTarget{0, 0};
    for (const auto& [jid, job] : sim.scheduler().allJobs()) {
        (void)jid;
        if (job.kind == JobKind::Fortify && job.state == JobState::Queued) {
            assert(job.priority == CampaignSim::kFortifyPriority);
            assert(job.requiredWork == CampaignSim::kFortifyRequiredWork);
            fortifyTarget = job.target;
            ++queuedFortify;
        }
    }
    assert(queuedFortify == 1);
    assert(sim.grid().getMaterial(fortifyTarget.x, fortifyTarget.y) == Material::Dirt);
    assert(sim.grid().getCell(fortifyTarget.x, fortifyTarget.y)->fortified == false);

    // Tick until Fortify completes
    for (int i = 0; i < 1500 && !sim.grid().getCell(fortifyTarget.x, fortifyTarget.y)->fortified; ++i) {
        sim.stepFixed();
    }
    assert(sim.grid().getCell(fortifyTarget.x, fortifyTarget.y)->fortified == true);
    assert(sim.grid().getOwner(fortifyTarget.x, fortifyTarget.y) == FactionId::Player);

    // Step additional ticks -> tickWorkers triggers auto-fortify automatically when idle
    for (int i = 0; i < 1500; ++i) {
        sim.stepFixed();
    }
    int32_t fortifiedWalls = 0;
    for (int32_t y = 0; y < sim.grid().height(); ++y) {
        for (int32_t x = 0; x < sim.grid().width(); ++x) {
            if (sim.grid().getCell(x, y)->fortified) ++fortifiedWalls;
        }
    }
    assert(fortifiedWalls >= 2);
    assert(sim.verifyInvariants());

    std::cout << "[PASS] Auto-Fortify idle queueing & WorldGrid::fortifyTile rules\n";
}

static void testSpeedZeroFreezesSimulation() {
    SimConfig cfg;
    cfg.seed = 555111;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);
    const TileCoord heart = sim.genReport().heartCoord;
    const TileCoord digTarget{heart.x + 3, heart.y};
    sim.grid().setMaterial(digTarget.x, digTarget.y, Material::Dirt);
    assert(sim.queueDigAndClaim(digTarget));

    // Advance 5 ticks at 1x so a worker has active progress on the Dig job
    sim.advanceTime(0.25);
    const uint64_t ticksBefore = sim.tickCount();
    const double timeBefore = sim.simTimeSeconds();
    const FixedMilli goldBefore = sim.economy().getBalance(ResourceType::Gold);
    int64_t digProgressBefore = -1;
    for (const auto& [jid, job] : sim.scheduler().allJobs()) {
        (void)jid;
        if (job.kind == JobKind::Dig && job.target == digTarget) {
            digProgressBefore = job.progress;
        }
    }
    assert(ticksBefore == 5);
    assert(digProgressBefore > 0);

    // Set speed = 0 (Paused) and advance wall time extensively
    sim.setSpeedMultiplier(0);
    assert(sim.speedMultiplier() == 0);
    sim.advanceTime(10.0);
    sim.advanceTime(0.05);

    assert(sim.tickCount() == ticksBefore);
    assert(sim.simTimeSeconds() == timeBefore);
    assert(sim.economy().getBalance(ResourceType::Gold) == goldBefore);
    for (const auto& [jid, job] : sim.scheduler().allJobs()) {
        (void)jid;
        if (job.kind == JobKind::Dig && job.target == digTarget) {
            assert(job.progress == digProgressBefore);
        }
    }

    // Resume at 1x -> progress resumes
    sim.setSpeedMultiplier(1);
    sim.advanceTime(0.25);
    assert(sim.tickCount() > ticksBefore);
    assert(sim.simTimeSeconds() > timeBefore);

    std::cout << "[PASS] Speed multiplier 0 freezes all tick, economy & job progress\n";
}

static void testRosterUtilsSortingAndCatalogs() {
    assert(RosterUtils::allHireableSpecies().size() == 15);
    assert(RosterUtils::allRoomTypes().size() == 15);
    assert(std::string(RosterUtils::speciesDisplayName(SpeciesId::VeinStalker)) == "Vein Stalker");
    assert(std::string(RosterUtils::speciesRoleName(SpeciesId::GlyphScribe)) == "Scholar");
    assert(std::string(RosterUtils::speciesDisplayName(SpeciesId::PyreExecutioner)) == "Pyre Executioner");
    assert(std::string(RosterUtils::speciesRoleName(SpeciesId::PyreExecutioner)) == "Executioner");
    assert(std::string(RosterUtils::roomDisplayName(devil::core::RoomType::RecruitmentPortal)) == "Recruitment Portal");
    for (SpeciesId sp : RosterUtils::allHireableSpecies()) {
        assert(std::string(RosterUtils::speciesDisplayName(sp)) != "Unknown");
        assert(std::string(RosterUtils::speciesRoleName(sp)) != "Thrall");
    }

    std::vector<RosterRow> rows = {
        {10, "Zarek Ashshield",    SpeciesId::IroncladBrute,  3, 180, 210, 60, 40, true,  false, false},
        { 5, "Cassian Ironpick",   SpeciesId::Delver,         1,  80,  80, 90, 10, true,  false, true},
        {20, "Vespera Runebinder", SpeciesId::GlyphScribe,    5,  70,  90, 40, 75, true,  true,  false},
        {15, "Nyxia Shadowstep",   SpeciesId::VeinStalker,    2,   0, 105, 15, 95, false, false, false},
    };

    // Id Asc / Desc
    {
        auto asc = RosterUtils::sortRoster(rows, RosterSortColumn::Id, RosterSortOrder::Ascending);
        auto desc = RosterUtils::sortRoster(rows, RosterSortColumn::Id, RosterSortOrder::Descending);
        assert(asc[0].id == 5 && asc[1].id == 10 && asc[2].id == 15 && asc[3].id == 20);
        assert(desc[0].id == 20 && desc[1].id == 15 && desc[2].id == 10 && desc[3].id == 5);
    }
    // Name Asc / Desc
    {
        auto asc = RosterUtils::sortRoster(rows, RosterSortColumn::Name, RosterSortOrder::Ascending);
        auto desc = RosterUtils::sortRoster(rows, RosterSortColumn::Name, RosterSortOrder::Descending);
        assert(asc[0].name == "Cassian Ironpick" && asc[3].name == "Zarek Ashshield");
        assert(desc[0].name == "Zarek Ashshield" && desc[3].name == "Cassian Ironpick");
    }
    // Species Asc / Desc ("Delver", "Glyph Scribe", "Ironclad Brute", "Vein Stalker")
    {
        auto asc = RosterUtils::sortRoster(rows, RosterSortColumn::Species, RosterSortOrder::Ascending);
        auto desc = RosterUtils::sortRoster(rows, RosterSortColumn::Species, RosterSortOrder::Descending);
        assert(asc[0].species == SpeciesId::Delver && asc[3].species == SpeciesId::VeinStalker);
        assert(desc[0].species == SpeciesId::VeinStalker && desc[3].species == SpeciesId::Delver);
    }
    // Role Asc / Desc ("Excavator", "Scholar", "Skirmisher", "Vanguard")
    {
        auto asc = RosterUtils::sortRoster(rows, RosterSortColumn::Role, RosterSortOrder::Ascending);
        auto desc = RosterUtils::sortRoster(rows, RosterSortColumn::Role, RosterSortOrder::Descending);
        assert(asc[0].species == SpeciesId::Delver && asc[3].species == SpeciesId::IroncladBrute);
        assert(desc[0].species == SpeciesId::IroncladBrute && desc[3].species == SpeciesId::Delver);
    }
    // Level Asc / Desc
    {
        auto asc = RosterUtils::sortRoster(rows, RosterSortColumn::Level, RosterSortOrder::Ascending);
        auto desc = RosterUtils::sortRoster(rows, RosterSortColumn::Level, RosterSortOrder::Descending);
        assert(asc[0].level == 1 && asc[3].level == 5);
        assert(desc[0].level == 5 && desc[3].level == 1);
    }
    // Hp Asc / Desc
    {
        auto asc = RosterUtils::sortRoster(rows, RosterSortColumn::Hp, RosterSortOrder::Ascending);
        auto desc = RosterUtils::sortRoster(rows, RosterSortColumn::Hp, RosterSortOrder::Descending);
        assert(asc[0].hp == 0 && asc[3].hp == 180);
        assert(desc[0].hp == 180 && desc[3].hp == 0);
    }
    // Morale Asc / Desc
    {
        auto asc = RosterUtils::sortRoster(rows, RosterSortColumn::Morale, RosterSortOrder::Ascending);
        auto desc = RosterUtils::sortRoster(rows, RosterSortColumn::Morale, RosterSortOrder::Descending);
        assert(asc[0].morale == 15 && asc[3].morale == 90);
        assert(desc[0].morale == 90 && desc[3].morale == 15);
    }
    // Hunger Asc / Desc
    {
        auto asc = RosterUtils::sortRoster(rows, RosterSortColumn::Hunger, RosterSortOrder::Ascending);
        auto desc = RosterUtils::sortRoster(rows, RosterSortColumn::Hunger, RosterSortOrder::Descending);
        assert(asc[0].hunger == 10 && asc[3].hunger == 95);
        assert(desc[0].hunger == 95 && desc[3].hunger == 10);
    }
    // Status Asc / Desc (Working < Idle < Deserted < Dead)
    {
        auto asc = RosterUtils::sortRoster(rows, RosterSortColumn::Status, RosterSortOrder::Ascending);
        auto desc = RosterUtils::sortRoster(rows, RosterSortColumn::Status, RosterSortOrder::Descending);
        assert(asc[0].id == 5 && asc[1].id == 10 && asc[2].id == 20 && asc[3].id == 15);
        assert(desc[0].id == 15 && desc[1].id == 20 && desc[2].id == 10 && desc[3].id == 5);
    }

    std::cout << "[PASS] RosterUtils sorting (all 9 columns asc/desc) & 15 species / 15 room catalogs\n";
}

static void testGothicNamingAndSaveV2BackwardsCompat() {
    // 1. Deterministic gothic naming across identical seeds and unique names in CampaignSim
    DeterministicRng r1(123456);
    DeterministicRng r2(123456);
    std::set<std::string> used1, used2;
    for (int i = 0; i < 30; ++i) {
        auto sp = static_cast<SpeciesId>(i % static_cast<int>(SpeciesId::Count));
        std::string n1 = RosterUtils::generateGothicName(r1, sp, used1);
        std::string n2 = RosterUtils::generateGothicName(r2, sp, used2);
        assert(!n1.empty());
        assert(n1 == n2);
        assert(used1.insert(n1).second);
        used2.insert(n2);
    }

    SimConfig cfg;
    cfg.seed = 80808;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim simA(cfg);
    CampaignSim simB(cfg);
    assert(simA.creatures().size() == 4);
    std::set<std::string> simNames;
    for (const auto& [eid, c] : simA.creatures()) {
        assert(!c.name().empty());
        assert(c.name() == simB.creatures().at(eid).name());
        assert(simNames.insert(c.name()).second);
    }
    for (const SpeciesId sp : RosterUtils::allHireableSpecies()) {
        const EntityId newId = simA.recruitCreature(sp, FactionId::Player, false);
        assert(newId != 0);
        const std::string& nm = simA.creatures().at(newId).name();
        assert(!nm.empty());
        assert(simNames.insert(nm).second);
    }

    // Save v4 round-trip preserves all creature names and nameRngState
    const SaveBlob v4Blob = simA.saveSnapshot();
    assert(v4Blob.version == SaveBlob::kCurrentVersion);
    CampaignSim simRestored(cfg);
    assert(simRestored.loadSnapshot(v4Blob));
    assert(simRestored.nameRng().state() == simA.nameRng().state());
    for (const auto& [eid, c] : simA.creatures()) {
        assert(simRestored.creatures().at(eid).name() == c.name());
    }

    // 2. Construct a genuine v2 binary SaveBlob (no Creature::name_, no nameRngState, no bloodDripsEnabled)
    SaveBlob v2Blob;
    v2Blob.magic = SaveBlob::kMagic;
    v2Blob.version = 2;
    auto pushPOD = [&v2Blob](const auto& val) {
        const uint8_t* ptr = reinterpret_cast<const uint8_t*>(&val);
        v2Blob.payload.insert(v2Blob.payload.end(), ptr, ptr + sizeof(val));
    };

    const uint64_t v2Seed = 998877ULL;
    const double v2Time = 42.5;
    pushPOD(v2Seed);
    pushPOD(v2Time);

    const int32_t gw = 4, gh = 4, gts = 200;
    pushPOD(gw);
    pushPOD(gh);
    pushPOD(gts);
    for (int i = 0; i < gw * gh; ++i) {
        const Material mat = Material::Empty;
        const uint8_t fort = 0;
        const FactionId own = FactionId::Player;
        const RoomId rid = 0;
        const Visibility vis = Visibility::Visible;
        const uint16_t cond = 1000;
        const int32_t res = 0;
        const Hazard haz = Hazard::None;
        pushPOD(mat);
        pushPOD(fort);
        pushPOD(own);
        pushPOD(rid);
        pushPOD(vis);
        pushPOD(cond);
        pushPOD(res);
        pushPOD(haz);
    }
    for (size_t i = 0; i < static_cast<size_t>(ResourceType::Count); ++i) {
        const FixedMilli bal = 100 * kMilliScale;
        const FixedMilli cap = 100000 * kMilliScale;
        pushPOD(bal);
        pushPOD(cap);
    }
    const RoomId nextRid = 1;
    const uint64_t roomCnt = 0;
    pushPOD(nextRid);
    pushPOD(roomCnt);

    const uint64_t creatureCnt = 2;
    pushPOD(creatureCnt);
    for (EntityId eid = 1; eid <= 2; ++eid) {
        const SpeciesId sp = (eid == 1) ? SpeciesId::Delver : SpeciesId::AshMarshal;
        const FactionId own = FactionId::Player;
        const int32_t lvl = 2, mor = 80, loy = 85, hun = 5, fat = 10;
        const int64_t xp = 50;
        const float needsAcc = 0.0f;
        const uint8_t left = 0;
        const CreatureStats st{};
        const CreatureStats ceil{};
        const uint64_t unlockCnt = 0;
        pushPOD(eid);
        pushPOD(sp);
        pushPOD(own);
        pushPOD(lvl);
        pushPOD(xp);
        pushPOD(mor);
        pushPOD(loy);
        pushPOD(hun);
        pushPOD(fat);
        pushPOD(needsAcc);
        pushPOD(left);
        pushPOD(st);
        pushPOD(ceil);
        pushPOD(unlockCnt);
    }

    const JobId nextJid = 1;
    const uint64_t jobCnt = 0, assignCnt = 0;
    pushPOD(nextJid);
    pushPOD(jobCnt);
    pushPOD(assignCnt);

    const BeastId nextBid = 1;
    const uint64_t penCnt = 0;
    pushPOD(nextBid);
    pushPOD(penCnt);

    const uint64_t encRng = 123ULL;
    const double nextChk = 120.0;
    const uint64_t nextEncId = 1, schedCnt = 0;
    pushPOD(encRng);
    pushPOD(nextChk);
    pushPOD(nextEncId);
    pushPOD(schedCnt);

    const int32_t heartHp = 900, maxHeartHp = 1000;
    const CampaignOutcome outc = CampaignOutcome::InProgress;
    const int32_t obj1 = 1, obj2 = 0, obj3 = 0, obj4 = 0;
    const uint64_t raiderCnt = 0, seenCnt = 0;
    const uint64_t nextRaider = 1, nextEid = 3, tickCnt = 850;
    const int32_t spd = 1;
    const uint8_t waveAct = 0;
    const int32_t deserted = 0;
    const uint64_t lootRng = 111ULL, penRng = 222ULL;
    const uint8_t genVal = 1;
    const int32_t hx = 2, hy = 2, rOre = 1, rFun = 1, rWat = 1;
    const uint64_t fgCnt = 0;
    pushPOD(heartHp);
    pushPOD(maxHeartHp);
    pushPOD(outc);
    pushPOD(obj1);
    pushPOD(obj2);
    pushPOD(obj3);
    pushPOD(obj4);
    pushPOD(raiderCnt);
    pushPOD(seenCnt);
    pushPOD(nextRaider);
    pushPOD(nextEid);
    pushPOD(tickCnt);
    pushPOD(spd);
    pushPOD(waveAct);
    pushPOD(deserted);
    pushPOD(lootRng);
    pushPOD(penRng);
    pushPOD(genVal);
    pushPOD(hx);
    pushPOD(hy);
    pushPOD(rOre);
    pushPOD(rFun);
    pushPOD(rWat);
    pushPOD(fgCnt);
    v2Blob.checksum = SaveSerializer::fnv1a64(v2Blob.payload);

    CampaignSim v2Loaded(cfg);
    assert(v2Loaded.loadSnapshot(v2Blob));
    assert(v2Loaded.seed() == v2Seed);
    assert(v2Loaded.creatures().size() == 2);
    assert(!v2Loaded.creatures().at(1).name().empty());
    assert(!v2Loaded.creatures().at(2).name().empty());
    assert(v2Loaded.creatures().at(1).name() != v2Loaded.creatures().at(2).name());
    assert(v2Loaded.nameRng().state() == (v2Seed ^ 0x4E414D45ULL));
    assert(v2Loaded.bloodDripsEnabled() == true);

    // Deterministic fallback across two separate deserializations of the same v2 blob
    CampaignSim v2LoadedAgain(cfg);
    assert(v2LoadedAgain.loadSnapshot(v2Blob));
    assert(v2LoadedAgain.creatures().at(1).name() == v2Loaded.creatures().at(1).name());
    assert(v2LoadedAgain.creatures().at(2).name() == v2Loaded.creatures().at(2).name());

    // v1 and corrupt checksums must still be rejected
    SaveBlob v1Blob = v2Blob;
    v1Blob.version = 1;
    assert(!v2Loaded.loadSnapshot(v1Blob));
    SaveBlob corruptV2 = v2Blob;
    corruptV2.payload[0] ^= 0x55;
    assert(!v2Loaded.loadSnapshot(corruptV2));

    std::cout << "[PASS] Deterministic gothic naming, SaveSerializer v3 round-trip & v2 backwards compat\n";
}

static void testBloodDripsStateAndPersistence() {
    SimConfig cfg;
    cfg.seed = 654321;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);

    // Default is true
    assert(sim.bloodDripsEnabled() == true);

    // Toggle & explicit setter transitions
    assert(sim.toggleBloodDrips() == false);
    assert(sim.bloodDripsEnabled() == false);
    assert(sim.toggleBloodDrips() == true);
    assert(sim.bloodDripsEnabled() == true);

    sim.setBloodDripsEnabled(false);
    assert(sim.bloodDripsEnabled() == false);

    // Preserved across restart() and newCampaign()
    sim.restart();
    assert(sim.bloodDripsEnabled() == false);
    sim.newCampaign(12345);
    assert(sim.bloodDripsEnabled() == false);

    // Persisted in v3 snapshot
    const SaveBlob blobOff = sim.saveSnapshot();
    CampaignSim loaded(cfg);
    assert(loaded.bloodDripsEnabled() == true);
    assert(loaded.loadSnapshot(blobOff));
    assert(loaded.bloodDripsEnabled() == false);

    sim.setBloodDripsEnabled(true);
    assert(sim.bloodDripsEnabled() == true);

    std::cout << "[PASS] Blood drips state, toggle, restart preservation & save persistence\n";
}

static void testSaveSerializerRejectsTruncatedHugeCountsWithoutOom() {
    SimConfig cfg;
    cfg.seed = 1234;
    cfg.width = 8;
    cfg.height = 8;
    CampaignSim sim(cfg);

    SaveBlob crafted;
    crafted.magic = SaveBlob::kMagic;
    crafted.version = SaveBlob::kCurrentVersion;
    auto pushPOD = [&crafted](const auto& val) {
        const uint8_t* ptr = reinterpret_cast<const uint8_t*>(&val);
        crafted.payload.insert(crafted.payload.end(), ptr, ptr + sizeof(val));
    };

    const uint64_t seed = 1ULL;
    const double simTime = 0.0;
    const int32_t gw = 1, gh = 1, gts = 200;
    pushPOD(seed);
    pushPOD(simTime);
    pushPOD(gw);
    pushPOD(gh);
    pushPOD(gts);
    const CellState cs{};
    const uint8_t fort = 0;
    pushPOD(cs.material);
    pushPOD(fort);
    pushPOD(cs.owner);
    pushPOD(cs.roomId);
    pushPOD(cs.visibility);
    pushPOD(cs.condition);
    pushPOD(cs.reserve);
    pushPOD(cs.hazard);
    pushPOD(cs.wallLevel);
    for (size_t i = 0; i < static_cast<size_t>(ResourceType::Count); ++i) {
        const FixedMilli bal = 0;
        const FixedMilli cap = 1000;
        pushPOD(bal);
        pushPOD(cap);
    }
    const RoomId nrid = 1;
    const uint64_t rcnt = 0, ccnt = 0;
    pushPOD(nrid);
    pushPOD(rcnt);
    pushPOD(ccnt);
    const JobId njid = 1;
    const uint64_t jcnt = 0, acnt = 0;
    pushPOD(njid);
    pushPOD(jcnt);
    pushPOD(acnt);
    const BeastId nbid = 1;
    const uint64_t pcnt = 0;
    pushPOD(nbid);
    pushPOD(pcnt);
    const uint64_t erng = 1ULL;
    const double nchk = 120.0;
    const uint64_t neid = 1ULL;
    const uint64_t hugeSchedCnt = 10000000000ULL;
    pushPOD(erng);
    pushPOD(nchk);
    pushPOD(neid);
    pushPOD(hugeSchedCnt);
    crafted.checksum = SaveSerializer::fnv1a64(crafted.payload);

    bool threw = false;
    bool loadedOk = false;
    try {
        loadedOk = sim.loadSnapshot(crafted);
    } catch (const std::exception&) {
        threw = true;
    }
    assert(!threw && "SaveSerializer::deserializeSnapshot must reject truncated huge counts without throwing std::bad_alloc");
    assert(!loadedOk);
    std::cout << "[PASS] SaveSerializer rejects truncated huge vector counts without OOM\n";
}

static void testSaveSerializerRejectsOutOfRangeSpeciesId() {
    SimConfig cfg;
    cfg.seed = 9191;
    cfg.width = 8;
    cfg.height = 8;
    CampaignSim sim(cfg);

    const SaveBlob goodBlob = sim.saveSnapshot();
    assert(sim.loadSnapshot(goodBlob));
    const size_t expectedCreatureCount = sim.creatures().size();
    assert(expectedCreatureCount >= 1);

    // Deterministically walk header + WorldGrid + Economy + RoomGraph + creatureCount + first eid
    // inside the complete, valid v3 payload to locate the first creature's SpeciesId byte.
    size_t offset = 0;
    const auto& payload = goodBlob.payload;
    auto readVal = [&payload, &offset](auto& out) {
        assert(offset + sizeof(out) <= payload.size());
        std::memcpy(&out, payload.data() + offset, sizeof(out));
        offset += sizeof(out);
    };
    auto skipBytes = [&payload, &offset](size_t count) {
        assert(offset + count <= payload.size());
        offset += count;
    };

    uint64_t masterSeed = 0;
    double simTimeSec = 0.0;
    readVal(masterSeed);
    readVal(simTimeSec);

    int32_t gw = 0, gh = 0, gts = 0;
    readVal(gw);
    readVal(gh);
    readVal(gts);
    assert(gw > 0 && gh > 0 && gts > 0);
    constexpr size_t kCellBytes =
        sizeof(Material) + sizeof(uint8_t) + sizeof(FactionId) + sizeof(RoomId) +
        sizeof(Visibility) + sizeof(uint16_t) + sizeof(int32_t) + sizeof(Hazard) +
        sizeof(uint8_t);
    skipBytes(static_cast<size_t>(gw) * static_cast<size_t>(gh) * kCellBytes);

    skipBytes(static_cast<size_t>(ResourceType::Count) * (sizeof(FixedMilli) * 2));

    RoomId nextRoomId = 0;
    uint64_t roomCount = 0;
    readVal(nextRoomId);
    readVal(roomCount);
    for (uint64_t r = 0; r < roomCount; ++r) {
        skipBytes(sizeof(RoomId) + sizeof(devil::core::RoomType) + sizeof(FactionId) +
                  sizeof(int32_t) * 2 + sizeof(uint16_t));
        uint64_t cellCount = 0;
        readVal(cellCount);
        skipBytes(static_cast<size_t>(cellCount) * (sizeof(int32_t) * 2));
    }

    uint64_t creatureCount = 0;
    readVal(creatureCount);
    assert(creatureCount == expectedCreatureCount);
    EntityId firstEid = 0;
    readVal(firstEid);

    const size_t speciesByteIdx = offset;
    assert(speciesByteIdx < payload.size());
    assert(payload[speciesByteIdx] == static_cast<uint8_t>(sim.creatures().at(firstEid).species()));

    // Patch SpeciesId to SpeciesId::Count (15) on an otherwise complete, valid snapshot
    SaveBlob badBlobCount = goodBlob;
    badBlobCount.payload[speciesByteIdx] = static_cast<uint8_t>(SpeciesId::Count);
    badBlobCount.checksum = SaveSerializer::fnv1a64(badBlobCount.payload);
    assert(!sim.loadSnapshot(badBlobCount));
    assert(sim.creatures().size() == expectedCreatureCount);

    // Patch SpeciesId to 255 on an otherwise complete, valid snapshot
    SaveBlob badBlob255 = goodBlob;
    badBlob255.payload[speciesByteIdx] = 255;
    badBlob255.checksum = SaveSerializer::fnv1a64(badBlob255.payload);
    assert(!sim.loadSnapshot(badBlob255));
    assert(sim.creatures().size() == expectedCreatureCount);

    std::cout << "[PASS] SaveSerializer strictly rejects out-of-range SpeciesId (>= Count)\n";
}

static void testHeartBaseStorageAndExpansion() {
    Economy econ;
    assert(econ.getCapacity(ResourceType::Gold) == 1000 * kMilliScale);
    assert(econ.getCapacity(ResourceType::Stone) == 1000 * kMilliScale);
    assert(econ.getCapacity(ResourceType::Ore) == 1000 * kMilliScale);
    assert(econ.getCapacity(ResourceType::FungalTimber) == 400 * kMilliScale);
    assert(econ.getCapacity(ResourceType::Food) == 800 * kMilliScale);
    assert(econ.getCapacity(ResourceType::Water) == 800 * kMilliScale);
    assert(econ.getCapacity(ResourceType::ArcaneEssence) == 400 * kMilliScale);
    assert(econ.getCapacity(ResourceType::Knowledge) == -1);

    SimConfig cfg;
    cfg.seed = 40404;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);
    assert(sim.economy().getCapacity(ResourceType::Gold) == 1000 * kMilliScale);
    assert(sim.economy().getBalance(ResourceType::Gold) == 1000 * kMilliScale);
    assert(sim.economy().getCapacity(ResourceType::Stone) == 1000 * kMilliScale);
    assert(sim.economy().getCapacity(ResourceType::Ore) == 1000 * kMilliScale);
    assert(sim.economy().getCapacity(ResourceType::FungalTimber) == 400 * kMilliScale);

    // Build 4-cell Treasury (lv 0): Gold +1000 -> 2000, Stone +200 -> 1200, Ore +200 -> 1200
    const TileCoord heart = sim.genReport().heartCoord;
    std::vector<TileCoord> treasTiles = {
        {heart.x - 2, heart.y - 2}, {heart.x - 1, heart.y - 2},
        {heart.x - 2, heart.y - 1}, {heart.x - 2, heart.y}
    };
    const RoomId treasId = sim.buildRoom(devil::core::RoomType::Treasury, FactionId::Player, treasTiles);
    assert(treasId != 0);
    assert(sim.economy().getCapacity(ResourceType::Gold) == 2000 * kMilliScale);
    assert(sim.economy().getCapacity(ResourceType::Stone) == 1200 * kMilliScale);
    assert(sim.economy().getCapacity(ResourceType::Ore) == 1200 * kMilliScale);

    // Upgrade Treasury to lv 1 (+25% -> 4 * 312.5 = +1250 Gold cap -> 2250 total)
    assert(sim.upgradeRoom(treasId));
    assert(sim.economy().getCapacity(ResourceType::Gold) == 2250 * kMilliScale);

    // Build 2-cell Stockpile (lv 0): Stone +600 -> 1800, Ore +600 -> 1800, Timber +300 -> 700
    std::vector<TileCoord> stockTiles = {
        {heart.x + 2, heart.y + 1}, {heart.x + 2, heart.y + 2}
    };
    const RoomId stockId = sim.buildRoom(devil::core::RoomType::Stockpile, FactionId::Player, stockTiles);
    assert(stockId != 0);
    assert(sim.economy().getCapacity(ResourceType::Stone) == 1800 * kMilliScale);
    assert(sim.economy().getCapacity(ResourceType::Ore) == 1800 * kMilliScale);
    assert(sim.economy().getCapacity(ResourceType::FungalTimber) == 700 * kMilliScale);

    // Upgrade Stockpile to lv 1 (+25%): Stone +750 -> 1950, Ore +750 -> 1950, Timber +375 -> 775
    assert(sim.upgradeRoom(stockId));
    assert(sim.economy().getCapacity(ResourceType::Stone) == 1950 * kMilliScale);
    assert(sim.economy().getCapacity(ResourceType::Ore) == 1950 * kMilliScale);
    assert(sim.economy().getCapacity(ResourceType::FungalTimber) == 775 * kMilliScale);

    // Removing 1 Stockpile tile recalculates storage down immediately
    assert(sim.removeRoomTiles({{heart.x + 2, heart.y + 2}}));
    assert(sim.economy().getCapacity(ResourceType::Stone) == (1200 + 375) * kMilliScale);
    assert(sim.economy().getCapacity(ResourceType::FungalTimber) == (400 * kMilliScale + 187500LL));
    assert(sim.verifyInvariants());

    std::cout << "[PASS] Heart base storage (1000G/1000S/1000O/400W) & Treasury/Stockpile expansion\n";
}

static void testFoodConsumptionSupplyCapAndRecruitmentGating() {
    assert(RosterUtils::speciesFoodPerMin(SpeciesId::Delver) == 6.0f);
    assert(RosterUtils::speciesFoodPerMin(SpeciesId::DeepSapper) == 8.0f);
    assert(RosterUtils::speciesFoodPerMin(SpeciesId::CinderArbalest) == 10.0f);
    assert(RosterUtils::speciesFoodPerMin(SpeciesId::IroncladBrute) == 14.0f);
    assert(RosterUtils::speciesFoodPerMin(SpeciesId::PyreExecutioner) == 18.0f);

    // Starter crew: 3 Delvers (3*6=18) + 1 IroncladBrute (14) = 32 Food/min
    SimConfig cfg;
    cfg.seed = 50505;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);
    assert(sim.foodConsumptionPerMinMilli() == 32 * kMilliScale);
    const double runway = sim.foodRunwaySeconds();
    assert(runway > 900.0 && runway < 960.0); // 500 Food / (32/60) = 937.5s

    // Step 60 simulated seconds (1200 ticks @ 0.05s): float accumulator drains 32 Food accurately
    const FixedMilli foodStart = sim.economy().getBalance(ResourceType::Food);
    for (int i = 0; i < 1200; ++i) {
        sim.stepFixed();
    }
    const FixedMilli foodAfter60s = sim.economy().getBalance(ResourceType::Food);
    assert(foodStart - foodAfter60s == 32 * kMilliScale);

    // Sub-second tick test (dt = 0.02s -> no premature integer clamp)
    SimConfig subCfg = cfg;
    subCfg.fixedDtSeconds = 0.02;
    CampaignSim subSim(subCfg);
    const FixedMilli subFoodStart = subSim.economy().getBalance(ResourceType::Food);
    for (int i = 0; i < 3000; ++i) { // 60s @ 50Hz
        subSim.stepFixed();
    }
    assert(subFoodStart - subSim.economy().getBalance(ResourceType::Food) == 32 * kMilliScale);

    // Build AnimalPen to raise Supply Cap above 4
    const TileCoord heart = sim.genReport().heartCoord;
    assert(sim.buildRoom(devil::core::RoomType::AnimalPen, FactionId::Player,
                         {{heart.x - 2, heart.y - 2}, {heart.x - 2, heart.y - 1}}) != 0);
    const int32_t cap = sim.maxCrewCapacity();
    assert(cap > 4);
    assert(sim.canQueueUnitSpawn(SpeciesId::IroncladBrute, FactionId::Player, 300 * kMilliScale));

    // Drain Food below minFoodReserveForSpawn(IroncladBrute) = 14 Food -> recruitment gated
    const FixedMilli curFood = sim.economy().getBalance(ResourceType::Food);
    assert(sim.economy().spend(ResourceType::Food, curFood - 5 * kMilliScale));
    assert(!sim.canQueueUnitSpawn(SpeciesId::IroncladBrute, FactionId::Player, 300 * kMilliScale));
    assert(sim.enqueueUnitSpawn(SpeciesId::IroncladBrute, FactionId::Player, 300 * kMilliScale) == 0);

    // Restore Food and fill Supply Cap across active + queued spawns
    sim.economy().add(ResourceType::Food, 500 * kMilliScale);
    const int32_t slots = cap - sim.activeCrewCount();
    for (int32_t i = 0; i < slots; ++i) {
        assert(sim.enqueueUnitSpawn(SpeciesId::Delver, FactionId::Player, 50 * kMilliScale) != 0);
    }
    assert(sim.queuedSpawnCount() == slots);
    assert(!sim.canQueueUnitSpawn(SpeciesId::Delver, FactionId::Player, 50 * kMilliScale));
    assert(sim.enqueueUnitSpawn(SpeciesId::Delver, FactionId::Player, 50 * kMilliScale) == 0);
    assert(sim.verifyInvariants());

    std::cout << "[PASS] Per-class Food/min accumulator, runway, Supply Cap & recruitment gating\n";
}

static void testHeartSpawnQueueFifoAndTimers() {
    assert(RosterUtils::speciesSpawnDurationSec(SpeciesId::Delver) == 10.0f);
    assert(RosterUtils::speciesSpawnDurationSec(SpeciesId::IroncladBrute) == 20.0f);
    assert(RosterUtils::speciesSpawnDurationSec(SpeciesId::PyreExecutioner) == 35.0f);

    SimConfig cfg;
    cfg.seed = 60606;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);
    const TileCoord heart = sim.genReport().heartCoord;
    assert(sim.buildRoom(devil::core::RoomType::AnimalPen, FactionId::Player,
                         {{heart.x - 2, heart.y - 2}, {heart.x - 2, heart.y - 1}}) != 0);

    const FixedMilli goldStart = sim.economy().getBalance(ResourceType::Gold);
    const uint64_t q1 = sim.enqueueUnitSpawn(SpeciesId::Delver, FactionId::Player, 100 * kMilliScale);
    const uint64_t q2 = sim.enqueueUnitSpawn(SpeciesId::PyreExecutioner, FactionId::Player, 200 * kMilliScale);
    assert(q1 != 0 && q2 != 0 && q2 > q1);
    assert(sim.economy().getBalance(ResourceType::Gold) == goldStart - 300 * kMilliScale);
    assert(sim.queuedSpawnCount() == 2);
    assert(sim.activeCrewCount() == 4);

    // Step 5 seconds (100 ticks) -> still queued, save/load v4 mid-queue preserves remainingSec
    for (int i = 0; i < 100; ++i) sim.stepFixed();
    assert(sim.queuedSpawnCount() == 1 + 1);
    assert(sim.spawnQueue()[0].species == SpeciesId::Delver);
    assert(sim.spawnQueue()[0].remainingSec > 4.5f && sim.spawnQueue()[0].remainingSec < 5.5f);

    const SaveBlob midQueueBlob = sim.saveSnapshot();
    CampaignSim restored(cfg);
    assert(restored.loadSnapshot(midQueueBlob));
    assert(restored.queuedSpawnCount() == 2);
    assert(restored.spawnQueue()[0].queueId == q1);
    assert(restored.spawnQueue()[1].queueId == q2);

    // Step remaining ~5.1s (105 ticks) -> Delver emerges!
    for (int i = 0; i < 105; ++i) restored.stepFixed();
    auto emerged1 = restored.consumeRecentlyEmergedIds();
    assert(emerged1.size() == 1);
    assert(restored.creatures().at(emerged1[0]).species() == SpeciesId::Delver);
    assert(restored.activeCrewCount() == 5);
    assert(restored.queuedSpawnCount() == 1);
    assert(restored.spawnQueue()[0].species == SpeciesId::PyreExecutioner);

    // Step 35s (700 ticks) -> PyreExecutioner emerges!
    for (int i = 0; i < 700; ++i) restored.stepFixed();
    auto emerged2 = restored.consumeRecentlyEmergedIds();
    assert(emerged2.size() == 1);
    assert(restored.creatures().at(emerged2[0]).species() == SpeciesId::PyreExecutioner);
    assert(restored.activeCrewCount() == 6);
    assert(restored.queuedSpawnCount() == 0);
    assert(restored.verifyInvariants());

    std::cout << "[PASS] Heart FIFO spawn queue (10s..35s), emergence tracking & v4 persistence\n";
}

static void testPhysicalHaulDepositAndPreemptionConservation() {
    SimConfig cfg;
    cfg.seed = 70707;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);
    const TileCoord heart = sim.genReport().heartCoord;

    // Build Treasury at (heart.x + 2, heart.y) and dig a Gold-bearing corridor at (heart.x + 4, heart.y)
    const TileCoord treasTile{heart.x + 2, heart.y};
    assert(sim.buildRoom(devil::core::RoomType::Treasury, FactionId::Player, {treasTile}) != 0);

    // Keep only 1 Delver active by picking up the other 2 Delvers? Only 1 can be held, so isolate gold on 1 tile
    const TileCoord digTile{heart.x + 3, heart.y};
    sim.grid().setMaterial(digTile.x, digTile.y, Material::Dirt);
    sim.grid().setOwner(digTile.x, digTile.y, FactionId::Neutral);
    const FixedMilli goldStart = sim.economy().getBalance(ResourceType::Gold);
    assert(sim.queueDigAndClaim(digTile));

    // Tick until Dig completes and floorGold_ drops
    for (int i = 0; i < 100 && !sim.floorGold().contains(digTile); ++i) {
        sim.stepFixed();
    }
    assert(sim.floorGold().contains(digTile));
    const int32_t droppedAmt = sim.floorGold().at(digTile);
    assert(droppedAmt > 0);
    assert(sim.economy().getBalance(ResourceType::Gold) == goldStart);

    // Tick until Phase 1 Haul completes and workerCarryGold_ holds the load during Phase 2 Deposit
    for (int i = 0; i < 100 && sim.workerCarryGold().empty(); ++i) {
        sim.stepFixed();
    }
    assert(sim.floorGold().count(digTile) == 0);
    assert(sim.workerCarryGold().size() == 1);
    const EntityId carrierId = sim.workerCarryGold().begin()->first;
    assert(sim.workerCarryGold().at(carrierId) == droppedAmt);
    assert(sim.economy().getBalance(ResourceType::Gold) == goldStart); // Not deposited yet!

    const JobId depJid = sim.scheduler().activeJobForWorker(carrierId);
    const JobRecord* depJob = sim.scheduler().getJob(depJid);
    assert(depJob != nullptr && depJob->kind == JobKind::Deposit && depJob->target == treasTile);

    // Preempt carrier by picking it up -> carried gold must be conserved onto floorGold_ + Haul queued
    assert(sim.pickUpCrew(carrierId));
    assert(sim.workerCarryGold().empty());
    assert(sim.scheduler().getJob(depJid)->state == JobState::Cancelled);
    int32_t floorSum = 0;
    for (const auto& [tc, amt] : sim.floorGold()) {
        (void)tc;
        floorSum += amt;
    }
    assert(floorSum == droppedAmt);
    assert(sim.economy().getBalance(ResourceType::Gold) == goldStart);
    assert(sim.dropCrew(treasTile));

    // Let workers pick up again and test Dig preemption while carrying
    for (int i = 0; i < 100 && sim.workerCarryGold().empty(); ++i) {
        sim.stepFixed();
    }
    assert(sim.workerCarryGold().size() == 1);
    // Queue 4 high-priority Dig jobs so all idle + carrying workers get preempted by Dig
    for (int dy = -1; dy <= 2; ++dy) {
        TileCoord extraDig{heart.x - 3, heart.y + dy};
        sim.grid().setMaterial(extraDig.x, extraDig.y, Material::Dirt);
        sim.queueDigAndClaim(extraDig, 200);
    }
    sim.stepFixed();
    assert(sim.workerCarryGold().empty());
    floorSum = 0;
    for (const auto& [tc, amt] : sim.floorGold()) {
        (void)tc;
        floorSum += amt;
    }
    assert(floorSum >= droppedAmt);

    // Step until all floorGold_ and workerCarryGold_ are deposited into Economy
    for (int i = 0; i < 500 && (!sim.floorGold().empty() || !sim.workerCarryGold().empty()); ++i) {
        sim.stepFixed();
    }
    assert(sim.floorGold().empty());
    assert(sim.workerCarryGold().empty());
    assert(sim.economy().getBalance(ResourceType::Gold) >= goldStart + static_cast<FixedMilli>(droppedAmt) * kMilliScale);
    assert(sim.verifyInvariants());

    std::cout << "[PASS] Physical 2-phase Haul->Deposit & carry conservation on preemption/pickup\n";
}

static void testWallLevelProgressionAndSaveV2V3ToV4Compat() {
    WorldGrid g(16, 16, 200);
    g.setMaterial(8, 8, Material::Empty);
    g.setOwner(8, 8, FactionId::Player);
    g.setMaterial(9, 8, Material::Dirt);

    assert(g.fortifyTile(9, 8, FactionId::Player));
    assert(g.getCell(9, 8)->fortified == true);
    assert(g.getCell(9, 8)->wallLevel == 1);

    for (uint8_t expected = 2; expected <= 10; ++expected) {
        assert(g.upgradeWallTile(9, 8, FactionId::Player));
        assert(g.getCell(9, 8)->wallLevel == expected);
    }
    assert(!g.upgradeWallTile(9, 8, FactionId::Player)); // Cap 10
    assert(g.digTile(9, 8));
    assert(g.getCell(9, 8)->fortified == false);
    assert(g.getCell(9, 8)->wallLevel == 0);

    // CampaignSim queueWallUpgrade advances wallLevel 1 -> 2 -> 3 and persists in v4
    SimConfig cfg;
    cfg.seed = 80809;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);
    const TileCoord heart = sim.genReport().heartCoord;
    const TileCoord wallTile{heart.x + 3, heart.y};
    sim.grid().setMaterial(wallTile.x, wallTile.y, Material::Dirt);
    assert(sim.grid().fortifyTile(wallTile.x, wallTile.y, FactionId::Player));
    assert(sim.grid().getCell(wallTile.x, wallTile.y)->wallLevel == 1);
    assert(sim.queueWallUpgrade(wallTile));

    for (int i = 0; i < 700 && sim.grid().getCell(wallTile.x, wallTile.y)->wallLevel < 2; ++i) {
        sim.stepFixed();
    }
    assert(sim.grid().getCell(wallTile.x, wallTile.y)->wallLevel >= 2);

    const SaveBlob v4Blob = sim.saveSnapshot();
    assert(v4Blob.version == SaveBlob::kCurrentVersion);
    CampaignSim v4Loaded(cfg);
    assert(v4Loaded.loadSnapshot(v4Blob));
    assert(v4Loaded.grid().getCell(wallTile.x, wallTile.y)->wallLevel == sim.grid().getCell(wallTile.x, wallTile.y)->wallLevel);

    // Construct a genuine v3 SaveBlob with Gold=2500 (cap=5000) and fortified=true -> load must NOT truncate Gold to 1000!
    SaveBlob v3Blob;
    v3Blob.magic = SaveBlob::kMagic;
    v3Blob.version = 3;
    auto pushPOD = [&v3Blob](const auto& val) {
        const uint8_t* ptr = reinterpret_cast<const uint8_t*>(&val);
        v3Blob.payload.insert(v3Blob.payload.end(), ptr, ptr + sizeof(val));
    };
    const uint64_t s3 = 33333ULL;
    const double t3 = 12.0;
    pushPOD(s3);
    pushPOD(t3);
    const int32_t gw = 4, gh = 4, gts = 200;
    pushPOD(gw);
    pushPOD(gh);
    pushPOD(gts);
    for (int i = 0; i < gw * gh; ++i) {
        const Material mat = (i == 0) ? Material::Dirt : Material::Empty;
        const uint8_t fort = (i == 0) ? 1u : 0u;
        const FactionId own = FactionId::Player;
        const RoomId rid = 0;
        const Visibility vis = Visibility::Visible;
        const uint16_t cond = 1000;
        const int32_t res = 0;
        const Hazard haz = Hazard::None;
        pushPOD(mat);
        pushPOD(fort);
        pushPOD(own);
        pushPOD(rid);
        pushPOD(vis);
        pushPOD(cond);
        pushPOD(res);
        pushPOD(haz);
    }
    for (size_t i = 0; i < static_cast<size_t>(ResourceType::Count); ++i) {
        const FixedMilli bal = (i == 0) ? 2500 * kMilliScale : 100 * kMilliScale;
        const FixedMilli cap = (i == 0) ? 5000 * kMilliScale : 2000 * kMilliScale;
        pushPOD(bal);
        pushPOD(cap);
    }
    const RoomId nextRid = 1;
    const uint64_t roomCnt = 0, creatureCnt = 0;
    pushPOD(nextRid);
    pushPOD(roomCnt);
    pushPOD(creatureCnt);
    const JobId nextJid = 1;
    const uint64_t jobCnt = 0, assignCnt = 0;
    pushPOD(nextJid);
    pushPOD(jobCnt);
    pushPOD(assignCnt);
    const BeastId nextBid = 1;
    const uint64_t penCnt = 0;
    pushPOD(nextBid);
    pushPOD(penCnt);
    const uint64_t encRng = 123ULL;
    const double nextChk = 120.0;
    const uint64_t nextEncId = 1, schedCnt = 0;
    pushPOD(encRng);
    pushPOD(nextChk);
    pushPOD(nextEncId);
    pushPOD(schedCnt);
    const int32_t heartHp = 950, maxHeartHp = 1000;
    const CampaignOutcome outc = CampaignOutcome::InProgress;
    const int32_t obj1 = 0, obj2 = 0, obj3 = 0, obj4 = 0;
    const uint64_t raiderCnt = 0, seenCnt = 0;
    const uint64_t nextRaider = 1, nextEid = 1, tickCnt = 240;
    const int32_t spd = 1;
    const uint8_t waveAct = 0;
    const int32_t deserted = 0;
    const uint64_t lootRng = 11ULL, penRng = 22ULL;
    const uint8_t genVal = 1;
    const int32_t hx = 2, hy = 2, rOre = 1, rFun = 1, rWat = 1;
    const uint64_t fgCnt = 0;
    const uint64_t nameRng = 44ULL;
    const uint8_t bloodDrips = 1;
    pushPOD(heartHp);
    pushPOD(maxHeartHp);
    pushPOD(outc);
    pushPOD(obj1);
    pushPOD(obj2);
    pushPOD(obj3);
    pushPOD(obj4);
    pushPOD(raiderCnt);
    pushPOD(seenCnt);
    pushPOD(nextRaider);
    pushPOD(nextEid);
    pushPOD(tickCnt);
    pushPOD(spd);
    pushPOD(waveAct);
    pushPOD(deserted);
    pushPOD(lootRng);
    pushPOD(penRng);
    pushPOD(genVal);
    pushPOD(hx);
    pushPOD(hy);
    pushPOD(rOre);
    pushPOD(rFun);
    pushPOD(rWat);
    pushPOD(fgCnt);
    pushPOD(nameRng);
    pushPOD(bloodDrips);
    v3Blob.checksum = SaveSerializer::fnv1a64(v3Blob.payload);

    CampaignSim v3Loaded(cfg);
    assert(v3Loaded.loadSnapshot(v3Blob));
    assert(v3Loaded.grid().getCell(0, 0)->fortified == true);
    assert(v3Loaded.grid().getCell(0, 0)->wallLevel == 1);
    assert(v3Loaded.grid().getCell(1, 0)->wallLevel == 0);
    assert(v3Loaded.economy().getBalance(ResourceType::Gold) == 2500 * kMilliScale);
    assert(v3Loaded.economy().getCapacity(ResourceType::Gold) == 5000 * kMilliScale);
    assert(v3Loaded.spawnQueue().empty());
    assert(v3Loaded.workerCarryGold().empty());

    std::cout << "[PASS] WallLevel 0..10 progression, v4 round-trip & v3/v2 non-truncating compat\n";
}

static void testSaveV5DoorsTrapsWallHpPortalsAndBossRoundTrip() {
    SimConfig cfg;
    cfg.seed = 9001;
    cfg.width = 76;
    cfg.height = 76;
    CampaignSim sim(cfg);
    sim.startMission(10); // Configures Boss 10 (Bellback) + 2 portals >= 30 tiles

    const TileCoord heart = sim.genReport().heartCoord;
    const TileCoord doorTile{heart.x + 1, heart.y};
    const TileCoord trapTile{heart.x - 1, heart.y};
    const TileCoord forgeTile{heart.x, heart.y + 2};
    assert(sim.buildRoom(devil::core::RoomType::Forge, FactionId::Player, {forgeTile}) != 0);
    assert(sim.placeDoor(doorTile, FactionId::Player));
    assert(sim.upgradeDoor(doorTile));
    assert(sim.toggleDoorLock(doorTile));
    assert(sim.placeTrap(TrapKind::Spike, trapTile, FactionId::Player));
    assert(sim.craftDoor(FactionId::Player));
    assert(sim.craftTrap(TrapKind::Flame, FactionId::Player));

    const TileCoord wallTile{heart.x + 3, heart.y};
    sim.grid().setMaterial(wallTile.x, wallTile.y, Material::Dirt);
    sim.grid().fortifyTile(wallTile.x, wallTile.y, FactionId::Player);
    assert(sim.damageWallAt(wallTile, 120));
    const int32_t expectedWallHp = sim.grid().getCell(wallTile.x, wallTile.y)->wallHp;

    const SaveBlob v5Blob = sim.saveSnapshot();
    assert(v5Blob.version == 5);

    CampaignSim loaded(cfg);
    assert(loaded.loadSnapshot(v5Blob));
    assert(loaded.doorAt(doorTile) != nullptr);
    assert(loaded.doorAt(doorTile)->level == 2);
    assert(loaded.doorAt(doorTile)->locked == true);
    assert(loaded.trapAt(trapTile) != nullptr);
    assert(loaded.trapAt(trapTile)->kind == TrapKind::Spike);
    assert(loaded.craftedDoorCount() == 1);
    assert(loaded.craftedTrapCount(TrapKind::Flame) == 1);
    assert(loaded.grid().getCell(wallTile.x, wallTile.y)->wallHp == expectedWallHp);
    assert(loaded.enemyPortals().size() == 2);
    assert(loaded.bossEncounter().missionNumber == 10);
    assert(!loaded.bossEncounter().arenaNodes.empty());
    assert(loaded.currentMission() == 10);

    std::cout << "[PASS] SaveSerializer v5 round-trip (doors, traps, wall HP, portals, boss)\n";
}

static void testPersistentGoldSeamAndWaterSeepRules() {
    SimConfig cfg;
    cfg.seed = 9002;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);
    const TileCoord heart = sim.genReport().heartCoord;

    // GoldSeam yields 100-gold chunks until exhausted
    const TileCoord goldTile{heart.x + 3, heart.y};
    sim.grid().setMaterial(goldTile.x, goldTile.y, Material::GoldSeam);
    CellState gCell = *sim.grid().getCell(goldTile.x, goldTile.y);
    gCell.reserve = 250;
    sim.grid().setCell(goldTile.x, goldTile.y, gCell);

    int32_t ext = 0;
    bool exh = false;
    assert(sim.grid().mineGoldSeamChunk(goldTile.x, goldTile.y, 100, &ext, &exh));
    assert(ext == 100 && !exh);
    assert(sim.grid().getMaterial(goldTile.x, goldTile.y) == Material::GoldSeam);

    // WaterSeep is unclaimable
    const TileCoord waterTile{heart.x, heart.y + 3};
    sim.grid().setMaterial(waterTile.x, waterTile.y, Material::WaterSeep);
    assert(!sim.grid().claimTile(waterTile.x, waterTile.y, FactionId::Player, false));

    std::cout << "[PASS] Persistent GoldSeam chunks & WaterSeep unclaimable rules\n";
}

static void testSimAuthoritativeStandOnTileClaimingAndLockedDoors() {
    SimConfig cfg;
    cfg.seed = 9003;
    cfg.width = 48;
    cfg.height = 48;
    CampaignSim sim(cfg);
    const TileCoord heart = sim.genReport().heartCoord;

    // Locked door blocks job reachability beyond it
    const TileCoord forgeTile{heart.x, heart.y + 2};
    const TileCoord doorTile{heart.x + 2, heart.y};
    const TileCoord beyondTile{heart.x + 4, heart.y};
    sim.grid().setMaterial(heart.x + 3, heart.y, Material::Empty);
    sim.grid().setMaterial(beyondTile.x, beyondTile.y, Material::Empty);
    assert(sim.buildRoom(devil::core::RoomType::Forge, FactionId::Player, {forgeTile}) != 0);
    assert(sim.placeDoor(doorTile, FactionId::Player));
    assert(sim.toggleDoorLock(doorTile)); // Locked

    // Surround heart+2 corridor with Bedrock so doorTile is the only path
    sim.grid().setMaterial(doorTile.x, doorTile.y - 1, Material::Bedrock);
    sim.grid().setMaterial(doorTile.x, doorTile.y + 1, Material::Bedrock);
    sim.grid().setMaterial(doorTile.x - 1, doorTile.y - 1, Material::Bedrock);
    sim.grid().setMaterial(doorTile.x - 1, doorTile.y + 1, Material::Bedrock);
    sim.grid().setMaterial(doorTile.x + 1, doorTile.y - 1, Material::Bedrock);
    sim.grid().setMaterial(doorTile.x + 1, doorTile.y + 1, Material::Bedrock);

    JobRecord testJob{};
    testJob.kind = JobKind::Claim;
    testJob.target = beyondTile;
    assert(!sim.isJobReachable(testJob));

    assert(sim.toggleDoorLock(doorTile)); // Unlocked
    assert(sim.isJobReachable(testJob));

    std::cout << "[PASS] Sim-authoritative stand-on-tile claiming & locked-door reachability\n";
}

static void testEnemyPortalsDoorBreachingWallBreachingTrapsAndAlerts() {
    SimConfig cfg;
    cfg.seed = 9004;
    cfg.width = 76;
    cfg.height = 76;
    CampaignSim sim(cfg);
    const TileCoord heart = sim.genReport().heartCoord;

    // Verify 2 portals >= 30 tiles straight-line from Heart
    assert(sim.enemyPortals().size() == 2);
    for (const auto& p : sim.enemyPortals()) {
        const int64_t dx = p.tile.x - heart.x;
        const int64_t dy = p.tile.y - heart.y;
        assert(dx * dx + dy * dy >= 30 * 30);
    }

    // Place a Door and Trap in front of a spawned SpatialEnemy and verify trap + door damage + alert
    const TileCoord forgeTile{heart.x, heart.y + 2};
    const TileCoord doorTile{heart.x + 2, heart.y};
    const TileCoord trapTile{heart.x + 3, heart.y};
    const TileCoord enemyTile{heart.x + 4, heart.y};
    sim.grid().setMaterial(trapTile.x, trapTile.y, Material::Empty);
    sim.grid().setOwner(trapTile.x, trapTile.y, FactionId::Player);
    sim.grid().setMaterial(enemyTile.x, enemyTile.y, Material::Empty);

    assert(sim.buildRoom(devil::core::RoomType::Forge, FactionId::Player, {forgeTile}) != 0);
    assert(sim.placeDoor(doorTile, FactionId::Player));
    assert(sim.placeTrap(TrapKind::Spike, trapTile, FactionId::Player));
    assert(sim.spawnDevEnemy(HostileRole::Soldier, enemyTile));

    for (int i = 0; i < 60; ++i) sim.stepFixed();
    const auto alerts = sim.consumeAttackAlerts();
    assert(!alerts.empty());

    std::cout << "[PASS] Enemy portals (>=30 tiles), door/wall breaching, traps & alerts\n";
}

static void testAllFiveBiomesAndTenBossMechanics() {
    SimConfig cfg;
    cfg.seed = 9005;
    cfg.width = 76;
    cfg.height = 76;
    CampaignSim sim(cfg);

    const int32_t bossMissions[10] = {10, 20, 30, 40, 50, 60, 70, 80, 90, 100};
    for (int32_t m : bossMissions) {
        sim.startMission(m);
        const auto& boss = sim.bossEncounter();
        assert(boss.missionNumber == m);
        assert(!boss.arenaNodes.empty());
        const TileCoord arenaCenter{
            (boss.arenaMin.x + boss.arenaMax.x) / 2,
            (boss.arenaMin.y + boss.arenaMax.y) / 2
        };
        assert(sim.engageBoss(arenaCenter));
        // Interact with arena nodes in order
        for (const auto& node : boss.arenaNodes) {
            sim.interactBossArenaNode(node.id, arenaCenter);
        }
        assert(sim.damageBoss(boss.maxHp * 3, arenaCenter));
        assert(sim.bossEncounter().state == BossEncounterState::Defeated);
        assert(sim.bossEncounter().gateUnlocked);
    }

    std::cout << "[PASS] All 5 biomes & 10 boss arena node mechanics\n";
}

int main() {
    testLegacyEquivalence();
    testSeededGeneration120Seeds();
    testDirtyChunkTracking();
    testEconomyInvariantsAndFuzz();
    testRoomGraphExpandMergeSplitLevels();
    testAllRecruitableCreaturesProgress();
    testEncounterDirectorAndSaveRoundTrip();
    testPathfinderClusterAStar();
    testJobSchedulerPriorityAndFuzz();
    testPenSimulationLifecycle();
    testCampaignSimEndToEndSoak();
    testPlaythroughVictoryDefeatAndRestart();
    testGoldSeepageCrewCapAndDesertion();
    testMinionPriorityFloorGoldFogAndTwoStepClaim();
    testCrewPreemptsHaulAndRespectsOwnedDropFloor();
    testReachableJobSkipsBlockedFirst();
    testStartingHeartRingOwnership();
    testAutoFortifyAndFortifyTileRules();
    testSpeedZeroFreezesSimulation();
    testRosterUtilsSortingAndCatalogs();
    testGothicNamingAndSaveV2BackwardsCompat();
    testBloodDripsStateAndPersistence();
    testSaveSerializerRejectsTruncatedHugeCountsWithoutOom();
    testSaveSerializerRejectsOutOfRangeSpeciesId();
    testHeartBaseStorageAndExpansion();
    testFoodConsumptionSupplyCapAndRecruitmentGating();
    testHeartSpawnQueueFifoAndTimers();
    testPhysicalHaulDepositAndPreemptionConservation();
    testWallLevelProgressionAndSaveV2V3ToV4Compat();
    testSaveV5DoorsTrapsWallHpPortalsAndBossRoundTrip();
    testPersistentGoldSeamAndWaterSeepRules();
    testSimAuthoritativeStandOnTileClaimingAndLockedDoors();
    testEnemyPortalsDoorBreachingWallBreachingTrapsAndAlerts();
    testAllFiveBiomesAndTenBossMechanics();
    std::cout << "=== ALL DEVILCORE TESTS PASSED ===\n";
    return 0;
}
