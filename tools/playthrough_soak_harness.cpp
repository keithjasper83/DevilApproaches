#include "Core/CampaignSim.hpp"
#include "Core/RosterUtils.hpp"
#include "Core/SaveSerializer.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace devil::core;

namespace {

struct MissionSpec {
    int32_t missionId = 1;
    std::string missionSlug;
    std::string biome = "Shallow Holds";
    int32_t width = 48;
    int32_t height = 48;
    int32_t enemyCount = 2;
    double raidPressure = 1.04;
    std::string bossId;
    int32_t bossMaxHp = 0;
    int32_t bossPhases = 0;
    float openingDamageRatio = 0.25f;
    float vulnWindowSec = 10.0f;
    float disengageResetSec = 6.0f;
    int32_t failedAttemptCostGold = 0;
};

struct MissionResult {
    int32_t missionId = 1;
    std::string biome;
    std::string bossId;
    std::string outcome = "Timeout";
    double simSeconds = 0.0;
    double wallMs = 0.0;
    int32_t finalCrewCount = 0;
    int64_t finalGold = 0;
    int64_t finalFood = 0;
    int32_t finalHeartHp = 0;
    int32_t raidsSurvived = 0;
    int32_t bossDamageDealt = 0;
    bool bossDefeated = false;
    bool gateClaimed = false;
    bool invariantsOk = true;
};

std::string jsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        switch (c) {
            case '\"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    std::ostringstream oss;
                    oss << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                        << static_cast<int>(static_cast<unsigned char>(c));
                    out += oss.str();
                } else {
                    out += c;
                }
                break;
        }
    }
    return out;
}

std::string defaultBiomeForMission(int32_t m) {
    if (m <= 20) return "Shallow Holds";
    if (m <= 40) return "Basalt Warrens";
    if (m <= 60) return "Flooded Sluices";
    if (m <= 80) return "Ossuary Vaults";
    return "Nether Sanctum";
}

std::vector<MissionSpec> buildDefaultSpecs(int32_t maxMissions) {
    struct BossDef {
        int32_t mission;
        const char* id;
        int32_t hp;
        int32_t phases;
        float openRatio;
        float vulnSec;
        float disengageSec;
        int32_t failGold;
    };
    static constexpr BossDef kBosses[] = {
        {10,  "boss_bellback",          1200, 1, 0.50f, 10.0f, 6.0f, 250},
        {20,  "boss_root_widow",        1800, 2, 0.25f, 12.0f, 6.0f, 350},
        {30,  "boss_cinder_grazer",     2400, 2, 0.30f, 10.0f, 6.0f, 450},
        {40,  "boss_choir_of_teeth",    2800, 2, 0.25f, 11.0f, 6.0f, 500},
        {50,  "boss_salt_regent",       3400, 2, 0.20f, 12.0f, 6.0f, 600},
        {60,  "boss_lantern_maw",       3900, 2, 0.25f, 10.0f, 6.0f, 700},
        {70,  "boss_ossuary_engine",    4500, 3, 0.20f, 9.0f,  6.0f, 800},
        {80,  "boss_crown_of_moths",    5000, 3, 0.20f, 10.0f, 6.0f, 900},
        {90,  "boss_undertow_saint",    5800, 3, 0.20f, 11.0f, 6.0f, 1000},
        {100, "boss_hollow_sovereign",  8000, 4, 0.20f, 10.0f, 8.0f, 1500},
    };

    std::vector<MissionSpec> out;
    out.reserve(static_cast<size_t>(maxMissions));
    for (int32_t m = 1; m <= maxMissions; ++m) {
        MissionSpec s;
        s.missionId = m;
        s.missionSlug = "mission_" + std::to_string(m);
        s.biome = defaultBiomeForMission(m);
        if (m == 1) {
            s.width = 24;
            s.height = 24;
            s.enemyCount = 2;
        } else if (m == 2) {
            s.width = 32;
            s.height = 84;
            s.enemyCount = 4;
        } else {
            const int32_t grow = std::min(64, (m / 10) * 6);
            s.width = 24 + grow;
            s.height = 24 + grow;
            s.enemyCount = 2 + (m / 5);
        }
        s.raidPressure = 1.0 + static_cast<double>(m) * 0.04;
        for (const auto& b : kBosses) {
            if (b.mission == m) {
                s.bossId = b.id;
                s.bossMaxHp = b.hp;
                s.bossPhases = b.phases;
                s.openingDamageRatio = b.openRatio;
                s.vulnWindowSec = b.vulnSec;
                s.disengageResetSec = b.disengageSec;
                s.failedAttemptCostGold = b.failGold;
                break;
            }
        }
        out.push_back(std::move(s));
    }
    return out;
}

std::vector<std::string> splitTab(const std::string& line) {
    std::vector<std::string> cols;
    std::string cur;
    for (char ch : line) {
        if (ch == '\t') {
            cols.push_back(cur);
            cur.clear();
        } else if (ch != '\r') {
            cur.push_back(ch);
        }
    }
    cols.push_back(cur);
    return cols;
}

std::vector<MissionSpec> loadSpecsFromFile(const std::string& path, int32_t maxMissions) {
    std::ifstream ifs(path);
    if (!ifs) {
        throw std::runtime_error("Failed to open spec file: " + path);
    }
    std::vector<MissionSpec> specs;
    std::string line;
    while (std::getline(ifs, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto cols = splitTab(line);
        if (cols.size() < 13 || cols[0] != "MISSION") continue;
        MissionSpec s;
        s.missionId = std::stoi(cols[1]);
        s.biome = cols[2];
        s.width = std::stoi(cols[3]);
        s.height = std::stoi(cols[4]);
        s.enemyCount = std::stoi(cols[5]);
        s.raidPressure = std::stod(cols[6]);
        s.bossId = (cols[7] == "-") ? "" : cols[7];
        s.bossMaxHp = std::stoi(cols[8]);
        s.bossPhases = std::stoi(cols[9]);
        s.openingDamageRatio = std::stof(cols[10]);
        s.vulnWindowSec = std::stof(cols[11]);
        s.disengageResetSec = std::stof(cols[12]);
        if (cols.size() >= 14) {
            s.failedAttemptCostGold = std::stoi(cols[13]);
        }
        specs.push_back(std::move(s));
        if (static_cast<int32_t>(specs.size()) >= maxMissions) break;
    }
    return specs;
}

int64_t speciesHireCostGold(SpeciesId sp) {
    switch (sp) {
        case SpeciesId::Delver:          return 150;
        case SpeciesId::IroncladBrute:   return 300;
        case SpeciesId::VeinStalker:     return 220;
        case SpeciesId::GlyphScribe:     return 260;
        case SpeciesId::CinderArbalest:  return 240;
        case SpeciesId::AshMarshal:      return 420;
        case SpeciesId::DeepSapper:      return 180;
        case SpeciesId::Runesmith:       return 290;
        case SpeciesId::BlightAlchemist: return 250;
        case SpeciesId::CryptWarden:     return 340;
        case SpeciesId::HoundMaster:     return 230;
        case SpeciesId::VeilWeaver:      return 310;
        case SpeciesId::IronPionier:     return 210;
        case SpeciesId::OmenSeer:        return 280;
        case SpeciesId::PyreExecutioner: return 390;
        default:                         return 200;
    }
}

std::vector<TileCoord> buildCorridorPath(TileCoord start, TileCoord goal) {
    std::vector<TileCoord> path;
    TileCoord cur = start;
    path.push_back(cur);
    while (cur.x != goal.x) {
        cur.x += (goal.x > cur.x) ? 1 : -1;
        path.push_back(cur);
    }
    while (cur.y != goal.y) {
        cur.y += (goal.y > cur.y) ? 1 : -1;
        path.push_back(cur);
    }
    return path;
}

MissionResult runSingleMission(const MissionSpec& spec, int32_t speed, double maxSimSec, uint64_t baseSeed, bool tacticalBot) {
    const auto wallStart = std::chrono::steady_clock::now();

    SimConfig cfg;
    cfg.seed = baseSeed + static_cast<uint64_t>(spec.missionId) * 97ULL;
    // WorldGrid::generateSeeded guarantees connectivity when grid >= 48x48
    cfg.width = std::clamp(spec.width, 48, 96);
    cfg.height = std::clamp(spec.height, 48, 96);
    cfg.useGateWinCondition = true;
    cfg.skirmishTimeLimitSeconds = 0.0;

    CampaignSim sim(cfg);
    sim.setSpeedMultiplier(speed);

    bool invariantsOk = sim.verifyInvariants();

    const TileCoord heart = sim.genReport().heartCoord;
    // Place Dungeon Gate at mission-scaled offset from Heart
    const int32_t maxReachX = std::min(heart.x - 6, cfg.width - 7 - heart.x);
    const int32_t maxReachY = std::min(heart.y - 6, cfg.height - 7 - heart.y);
    const int32_t dist = std::clamp(
        10 + (spec.missionId % 10) * 2 + (spec.missionId / 10),
        10,
        std::max(10, std::min(maxReachX, maxReachY)));

    TileCoord gate = heart;
    switch (spec.missionId % 4) {
        case 0: gate = {heart.x + dist, heart.y - dist / 2}; break;
        case 1: gate = {heart.x, heart.y - dist}; break;
        case 2: gate = {heart.x, std::min(cfg.height - 6, heart.y + dist)}; break;
        case 3: gate = {heart.x - dist, heart.y + dist / 2}; break;
    }
    gate.x = std::clamp(gate.x, 6, cfg.width - 7);
    gate.y = std::clamp(gate.y, 6, cfg.height - 7);

    // Ensure corridor from Heart -> Gate is diggable (only Empty/Dirt/OreVein/GoldSeam/Rubble are traversable/diggable)
    const std::vector<TileCoord> corridor = buildCorridorPath(heart, gate);
    for (const TileCoord& tc : corridor) {
        const Material mat = sim.grid().getMaterial(tc.x, tc.y);
        if (mat != Material::Empty && mat != Material::Dirt &&
            mat != Material::OreVein && mat != Material::GoldSeam && mat != Material::Rubble) {
            sim.grid().setMaterial(tc.x, tc.y, Material::Dirt);
        }
    }

    // Carve an extra 1-tile ring of Empty claimed floor around the starter 5x5 cavern for room building
    for (int32_t dy = -3; dy <= 3; ++dy) {
        for (int32_t dx = -3; dx <= 3; ++dx) {
            if (std::abs(dx) <= 2 && std::abs(dy) <= 2) continue;
            if (std::abs(dx) == 3 && std::abs(dy) == 3) continue;
            const int32_t rx = heart.x + dx;
            const int32_t ry = heart.y + dy;
            if (sim.grid().inBounds(rx, ry)) {
                const Material m = sim.grid().getMaterial(rx, ry);
                if (m != Material::Bedrock && m != Material::OreVein && m != Material::GoldSeam) {
                    sim.grid().setMaterial(rx, ry, Material::Empty);
                    sim.grid().setOwner(rx, ry, FactionId::Player);
                }
            }
        }
    }

    const bool hasBoss = !spec.bossId.empty() && spec.bossMaxHp > 0;
    TileCoord arenaMin{gate.x - 5, gate.y - 5};
    TileCoord arenaMax{gate.x + 5, gate.y + 5};
    arenaMin.x = std::clamp(arenaMin.x, 2, cfg.width - 3);
    arenaMin.y = std::clamp(arenaMin.y, 2, cfg.height - 3);
    arenaMax.x = std::clamp(arenaMax.x, 2, cfg.width - 3);
    arenaMax.y = std::clamp(arenaMax.y, 2, cfg.height - 3);

    if (hasBoss) {
        // Carve 3x3 boss arena around gate (still Neutral until claimed)
        for (int32_t dy = -1; dy <= 1; ++dy) {
            for (int32_t dx = -1; dx <= 1; ++dx) {
                const TileCoord ac{gate.x + dx, gate.y + dy};
                if (sim.grid().inBounds(ac.x, ac.y)) {
                    sim.grid().setMaterial(ac.x, ac.y, Material::Empty);
                    sim.grid().setOwner(ac.x, ac.y, FactionId::Neutral);
                }
            }
        }
        sim.configureBossEncounter(
            spec.missionId,
            spec.bossId,
            arenaMin,
            arenaMax,
            spec.bossMaxHp,
            std::max(1, spec.bossPhases),
            spec.disengageResetSec);
    }

    sim.setDungeonGate(gate);

    // Spawn mission guardian enemies via spawnDevEnemy along corridor flanks outside the 4-tile gate claim check
    static constexpr HostileRole kRoles[4] = {
        HostileRole::Soldier, HostileRole::Archer, HostileRole::Tank, HostileRole::Spellcaster
    };
    int32_t spawnedEnemies = 0;
    for (size_t idx = 4; idx < corridor.size() && spawnedEnemies < spec.enemyCount; ++idx) {
        const TileCoord c = corridor[idx];
        if (std::abs(c.x - gate.x) <= 4 && std::abs(c.y - gate.y) <= 4) continue;
        const TileCoord flank{std::clamp(c.x + ((spawnedEnemies % 2 == 0) ? 1 : -1), 2, cfg.width - 3), c.y};
        if (std::abs(flank.x - gate.x) <= 4 && std::abs(flank.y - gate.y) <= 4) continue;
        if (sim.grid().getMaterial(flank.x, flank.y) != Material::Empty) {
            sim.grid().setMaterial(flank.x, flank.y, Material::Empty);
        }
        if (sim.spawnDevEnemy(kRoles[spawnedEnemies % 4], flank)) {
            ++spawnedEnemies;
        }
    }

    // Track AI state
    bool midWaveTriggered = false;
    bool gateWaveTriggered = false;
    bool saveProbeDone = false;
    bool withdrawingFromBoss = false;
    double bossEngageTime = 0.0;
    double bossWithdrawTimer = 0.0;
    double lastBossOpeningAt = -100.0;
    double lastBossStrikeAt = -100.0;
    double lastTrainAt = 0.0;
    double lastWallAt = 0.0;
    double nextDecisionAt = 0.0;
    int32_t maxBossDmgObserved = 0;

    RoomId trainingRoomId = 0;

    auto findOwnedEmptyTiles = [&](int32_t needed) -> std::vector<TileCoord> {
        std::vector<TileCoord> tiles;
        for (int32_t r = 2; r <= 6 && static_cast<int32_t>(tiles.size()) < needed; ++r) {
            for (int32_t dy = -r; dy <= r && static_cast<int32_t>(tiles.size()) < needed; ++dy) {
                for (int32_t dx = -r; dx <= r && static_cast<int32_t>(tiles.size()) < needed; ++dx) {
                    const int32_t tx = heart.x + dx;
                    const int32_t ty = heart.y + dy;
                    if (std::abs(tx - heart.x) <= 1 && std::abs(ty - heart.y) <= 1) continue;
                    const CellState* c = sim.grid().getCell(tx, ty);
                    if (c && c->material == Material::Empty &&
                        c->owner == FactionId::Player && c->roomId == 0) {
                        tiles.push_back({tx, ty});
                    }
                }
            }
        }
        return tiles;
    };

    auto countRoomsOfType = [&](RoomType rt) -> int32_t {
        int32_t cnt = 0;
        for (const auto& [rid, r] : sim.rooms().allRooms()) {
            (void)rid;
            if (r.owner == FactionId::Player && r.type == rt) {
                cnt += static_cast<int32_t>(r.cells.size());
            }
        }
        return cnt;
    };

    const int32_t targetDelvers = (spec.missionId >= 40) ? 5 : 4;
    const int32_t desiredSupplyCap = std::clamp(6 + spec.missionId / 8, 6, 16);

    while (sim.outcome() == CampaignOutcome::InProgress && sim.simTimeSeconds() < maxSimSec) {
        sim.advanceTime(0.05); // Advances 0.05 * speed seconds per step (0.2s @ 4x)
        const double now = sim.simTimeSeconds();

        if (now >= nextDecisionAt) {
            nextDecisionAt = now + 1.0;

            // 1. Periodic SaveSerializer round-trip & invariant probe
            if (!saveProbeDone && now >= 15.0) {
                saveProbeDone = true;
                const SaveBlob snap = sim.saveSnapshot();
                CampaignSim probe(cfg);
                const bool loaded = probe.loadSnapshot(snap);
                invariantsOk = invariantsOk && loaded && probe.verifyInvariants() && sim.verifyInvariants();
            }

            // 2. Room Expansion (AnimalPen -> Treasury -> Stockpile -> Lair -> TrainingChamber)
            const int64_t availGold = sim.economy().getAvailable(ResourceType::Gold) / kMilliScale;
            const int64_t availStone = sim.economy().getAvailable(ResourceType::Stone) / kMilliScale;

            if (sim.maxCrewCapacity() < desiredSupplyCap && availGold >= 120 && availStone >= 50) {
                auto tiles = findOwnedEmptyTiles(2);
                if (!tiles.empty()) {
                    const int64_t n = static_cast<int64_t>(tiles.size());
                    sim.buildRoomWithCost(RoomType::AnimalPen, FactionId::Player, tiles,
                                          n * 60 * kMilliScale, n * 25 * kMilliScale);
                }
            } else if (countRoomsOfType(RoomType::Treasury) < 2 && availGold >= 100 && availStone >= 40) {
                auto tiles = findOwnedEmptyTiles(2);
                if (!tiles.empty()) {
                    const int64_t n = static_cast<int64_t>(tiles.size());
                    sim.buildRoomWithCost(RoomType::Treasury, FactionId::Player, tiles,
                                          n * 50 * kMilliScale, n * 20 * kMilliScale);
                }
            } else if (countRoomsOfType(RoomType::Stockpile) < 2 && availGold >= 80 && availStone >= 40) {
                auto tiles = findOwnedEmptyTiles(2);
                if (!tiles.empty()) {
                    const int64_t n = static_cast<int64_t>(tiles.size());
                    sim.buildRoomWithCost(RoomType::Stockpile, FactionId::Player, tiles,
                                          n * 40 * kMilliScale, n * 20 * kMilliScale);
                }
            } else if (countRoomsOfType(RoomType::Lair) < 2 && availGold >= 80 && availStone >= 40) {
                auto tiles = findOwnedEmptyTiles(2);
                if (!tiles.empty()) {
                    const int64_t n = static_cast<int64_t>(tiles.size());
                    sim.buildRoomWithCost(RoomType::Lair, FactionId::Player, tiles,
                                          n * 40 * kMilliScale, n * 20 * kMilliScale);
                }
            } else if (spec.missionId >= 5 && countRoomsOfType(RoomType::TrainingChamber) < 2 &&
                       availGold >= 160 && availStone >= 60) {
                auto tiles = findOwnedEmptyTiles(2);
                if (!tiles.empty()) {
                    const int64_t n = static_cast<int64_t>(tiles.size());
                    RoomId rid = sim.buildRoomWithCost(RoomType::TrainingChamber, FactionId::Player, tiles,
                                                       n * 80 * kMilliScale, n * 30 * kMilliScale);
                    if (rid != 0) trainingRoomId = rid;
                }
            }

            // 2.5 Tactical Bot: build Workshop (Forge), place Doors & Traps on portal approaches
            if (tacticalBot && !sim.hasWorkshop(FactionId::Player) && availGold >= 90 && availStone >= 30) {
                auto fTiles = findOwnedEmptyTiles(1);
                if (!fTiles.empty()) {
                    sim.buildRoomWithCost(RoomType::Forge, FactionId::Player, fTiles, 90 * kMilliScale, 30 * kMilliScale);
                }
            }
            if (tacticalBot && sim.hasWorkshop(FactionId::Player)) {
                if (availGold >= 100 && sim.economy().getAvailable(ResourceType::Ore) >= 40 * kMilliScale) {
                    const TileCoord dTile{heart.x, heart.y - 2};
                    if (!sim.doorAt(dTile) && sim.grid().getMaterial(dTile.x, dTile.y) == Material::Empty) {
                        sim.placeDoor(dTile, FactionId::Player);
                    }
                }
                if (availGold >= 80 && sim.economy().getAvailable(ResourceType::Ore) >= 30 * kMilliScale) {
                    const TileCoord tTile{heart.x + 2, heart.y};
                    if (!sim.trapAt(tTile) && sim.grid().getMaterial(tTile.x, tTile.y) == Material::Empty) {
                        sim.placeTrap(TrapKind::Spike, tTile, FactionId::Player);
                    }
                }
            }

            // Room upgrades when reserves are healthy
            if (availGold >= 550 && availStone >= 200) {
                for (const auto& [rid, r] : sim.rooms().allRooms()) {
                    if (r.owner == FactionId::Player && r.type != RoomType::DungeonHeart && r.level < 2) {
                        if (sim.upgradeRoom(rid)) break;
                    }
                }
            }

            // 3. Recruitment via Heart Spawn Queue
            int32_t delverCount = 0;
            for (const auto& [eid, c] : sim.creatures()) {
                (void)eid;
                if (c.owner() == FactionId::Player && c.isAlive() && !c.hasLeft() &&
                    c.species() == SpeciesId::Delver) {
                    ++delverCount;
                }
            }
            for (const auto& sq : sim.spawnQueue()) {
                if (sq.owner == FactionId::Player && sq.species == SpeciesId::Delver) {
                    ++delverCount;
                }
            }

            if (sim.activeCrewCount() + sim.queuedSpawnCount() < sim.maxCrewCapacity()) {
                SpeciesId hireSpecies = SpeciesId::IroncladBrute;
                if (delverCount < targetDelvers) {
                    hireSpecies = SpeciesId::Delver;
                } else if (tacticalBot) {
                    static constexpr SpeciesId kTacticalRoster[14] = {
                        SpeciesId::IroncladBrute, SpeciesId::VeinStalker, SpeciesId::GlyphScribe,
                        SpeciesId::CinderArbalest, SpeciesId::AshMarshal, SpeciesId::DeepSapper,
                        SpeciesId::Runesmith, SpeciesId::BlightAlchemist, SpeciesId::CryptWarden,
                        SpeciesId::HoundMaster, SpeciesId::VeilWeaver, SpeciesId::IronPionier,
                        SpeciesId::OmenSeer, SpeciesId::PyreExecutioner
                    };
                    const size_t idx = static_cast<size_t>((spec.missionId + sim.activeCrewCount() + sim.queuedSpawnCount()) % 14);
                    hireSpecies = kTacticalRoster[idx];
                } else if (spec.missionId >= 50 && availGold >= 390) {
                    hireSpecies = (spec.missionId % 20 == 0) ? SpeciesId::AshMarshal : SpeciesId::PyreExecutioner;
                } else if (spec.missionId >= 25 && availGold >= 340) {
                    hireSpecies = SpeciesId::CryptWarden;
                } else if (availGold >= 300) {
                    hireSpecies = SpeciesId::IroncladBrute;
                } else if (availGold >= 240) {
                    hireSpecies = SpeciesId::CinderArbalest;
                } else {
                    hireSpecies = SpeciesId::VeinStalker;
                }

                const FixedMilli costMilli = speciesHireCostGold(hireSpecies) * kMilliScale;
                if (sim.canQueueUnitSpawn(hireSpecies, FactionId::Player, costMilli)) {
                    sim.enqueueUnitSpawn(hireSpecies, FactionId::Player, costMilli);
                }
            }

            // 4. Training Chamber usage
            if (trainingRoomId != 0 && now - lastTrainAt >= 12.0) {
                lastTrainAt = now;
                const RoomInstance* tr = sim.rooms().getRoom(trainingRoomId);
                if (tr && tr->level >= 1) {
                    for (const auto& [eid, c] : sim.creatures()) {
                        if (c.owner() == FactionId::Player && c.isAlive() && !c.hasLeft() &&
                            c.species() != SpeciesId::Delver) {
                            sim.trainCreatureInRoom(eid, trainingRoomId);
                            break;
                        }
                    }
                }
            }

            // 5. Corridor Excavation & Gold Seam Harvesting
            int32_t queuedThisStep = 0;
            size_t claimedCount = 0;
            for (const TileCoord& tc : corridor) {
                const Material m = sim.grid().getMaterial(tc.x, tc.y);
                const FactionId own = sim.grid().getOwner(tc.x, tc.y);
                if (m == Material::Empty && own == FactionId::Player) {
                    ++claimedCount;
                    continue;
                }
                if (queuedThisStep < 3) {
                    if (sim.queueDigAndClaim(tc, CampaignSim::kDigPriority)) {
                        ++queuedThisStep;
                    }
                }
            }

            // Harvest nearby GoldSeam/OreVein if Gold is low
            if (availGold < 350 && queuedThisStep < 3) {
                for (int32_t dy = -10; dy <= 10 && queuedThisStep < 3; ++dy) {
                    for (int32_t dx = -10; dx <= 10 && queuedThisStep < 3; ++dx) {
                        const TileCoord gc{heart.x + dx, heart.y + dy};
                        if (!sim.grid().inBounds(gc.x, gc.y)) continue;
                        const Material gm = sim.grid().getMaterial(gc.x, gc.y);
                        if (gm == Material::GoldSeam || gm == Material::OreVein) {
                            if (sim.queueDigAndClaim(gc, CampaignSim::kDigPriority - 5)) {
                                ++queuedThisStep;
                            }
                        }
                    }
                }
            }

            // 6. Periodic 10-Stage Wall Fortify/Upgrade
            if (now - lastWallAt >= 25.0) {
                lastWallAt = now;
                for (int32_t dy = -6; dy <= 6; ++dy) {
                    bool upgraded = false;
                    for (int32_t dx = -6; dx <= 6; ++dx) {
                        const TileCoord wc{heart.x + dx, heart.y + dy};
                        const CellState* wcCell = sim.grid().getCell(wc.x, wc.y);
                        if (wcCell && wcCell->fortified && wcCell->owner == FactionId::Player &&
                            wcCell->wallLevel < 3) {
                            if (sim.queueWallUpgrade(wc)) {
                                upgraded = true;
                                break;
                            }
                        }
                    }
                    if (upgraded) break;
                }
            }

            // 7. Mission-scaled enemy wave pressure at corridor checkpoints
            const double progressRatio = corridor.empty()
                ? 0.0
                : static_cast<double>(claimedCount) / static_cast<double>(corridor.size());
            const int32_t baseBudget = static_cast<int32_t>(std::round(
                (10.0 + static_cast<double>(spec.enemyCount) * 3.0) * spec.raidPressure));
            if (!midWaveTriggered && progressRatio >= 0.45) {
                midWaveTriggered = true;
                sim.spawnTestRaid(EncounterKind::ScoutProbe, std::max(10, baseBudget / 2));
            }
            if (!gateWaveTriggered && progressRatio >= 0.85) {
                gateWaveTriggered = true;
                sim.spawnTestRaid(
                    hasBoss ? EncounterKind::SiegeBoss : EncounterKind::TreasuryRaid,
                    std::max(12, baseBudget));
            }

            // 8. Boss Encounter Tactical Loop
            if (hasBoss && !sim.bossEncounter().gateUnlocked) {
                bool hasArenaTile = false;
                TileCoord attackerTile{0, 0};
                for (int32_t y = arenaMin.y; y <= arenaMax.y && !hasArenaTile; ++y) {
                    for (int32_t x = arenaMin.x; x <= arenaMax.x; ++x) {
                        if (sim.grid().getMaterial(x, y) == Material::Empty &&
                            sim.grid().getOwner(x, y) == FactionId::Player) {
                            attackerTile = {x, y};
                            hasArenaTile = true;
                            break;
                        }
                    }
                }

                if (hasArenaTile) {
                    // Compute squad combat power & average HP%
                    int32_t squadCombat = 0;
                    double hpSum = 0.0;
                    double maxHpSum = 0.0;
                    int32_t combatUnits = 0;
                    for (const auto& [eid, c] : sim.creatures()) {
                        (void)eid;
                        if (c.owner() == FactionId::Player && c.isAlive() && !c.hasLeft()) {
                            const bool isWorker = (c.species() == SpeciesId::Delver);
                            squadCombat += isWorker ? std::max(1, c.stats().combat / 2) : c.stats().combat;
                            if (!isWorker) {
                                ++combatUnits;
                                hpSum += static_cast<double>(c.stats().hp);
                                maxHpSum += static_cast<double>(c.stats().maxHp);
                            }
                        }
                    }
                    const double avgHpRatio = (maxHpSum > 0.0) ? (hpSum / maxHpSum) : 1.0;

                    if (withdrawingFromBoss) {
                        bossWithdrawTimer += 1.0;
                        // Re-engage before disengageResetSec expires
                        if (bossWithdrawTimer >= std::min(2.5, static_cast<double>(spec.disengageResetSec) * 0.5)) {
                            withdrawingFromBoss = false;
                            bossWithdrawTimer = 0.0;
                            sim.engageBoss(attackerTile);
                        }
                    } else if (combatUnits >= 1 || squadCombat >= 20) {
                        if (sim.bossEncounter().state == BossEncounterState::Idle ||
                            sim.bossEncounter().state == BossEncounterState::Disengaging) {
                            sim.engageBoss(attackerTile);
                            bossEngageTime = now;
                        }
                        if (avgHpRatio < 0.35 && sim.bossEncounter().hp > 0) {
                            sim.withdrawFromBossArena();
                            withdrawingFromBoss = true;
                            bossWithdrawTimer = 0.0;
                        } else {
                            if (tacticalBot) {
                                for (const auto& node : sim.bossEncounter().arenaNodes) {
                                    if (node.active) {
                                        sim.interactBossArenaNode(node.id, attackerTile);
                                    }
                                }
                            }
                            if (now - lastBossOpeningAt >= 8.0 && (now - bossEngageTime) >= 3.0) {
                                if (sim.triggerBossOpening(spec.openingDamageRatio, spec.vulnWindowSec)) {
                                    lastBossOpeningAt = now;
                                    // Boss phase retaliation wave
                                    if (sim.bossEncounter().hp > 0 && sim.activeRaiders().empty()) {
                                        sim.spawnTestRaid(EncounterKind::NetherBreach, std::max(15, baseBudget / 2));
                                    }
                                }
                            }
                            if (now - lastBossStrikeAt >= 1.0 && squadCombat > 0 && sim.bossEncounter().hp > 0) {
                                lastBossStrikeAt = now;
                                sim.damageBoss(squadCombat, attackerTile);
                            }
                        }
                    }
                    maxBossDmgObserved = std::max(maxBossDmgObserved, spec.bossMaxHp - sim.bossEncounter().hp);
                }
            }

            // 9. Attempt to claim Dungeon Gate once owned and boss unlocked
            if (sim.grid().getOwner(gate.x, gate.y) == FactionId::Player &&
                (!hasBoss || sim.bossEncounter().gateUnlocked)) {
                sim.claimDungeonGate(gate);
            }
        }
    }

    invariantsOk = invariantsOk && sim.verifyInvariants();

    const auto wallEnd = std::chrono::steady_clock::now();
    const double wallMs = std::chrono::duration<double, std::milli>(wallEnd - wallStart).count();

    MissionResult res;
    res.missionId = spec.missionId;
    res.biome = spec.biome;
    res.bossId = spec.bossId;
    if (sim.outcome() == CampaignOutcome::Victory) {
        res.outcome = "Victory";
    } else if (sim.outcome() == CampaignOutcome::Defeat) {
        res.outcome = "Defeat";
    } else {
        res.outcome = "Timeout";
    }
    res.simSeconds = sim.simTimeSeconds();
    res.wallMs = wallMs;
    res.finalCrewCount = sim.activeCrewCount();
    res.finalGold = sim.economy().getBalance(ResourceType::Gold) / kMilliScale;
    res.finalFood = sim.economy().getBalance(ResourceType::Food) / kMilliScale;
    res.finalHeartHp = sim.dungeonHeartHP();
    res.raidsSurvived = sim.objectives().raidWavesRepelled;
    if (hasBoss) {
        res.bossDamageDealt = std::max(maxBossDmgObserved, spec.bossMaxHp - sim.bossEncounter().hp);
        res.bossDefeated = (sim.bossEncounter().state == BossEncounterState::Defeated);
    }
    res.gateClaimed = sim.isDungeonGateClaimed();
    res.invariantsOk = invariantsOk;
    return res;
}

void writeReportJson(std::ostream& os, const std::vector<MissionResult>& results,
                     int32_t speed, double maxSimSec, uint64_t seed) {
    int32_t victories = 0, defeats = 0, timeouts = 0, bossesDefeated = 0, totalBosses = 0, gatesClaimed = 0;
    bool allInv = true;
    double totalSim = 0.0, totalWall = 0.0;
    for (const auto& r : results) {
        if (r.outcome == "Victory") ++victories;
        else if (r.outcome == "Defeat") ++defeats;
        else ++timeouts;
        if (!r.bossId.empty()) {
            ++totalBosses;
            if (r.bossDefeated) ++bossesDefeated;
        }
        if (r.gateClaimed) ++gatesClaimed;
        if (!r.invariantsOk) allInv = false;
        totalSim += r.simSeconds;
        totalWall += r.wallMs;
    }

    os << std::fixed << std::setprecision(2);
    os << "{\n";
    os << "  \"speed\": " << speed << ",\n";
    os << "  \"maxSimSeconds\": " << maxSimSec << ",\n";
    os << "  \"seed\": " << seed << ",\n";
    os << "  \"totalMissions\": " << results.size() << ",\n";
    os << "  \"victories\": " << victories << ",\n";
    os << "  \"defeats\": " << defeats << ",\n";
    os << "  \"timeouts\": " << timeouts << ",\n";
    os << "  \"totalBosses\": " << totalBosses << ",\n";
    os << "  \"bossesDefeated\": " << bossesDefeated << ",\n";
    os << "  \"gatesClaimed\": " << gatesClaimed << ",\n";
    os << "  \"invariantsAllOk\": " << (allInv ? "true" : "false") << ",\n";
    os << "  \"totalSimSeconds\": " << totalSim << ",\n";
    os << "  \"totalWallMs\": " << totalWall << ",\n";
    os << "  \"missions\": [\n";
    for (size_t i = 0; i < results.size(); ++i) {
        const auto& r = results[i];
        os << "    {"
           << "\"missionId\": " << r.missionId << ", "
           << "\"biome\": \"" << jsonEscape(r.biome) << "\", "
           << "\"bossId\": " << (r.bossId.empty() ? "null" : ("\"" + jsonEscape(r.bossId) + "\"")) << ", "
           << "\"outcome\": \"" << jsonEscape(r.outcome) << "\", "
           << "\"simSeconds\": " << r.simSeconds << ", "
           << "\"wallMs\": " << r.wallMs << ", "
           << "\"finalCrewCount\": " << r.finalCrewCount << ", "
           << "\"finalGold\": " << r.finalGold << ", "
           << "\"finalFood\": " << r.finalFood << ", "
           << "\"finalHeartHp\": " << r.finalHeartHp << ", "
           << "\"raidsSurvived\": " << r.raidsSurvived << ", "
           << "\"bossDamageDealt\": " << r.bossDamageDealt << ", "
           << "\"bossDefeated\": " << (r.bossDefeated ? "true" : "false") << ", "
           << "\"gateClaimed\": " << (r.gateClaimed ? "true" : "false") << ", "
           << "\"invariantsOk\": " << (r.invariantsOk ? "true" : "false")
           << "}";
        if (i + 1 < results.size()) os << ",";
        os << "\n";
    }
    os << "  ]\n";
    os << "}\n";
}

} // namespace

int main(int argc, char** argv) {
    std::string specPath;
    std::string outPath;
    int32_t speed = 4;
    double maxSimSec = 600.0;
    int32_t maxMissions = 100;
    uint64_t seed = 20261227ULL;
    bool tacticalBot = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--bot" && i + 1 < argc) {
            std::string b = argv[++i];
            tacticalBot = (b == "tactical");
        } else if (arg == "--spec" && i + 1 < argc) {
            specPath = argv[++i];
        } else if (arg == "--out" && i + 1 < argc) {
            outPath = argv[++i];
        } else if (arg == "--speed" && i + 1 < argc) {
            const int32_t parsed = std::stoi(argv[++i]);
            if (parsed == 1 || parsed == 2 || parsed == 4) speed = parsed;
        } else if (arg == "--max-sim-sec" && i + 1 < argc) {
            maxSimSec = std::max(10.0, std::stod(argv[++i]));
        } else if (arg == "--max-missions" && i + 1 < argc) {
            maxMissions = std::clamp(std::stoi(argv[++i]), 1, 100);
        } else if (arg == "--seed" && i + 1 < argc) {
            seed = std::stoull(argv[++i]);
        }
    }

    try {
        std::vector<MissionSpec> specs = specPath.empty()
            ? buildDefaultSpecs(maxMissions)
            : loadSpecsFromFile(specPath, maxMissions);

        std::vector<MissionResult> results;
        results.reserve(specs.size());
        for (const auto& spec : specs) {
            results.push_back(runSingleMission(spec, speed, maxSimSec, seed, tacticalBot));
        }

        if (!outPath.empty()) {
            std::ofstream ofs(outPath);
            if (!ofs) {
                std::cerr << "Failed to write output file: " << outPath << "\n";
                return 1;
            }
            writeReportJson(ofs, results, speed, maxSimSec, seed);
        } else {
            writeReportJson(std::cout, results, speed, maxSimSec, seed);
        }
    } catch (const std::exception& ex) {
        std::cerr << "playthrough_soak_harness error: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
