#pragma once
#include <cstdint>

namespace devil::core {

// Deterministic SplitMix64 stream — fast, zero global state, serializable.
class DeterministicRng {
public:
    explicit DeterministicRng(uint64_t seed = 0) noexcept : state_(seed) {}

    uint64_t nextU64() noexcept {
        uint64_t z = (state_ += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }

    int32_t rangeInt(int32_t minInclusive, int32_t maxInclusive) noexcept {
        if (maxInclusive <= minInclusive) return minInclusive;
        uint64_t span = static_cast<uint64_t>(maxInclusive - minInclusive) + 1ULL;
        return minInclusive + static_cast<int32_t>(nextU64() % span);
    }

    double nextUnitDouble() noexcept {
        return static_cast<double>(nextU64() >> 11) * (1.0 / 9007199254740992.0);
    }

    uint64_t state() const noexcept { return state_; }
    void setState(uint64_t s) noexcept { state_ = s; }

    static uint64_t deriveStreamSeed(uint64_t masterSeed, uint64_t streamTag) noexcept {
        DeterministicRng mixer(masterSeed ^ (streamTag * 0xD1B54A32D192ED03ULL));
        return mixer.nextU64();
    }

private:
    uint64_t state_;
};

namespace rng_streams {
constexpr uint64_t kWorldGen   = 1;
constexpr uint64_t kAiChoice   = 2;
constexpr uint64_t kLoot       = 3;
constexpr uint64_t kEncounter  = 4;
constexpr uint64_t kDecoration = 5;
} // namespace rng_streams

} // namespace devil::core
