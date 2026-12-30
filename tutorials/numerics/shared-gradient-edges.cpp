// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Patrick W. McMahon
// Synthetic scalar adjoints, not a tensor engine or a complete autodiff tape.
#include <array>
#include <cmath>
#include <cfenv>
#include <cstddef>
#include <iostream>
#include <limits>

namespace example {
static_assert(std::numeric_limits<float>::is_iec559 &&
              std::numeric_limits<float>::radix == 2 &&
              std::numeric_limits<float>::digits == 24, "example requires IEEE binary32");
constexpr std::size_t max_nodes = 16;
constexpr std::size_t max_edges = 64;
struct Edge { std::size_t parent; float contribution; };
using Adjoints = std::array<float, max_nodes>;
enum class Status { ok, invalid_count, invalid_parent, nonfinite, overflow, unsupported_rounding };

// The caller already owns a graph and computes contributions from its VJPs.
// Apply each contribution in the supplied deterministic edge order. Even when
// two edges reference one parent, each contribution is independent. The
// destination is published only after every checked addition succeeds.
Status accumulate_edges(Adjoints& destination, std::size_t active_nodes,
                        const Edge* edges, std::size_t edge_count) noexcept {
    if (active_nodes > max_nodes || edge_count > max_edges ||
        (edge_count != 0 && edges == nullptr)) return Status::invalid_count;
    if (std::fegetround() != FE_TONEAREST) return Status::unsupported_rounding;
    auto next = destination;
    for (std::size_t i = 0; i < active_nodes; ++i) {
        if (!std::isfinite(next[i])) return Status::nonfinite;
    }
    const double max = static_cast<double>(std::numeric_limits<float>::max());
    for (std::size_t i = 0; i < edge_count; ++i) {
        const Edge& edge = edges[i];
        if (edge.parent >= active_nodes) return Status::invalid_parent;
        if (!std::isfinite(edge.contribution)) return Status::nonfinite;
        const double wide = static_cast<double>(next[edge.parent]) + edge.contribution;
        if (!std::isfinite(wide) || wide < -max || wide > max) return Status::overflow;
        next[edge.parent] = static_cast<float>(wide);
    }
    destination = next;
    return Status::ok;
}
} // namespace example

int main() {
    using namespace example;
    int checks = 0;
    auto check = [&](bool pass, const char* name) {
        if (!pass) { std::cerr << "FAIL " << name << '\n'; return false; }
        ++checks; return true;
    };
    Adjoints g{};
    g[1] = 2.0F; g[15] = 81.0F;
    const Edge shared[]{{1, 3.0F}, {2, -2.0F}, {1, 4.0F}, {1, -1.0F}};
    if (!check(accumulate_edges(g, 3, shared, 4) == Status::ok, "shared status")) return 1;
    if (!check(g[1] == 8.0F && g[2] == -2.0F && g[0] == 0.0F && g[15] == 81.0F, "all edges accumulate")) return 1;
    const auto checkpoint = g;
    const Edge bad[]{{1, 9.0F}, {3, 1.0F}};
    if (!check(accumulate_edges(g, 3, bad, 2) == Status::invalid_parent && g == checkpoint, "late bad node rollback")) return 1;
    const Edge nonfinite[]{{1, 9.0F}, {2, std::numeric_limits<float>::infinity()}};
    if (!check(accumulate_edges(g, 3, nonfinite, 2) == Status::nonfinite && g == checkpoint, "late nonfinite rollback")) return 1;
    const Edge nan[]{{0, std::numeric_limits<float>::quiet_NaN()}};
    if (!check(accumulate_edges(g, 3, nan, 1) == Status::nonfinite && g == checkpoint, "NaN rejected")) return 1;
    if (!check(accumulate_edges(g, 17, nullptr, 0) == Status::invalid_count && g == checkpoint, "node cap")) return 1;
    if (!check(accumulate_edges(g, 3, shared, 65) == Status::invalid_count && g == checkpoint, "edge cap before read")) return 1;
    if (!check(accumulate_edges(g, 3, nullptr, 1) == Status::invalid_count && g == checkpoint, "null buffer")) return 1;
    if (!check(accumulate_edges(g, 3, nullptr, 0) == Status::ok && g == checkpoint, "empty no-op")) return 1;
    if (!check(accumulate_edges(g, 0, nullptr, 0) == Status::ok && g == checkpoint, "zero nodes zero edges")) return 1;
    if (!check(accumulate_edges(g, 0, shared, 1) == Status::invalid_parent && g == checkpoint, "zero nodes reject edge")) return 1;
    auto huge = checkpoint;
    huge[2] = std::numeric_limits<float>::max();
    const auto huge_before = huge;
    const Edge overflow[]{{1, 1.0F}, {2, std::numeric_limits<float>::max()}};
    if (!check(accumulate_edges(huge, 3, overflow, 2) == Status::overflow && huge == huge_before, "positive overflow rollback")) return 1;
    huge[2] = -std::numeric_limits<float>::max();
    const auto neg_before = huge;
    const Edge negative[]{{0, 1.0F}, {2, -std::numeric_limits<float>::max()}};
    if (!check(accumulate_edges(huge, 3, negative, 2) == Status::overflow && huge == neg_before, "negative overflow rollback")) return 1;
    Adjoints order1{}, order2{};
    const Edge first[]{{0, 16777216.0F}, {0, 1.0F}, {0, -16777216.0F}};
    const Edge second[]{{0, 16777216.0F}, {0, -16777216.0F}, {0, 1.0F}};
    if (!check(accumulate_edges(order1, 1, first, 3) == Status::ok && accumulate_edges(order2, 1, second, 3) == Status::ok, "order accepted")) return 1;
    if (!check(order1[0] == 0.0F && order2[0] == 1.0F, "per-edge float rounding order")) return 1;
    std::array<Edge, max_edges> full{};
    for (auto& e : full) e = {max_nodes - 1, 1.0F};
    Adjoints capped{};
    if (!check(accumulate_edges(capped, max_nodes, full.data(), full.size()) == Status::ok && capped.back() == 64.0F, "exact caps")) return 1;
    auto invalid = checkpoint;
    invalid[2] = std::numeric_limits<float>::infinity();
    if (!check(accumulate_edges(invalid, 3, shared, 4) == Status::nonfinite && invalid[1] == checkpoint[1] && std::isinf(invalid[2]), "invalid existing adjoint")) return 1;
    if (!check(std::fegetround() == FE_TONEAREST, "required default rounding")) return 1;
    // Temporarily change only this test process's floating environment.
    if (!check(std::fesetround(FE_DOWNWARD) == 0, "rounding control setup")) return 1;
    auto round_guard = checkpoint;
    const auto rounding_result = accumulate_edges(round_guard, 3, shared, 4);
    const int restored = std::fesetround(FE_TONEAREST);
    if (!check(restored == 0 && rounding_result == Status::unsupported_rounding && round_guard == checkpoint, "nondefault rounding rejects transaction")) return 1;
    std::cout << "PASS " << checks << " synthetic checks\n";
    return checks == 20 ? 0 : 1;
}
