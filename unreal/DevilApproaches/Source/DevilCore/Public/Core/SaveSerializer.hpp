#pragma once
#include "Core/WorldGrid.hpp"
#include "Core/Economy.hpp"
#include "Core/RoomGraph.hpp"
#include "Core/EncounterDirector.hpp"
#include <cstdint>
#include <vector>

namespace devil::core {

struct SaveBlob {
    uint32_t magic = 0x44415631; // "DAV1"
    uint32_t version = 1;
    uint64_t checksum = 0;
    std::vector<uint8_t> payload;
};

class SaveSerializer {
public:
    static uint64_t fnv1a64(const std::vector<uint8_t>& data) noexcept;

    static SaveBlob serializeSnapshot(
        uint64_t masterSeed,
        double simTimeSec,
        const WorldGrid& grid,
        const Economy& economy,
        const EncounterDirector& director);

    static bool deserializeSnapshot(
        const SaveBlob& blob,
        uint64_t& outMasterSeed,
        double& outSimTimeSec,
        WorldGrid& outGrid,
        Economy& outEconomy,
        EncounterDirector& outDirector);
};

} // namespace devil::core
