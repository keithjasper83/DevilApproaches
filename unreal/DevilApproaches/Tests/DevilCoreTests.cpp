#include "Core/WorldGrid.hpp"
#include "Core/Economy.hpp"
#include "Core/RoomGraph.hpp"
#include "Core/Creature.hpp"
#include "Core/EncounterDirector.hpp"
#include "Core/SaveSerializer.hpp"
#include "Level.h" // Legacy SFML-mock Level for behavioral equivalence comparison

#include <cassert>
#include <iostream>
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
    for (int s = 0; s < static_cast<int>(SpeciesId::Count); ++s) {
        Creature c(static_cast<EntityId>(s + 1), static_cast<SpeciesId>(s), FactionId::Player);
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

        // Needs decay & recovery
        c.tickNeeds(300.f, false, false);
        assert(c.hunger() > 0 && c.morale() < 75 && c.loyalty() < 75);
        c.feed(50);
        c.rest(50);
    }
    std::cout << "[PASS] All 6 recruitable creature species progression & caps\n";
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

    // Save/Load round trip + corruption detection
    WorldGrid grid(16, 16, 200);
    grid.generateSeeded(1234);
    grid.digTile(8, 8);
    Economy econ;
    econ.add(ResourceType::Gold, 777 * kMilliScale);

    SaveBlob blob = SaveSerializer::serializeSnapshot(1234, 300.0, grid, econ, d1);

    uint64_t seedOut = 0;
    double timeOut = 0.0;
    WorldGrid gridOut(1, 1, 200);
    Economy econOut;
    EncounterDirector dOut(0);
    assert(SaveSerializer::deserializeSnapshot(blob, seedOut, timeOut, gridOut, econOut, dOut));
    assert(seedOut == 1234 && timeOut == 300.0);
    assert(econOut.getBalance(ResourceType::Gold) == 777 * kMilliScale);
    assert(dOut.rngState() == d1.rngState());
    assert(gridOut.getMaterial(8, 8) == Material::Empty);

    // Corrupt a single payload byte -> must fail checksum cleanly
    blob.payload[blob.payload.size() / 2] ^= 0xFF;
    assert(SaveSerializer::deserializeSnapshot(blob, seedOut, timeOut, gridOut, econOut, dOut) == false);

    std::cout << "[PASS] EncounterDirector determinism & SaveSerializer round-trip + corruption reject\n";
}

int main() {
    testLegacyEquivalence();
    testSeededGeneration120Seeds();
    testDirtyChunkTracking();
    testEconomyInvariantsAndFuzz();
    testRoomGraphExpandMergeSplitLevels();
    testAllRecruitableCreaturesProgress();
    testEncounterDirectorAndSaveRoundTrip();
    std::cout << "=== ALL DEVILCORE TESTS PASSED ===\n";
    return 0;
}
