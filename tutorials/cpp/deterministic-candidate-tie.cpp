#include <array>
#include <cstddef>
#include <cstdint>

namespace alverit {

enum class PickStatus : std::uint8_t {
    ok = 0,
    invalid_count,
    negative_eligible_cost,
    no_eligible
};

// Deterministic bounded selection over caller-owned fixed arrays.
// Rules:
// 1) count must be in [1, 8]
// 2) every eligible candidate within count must have nonnegative cost
// 3) pick the smallest eligible cost; ties break by lowest caller index
// 4) on any refusal, out_index/out_cost remain unchanged
PickStatus pick_smallest_eligible_cost(
    const std::array<std::int32_t, 8>& costs,
    const std::array<bool, 8>& eligible,
    std::size_t count,
    std::uint8_t& out_index,
    std::int32_t& out_cost) {
    if (count == 0U || count > costs.size()) {
        return PickStatus::invalid_count;
    }

    bool found = false;
    std::uint8_t best_index = 0U;
    std::int32_t best_cost = 0;

    for (std::size_t i = 0; i < count; ++i) {
        if (!eligible[i]) {
            continue;
        }

        const std::int32_t c = costs[i];
        if (c < 0) {
            return PickStatus::negative_eligible_cost;
        }

        if (!found || c < best_cost) {
            found = true;
            best_index = static_cast<std::uint8_t>(i);
            best_cost = c;
        }
        // Tie case: c == best_cost keeps earlier index (deterministic).
    }

    if (!found) {
        return PickStatus::no_eligible;
    }

    out_index = best_index;
    out_cost = best_cost;
    return PickStatus::ok;
}

}  // namespace alverit

int main() {
    using alverit::PickStatus;

    // Baseline pick.
    {
        const std::array<std::int32_t, 8> costs{{7, 4, 9, 1, 5, 6, 8, 3}};
        const std::array<bool, 8> eligible{{false, true, true, true, false, false, false, false}};
        std::uint8_t out_index = 99U;
        std::int32_t out_cost = 123456;
        const PickStatus st = alverit::pick_smallest_eligible_cost(costs, eligible, 8U, out_index, out_cost);
        if (st != PickStatus::ok) return 1;
        if (out_index != 3U) return 2;
        if (out_cost != 1) return 3;
    }

    // Deterministic tie break: same minimum cost -> lowest index wins.
    {
        const std::array<std::int32_t, 8> costs{{10, 2, 8, 2, 11, 12, 13, 14}};
        const std::array<bool, 8> eligible{{false, true, false, true, false, false, false, false}};
        std::uint8_t out_index = 77U;
        std::int32_t out_cost = 888;
        const PickStatus st = alverit::pick_smallest_eligible_cost(costs, eligible, 8U, out_index, out_cost);
        if (st != PickStatus::ok) return 4;
        if (out_index != 1U) return 5;
        if (out_cost != 2) return 6;
    }

    // Invalid count: zero -> refusal, output unchanged.
    {
        const std::array<std::int32_t, 8> costs{{1, 2, 3, 4, 5, 6, 7, 8}};
        const std::array<bool, 8> eligible{{true, true, true, true, true, true, true, true}};
        std::uint8_t out_index = 9U;
        std::int32_t out_cost = 90;
        const PickStatus st = alverit::pick_smallest_eligible_cost(costs, eligible, 0U, out_index, out_cost);
        if (st != PickStatus::invalid_count) return 7;
        if (out_index != 9U) return 8;
        if (out_cost != 90) return 9;
    }

    // Invalid count: above bound -> refusal, output unchanged.
    {
        const std::array<std::int32_t, 8> costs{{1, 2, 3, 4, 5, 6, 7, 8}};
        const std::array<bool, 8> eligible{{true, true, true, true, true, true, true, true}};
        std::uint8_t out_index = 6U;
        std::int32_t out_cost = 60;
        const PickStatus st = alverit::pick_smallest_eligible_cost(costs, eligible, 9U, out_index, out_cost);
        if (st != PickStatus::invalid_count) return 10;
        if (out_index != 6U) return 11;
        if (out_cost != 60) return 12;
    }

    // Negative eligible cost -> explicit refusal, output unchanged.
    {
        const std::array<std::int32_t, 8> costs{{5, -1, 2, 3, 4, 7, 8, 9}};
        const std::array<bool, 8> eligible{{false, true, true, false, false, false, false, false}};
        std::uint8_t out_index = 4U;
        std::int32_t out_cost = 44;
        const PickStatus st = alverit::pick_smallest_eligible_cost(costs, eligible, 8U, out_index, out_cost);
        if (st != PickStatus::negative_eligible_cost) return 13;
        if (out_index != 4U) return 14;
        if (out_cost != 44) return 15;
    }

    // No eligible candidates -> explicit refusal, output unchanged.
    {
        const std::array<std::int32_t, 8> costs{{5, 1, 2, 3, 4, 7, 8, 9}};
        const std::array<bool, 8> eligible{{false, false, false, false, false, false, false, false}};
        std::uint8_t out_index = 5U;
        std::int32_t out_cost = 55;
        const PickStatus st = alverit::pick_smallest_eligible_cost(costs, eligible, 8U, out_index, out_cost);
        if (st != PickStatus::no_eligible) return 16;
        if (out_index != 5U) return 17;
        if (out_cost != 55) return 18;
    }

    // Bound behavior: only first count entries are considered.
    {
        const std::array<std::int32_t, 8> costs{{9, 8, 7, 6, 5, 0, 0, 0}};
        const std::array<bool, 8> eligible{{true, true, true, true, true, true, true, true}};
        std::uint8_t out_index = 1U;
        std::int32_t out_cost = 100;
        const PickStatus st = alverit::pick_smallest_eligible_cost(costs, eligible, 5U, out_index, out_cost);
        if (st != PickStatus::ok) return 19;
        if (out_index != 4U) return 20;
        if (out_cost != 5) return 21;
    }

    return 0;
}
