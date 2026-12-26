#include "Core/SaveSerializer.hpp"
#include <cstring>

namespace devil::core {

namespace {
template <typename T>
void appendPOD(std::vector<uint8_t>& buf, const T& val) {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(&val);
    buf.insert(buf.end(), p, p + sizeof(T));
}

template <typename T>
bool readPOD(const std::vector<uint8_t>& buf, size_t& offset, T& out) {
    if (offset + sizeof(T) > buf.size()) return false;
    std::memcpy(&out, buf.data() + offset, sizeof(T));
    offset += sizeof(T);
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
    const EncounterDirector& director) {
    SaveBlob blob;
    std::vector<uint8_t>& p = blob.payload;

    appendPOD(p, masterSeed);
    appendPOD(p, simTimeSec);
    int32_t w = grid.width();
    int32_t h = grid.height();
    int32_t ts = grid.tileSizeCm();
    appendPOD(p, w);
    appendPOD(p, h);
    appendPOD(p, ts);

    for (int32_t y = 0; y < h; ++y) {
        for (int32_t x = 0; x < w; ++x) {
            const CellState* c = grid.getCell(x, y);
            appendPOD(p, c->material);
            appendPOD(p, c->owner);
            appendPOD(p, c->roomId);
            appendPOD(p, c->reserve);
        }
    }

    for (size_t i = 0; i < static_cast<size_t>(ResourceType::Count); ++i) {
        auto rt = static_cast<ResourceType>(i);
        FixedMilli bal = economy.getBalance(rt);
        FixedMilli cap = economy.getCapacity(rt);
        appendPOD(p, bal);
        appendPOD(p, cap);
    }

    uint64_t encRng = director.rngState();
    appendPOD(p, encRng);

    blob.checksum = fnv1a64(p);
    return blob;
}

bool SaveSerializer::deserializeSnapshot(
    const SaveBlob& blob,
    uint64_t& outMasterSeed,
    double& outSimTimeSec,
    WorldGrid& outGrid,
    Economy& outEconomy,
    EncounterDirector& outDirector) {
    if (blob.magic != 0x44415631 || blob.version != 1) return false;
    if (fnv1a64(blob.payload) != blob.checksum) return false;

    size_t offset = 0;
    const auto& p = blob.payload;
    if (!readPOD(p, offset, outMasterSeed)) return false;
    if (!readPOD(p, offset, outSimTimeSec)) return false;

    int32_t w = 0, h = 0, ts = 0;
    if (!readPOD(p, offset, w) || !readPOD(p, offset, h) || !readPOD(p, offset, ts)) return false;
    if (w <= 0 || h <= 0 || ts <= 0) return false;

    outGrid = WorldGrid(w, h, ts);
    for (int32_t y = 0; y < h; ++y) {
        for (int32_t x = 0; x < w; ++x) {
            Material m{};
            FactionId f{};
            RoomId rid{};
            int32_t res{};
            if (!readPOD(p, offset, m) || !readPOD(p, offset, f) ||
                !readPOD(p, offset, rid) || !readPOD(p, offset, res)) return false;
            outGrid.setMaterial(x, y, m);
            outGrid.setOwner(x, y, f);
            outGrid.setRoomId(x, y, rid);
        }
    }

    outEconomy = Economy{};
    for (size_t i = 0; i < static_cast<size_t>(ResourceType::Count); ++i) {
        FixedMilli bal = 0, cap = 0;
        if (!readPOD(p, offset, bal) || !readPOD(p, offset, cap)) return false;
        auto rt = static_cast<ResourceType>(i);
        outEconomy.setCapacity(rt, cap);
        outEconomy.add(rt, bal);
    }

    uint64_t encRng = 0;
    if (!readPOD(p, offset, encRng)) return false;
    outDirector = EncounterDirector(outMasterSeed);
    outDirector.setRngState(encRng);

    return offset == p.size() && outEconomy.verifyInvariants();
}

} // namespace devil::core
