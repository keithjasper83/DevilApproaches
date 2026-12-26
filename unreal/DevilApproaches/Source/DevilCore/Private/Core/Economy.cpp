#include "Core/Economy.hpp"
#include <algorithm>

namespace devil::core {

Economy::Economy() {
    capacities_[static_cast<size_t>(ResourceType::Gold)]          = 5000 * kMilliScale;
    capacities_[static_cast<size_t>(ResourceType::Stone)]         = 2000 * kMilliScale;
    capacities_[static_cast<size_t>(ResourceType::Ore)]           = 1000 * kMilliScale;
    capacities_[static_cast<size_t>(ResourceType::FungalTimber)]  = 1000 * kMilliScale;
    capacities_[static_cast<size_t>(ResourceType::Food)]          = 800 * kMilliScale;
    capacities_[static_cast<size_t>(ResourceType::Water)]         = 800 * kMilliScale;
    capacities_[static_cast<size_t>(ResourceType::ArcaneEssence)] = 400 * kMilliScale;
    capacities_[static_cast<size_t>(ResourceType::Knowledge)]     = -1; // uncapped
}

void Economy::setCapacity(ResourceType type, FixedMilli cap) {
    const size_t i = static_cast<size_t>(type);
    capacities_[i] = cap;
    if (cap >= 0 && balances_[i] > cap) {
        balances_[i] = cap;
        if (reserved_[i] > balances_[i]) reserved_[i] = balances_[i];
    }
}

FixedMilli Economy::getCapacity(ResourceType type) const noexcept {
    return capacities_[static_cast<size_t>(type)];
}

FixedMilli Economy::getBalance(ResourceType type) const noexcept {
    return balances_[static_cast<size_t>(type)];
}

FixedMilli Economy::getReserved(ResourceType type) const noexcept {
    return reserved_[static_cast<size_t>(type)];
}

FixedMilli Economy::getAvailable(ResourceType type) const noexcept {
    const size_t i = static_cast<size_t>(type);
    return balances_[i] - reserved_[i];
}

FixedMilli Economy::add(ResourceType type, FixedMilli amount) {
    if (amount <= 0) return 0;
    const size_t i = static_cast<size_t>(type);
    FixedMilli space = (capacities_[i] < 0) ? amount : std::max<FixedMilli>(0, capacities_[i] - balances_[i]);
    FixedMilli added = std::min(amount, space);
    balances_[i] += added;
    return added;
}

bool Economy::spend(ResourceType type, FixedMilli amount) {
    if (amount < 0) return false;
    const size_t i = static_cast<size_t>(type);
    if (balances_[i] - reserved_[i] < amount) return false;
    balances_[i] -= amount;
    return true;
}

ReservationId Economy::reserve(ResourceType type, FixedMilli amount) {
    if (amount <= 0) return 0;
    const size_t i = static_cast<size_t>(type);
    if (balances_[i] - reserved_[i] < amount) return 0;
    reserved_[i] += amount;
    ReservationId id = nextReservationId_++;
    reservations_[id] = Reservation{id, type, amount};
    return id;
}

bool Economy::commitReservation(ReservationId id) {
    auto it = reservations_.find(id);
    if (it == reservations_.end()) return false;
    const Reservation res = it->second;
    const size_t i = static_cast<size_t>(res.type);
    if (reserved_[i] < res.amount || balances_[i] < res.amount) return false;
    reserved_[i] -= res.amount;
    balances_[i] -= res.amount;
    reservations_.erase(it);
    return true;
}

bool Economy::cancelReservation(ReservationId id) {
    auto it = reservations_.find(id);
    if (it == reservations_.end()) return false;
    const Reservation res = it->second;
    const size_t i = static_cast<size_t>(res.type);
    reserved_[i] -= res.amount;
    if (reserved_[i] < 0) reserved_[i] = 0;
    reservations_.erase(it);
    return true;
}

bool Economy::spendBatch(const std::map<ResourceType, FixedMilli>& costs) {
    for (const auto& [type, amt] : costs) {
        if (amt < 0 || getAvailable(type) < amt) return false;
    }
    for (const auto& [type, amt] : costs) {
        balances_[static_cast<size_t>(type)] -= amt;
    }
    return true;
}

bool Economy::verifyInvariants() const noexcept {
    std::array<FixedMilli, kCount> sumRes{};
    for (const auto& [id, res] : reservations_) {
        if (res.amount <= 0) return false;
        sumRes[static_cast<size_t>(res.type)] += res.amount;
    }
    for (size_t i = 0; i < kCount; ++i) {
        if (balances_[i] < 0 || reserved_[i] < 0) return false;
        if (reserved_[i] > balances_[i]) return false;
        if (sumRes[i] != reserved_[i]) return false;
        if (capacities_[i] >= 0 && balances_[i] > capacities_[i]) return false;
    }
    return true;
}

} // namespace devil::core
