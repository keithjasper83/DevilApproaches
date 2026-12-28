#pragma once
#include "Core/CoreTypes.hpp"
#include "Core/DeterministicRng.hpp"
#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace devil::core {

enum class RosterSortColumn : uint8_t {
    Id = 0,
    Name,
    Species,
    Role,
    Level,
    Hp,
    Morale,
    Hunger,
    Status
};

enum class RosterSortOrder : uint8_t {
    Ascending = 0,
    Descending
};

struct DEVILCORE_API RosterRow {
    EntityId id = 0;
    std::string name;
    SpeciesId species = SpeciesId::Delver;
    int32_t level = 1;
    int32_t hp = 0;
    int32_t maxHp = 0;
    int32_t morale = 75;
    int32_t hunger = 0;
    bool isAlive = true;
    bool hasLeft = false;
    bool isWorking = false;
    int32_t loyalty = 75;
    int32_t fatigue = 0;
};

namespace RosterUtils {

using devil::core::RosterSortColumn;
using devil::core::RosterSortOrder;
using devil::core::RosterRow;

DEVILCORE_API std::vector<RosterRow> sortRoster(
    std::vector<RosterRow> rows,
    RosterSortColumn col,
    RosterSortOrder order);

DEVILCORE_API std::string generateGothicName(
    DeterministicRng& rng,
    SpeciesId species,
    const std::set<std::string>& usedNames = {});

DEVILCORE_API const char* speciesDisplayName(SpeciesId species) noexcept;
DEVILCORE_API const char* speciesRoleName(SpeciesId species) noexcept;
DEVILCORE_API const char* roomDisplayName(RoomType type) noexcept;
DEVILCORE_API const char* rosterStatusLabel(const RosterRow& row) noexcept;
DEVILCORE_API float speciesFoodPerMin(SpeciesId species) noexcept;
DEVILCORE_API float speciesSpawnDurationSec(SpeciesId species) noexcept;

DEVILCORE_API const std::vector<SpeciesId>& allHireableSpecies() noexcept;
DEVILCORE_API const std::vector<RoomType>& allRoomTypes() noexcept;

} // namespace RosterUtils

using RosterUtils::sortRoster;
using RosterUtils::generateGothicName;
using RosterUtils::speciesDisplayName;
using RosterUtils::speciesRoleName;
using RosterUtils::roomDisplayName;
using RosterUtils::rosterStatusLabel;
using RosterUtils::speciesFoodPerMin;
using RosterUtils::speciesSpawnDurationSec;
using RosterUtils::allHireableSpecies;
using RosterUtils::allRoomTypes;

} // namespace devil::core
