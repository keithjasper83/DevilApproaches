#pragma once
#include "Core/CoreTypes.hpp"
#include <array>
#include <map>

namespace devil::core {

struct Reservation {
    ReservationId id = 0;
    ResourceType type = ResourceType::Gold;
    FixedMilli amount = 0;
};

class DEVILCORE_API Economy {
public:
    Economy();

    void setCapacity(ResourceType type, FixedMilli cap); // < 0 means uncapped
    FixedMilli getCapacity(ResourceType type) const noexcept;
    FixedMilli getBalance(ResourceType type) const noexcept;
    FixedMilli getReserved(ResourceType type) const noexcept;
    FixedMilli getAvailable(ResourceType type) const noexcept;

    // Adds resource respecting capacity; returns actual amount added.
    FixedMilli add(ResourceType type, FixedMilli amount);
    // Atomic immediate spend; fails cleanly if amount < 0 or > available.
    bool spend(ResourceType type, FixedMilli amount);

    // Reservation API (prevents double-spend across concurrent jobs)
    ReservationId reserve(ResourceType type, FixedMilli amount); // returns 0 on failure
    bool commitReservation(ReservationId id);
    bool cancelReservation(ReservationId id);

    // Atomic batch spend (all-or-nothing)
    bool spendBatch(const std::map<ResourceType, FixedMilli>& costs);

    // Invariant check for tests & save/load validation
    bool verifyInvariants() const noexcept;

    const std::map<ReservationId, Reservation>& reservations() const noexcept { return reservations_; }

private:
    static constexpr size_t kCount = static_cast<size_t>(ResourceType::Count);
    std::array<FixedMilli, kCount> balances_{};
    std::array<FixedMilli, kCount> reserved_{};
    std::array<FixedMilli, kCount> capacities_{};
    std::map<ReservationId, Reservation> reservations_;
    ReservationId nextReservationId_ = 1;
};

} // namespace devil::core
