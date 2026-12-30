#include <cstddef>
#include <cstdint>
#include <limits>

namespace alverit {

struct VisibleRange {
    std::size_t begin;
    std::size_t end; // half-open: [begin, end)
};

constexpr std::size_t kMaxItems = 4096;

// Computes the visible half-open row range [begin, end).
// Returns false on rejection and leaves io_range unchanged.
bool compute_visible_range(
    std::size_t total_items,
    std::size_t first_visible,
    std::size_t visible_count,
    VisibleRange& io_range) {

    if (total_items > kMaxItems) {
        return false;
    }

    // Reject invalid starting row beyond the logical end.
    if (first_visible > total_items) {
        return false;
    }

    // Safe after validation above: no unsigned underflow/wrap.
    const std::size_t remaining = total_items - first_visible;

    // Clamp requested viewport rows to what remains.
    const std::size_t shown = (visible_count < remaining) ? visible_count : remaining;

    // No overflow possible here because:
    // first_visible <= total_items <= 4096 and shown <= remaining <= 4096.
    const std::size_t end = first_visible + shown;

    io_range.begin = first_visible;
    io_range.end = end;
    return true;
}

} // namespace alverit

int main() {
    using alverit::VisibleRange;
    using alverit::compute_visible_range;
    using alverit::kMaxItems;

    // 1) Ordinary case: in-bounds viewport.
    {
        VisibleRange r{99, 99};
        if (!compute_visible_range(100, 10, 20, r)) {
            return 1;
        }
        if (r.begin != 10 || r.end != 30) {
            return 2;
        }
    }

    // 2) Boundary: zero viewport is allowed.
    {
        VisibleRange r{1, 2};
        if (!compute_visible_range(50, 25, 0, r)) {
            return 3;
        }
        if (r.begin != 25 || r.end != 25) {
            return 4;
        }
    }

    // 3) Boundary: start at total (empty tail) is valid.
    {
        VisibleRange r{7, 8};
        if (!compute_visible_range(50, 50, 10, r)) {
            return 5;
        }
        if (r.begin != 50 || r.end != 50) {
            return 6;
        }
    }

    // 4) Rejection: invalid start > total; output must stay unchanged.
    {
        VisibleRange r{12, 34};
        if (compute_visible_range(10, 11, 1, r)) {
            return 7;
        }
        if (r.begin != 12 || r.end != 34) {
            return 8;
        }
    }

    // 5) Boundary: no overflow/wrap with huge visible_count.
    {
        VisibleRange r{0, 0};
        const std::size_t huge = std::numeric_limits<std::size_t>::max();
        if (!compute_visible_range(kMaxItems, kMaxItems - 1, huge, r)) {
            return 9;
        }
        if (r.begin != (kMaxItems - 1) || r.end != kMaxItems) {
            return 10;
        }
    }

    return 0;
}
