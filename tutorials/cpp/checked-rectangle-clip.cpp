namespace alverit {

struct Rect {
    int left;
    int top;
    int right;
    int bottom;
};

constexpr int kMinCoord = 0;
constexpr int kMaxCoord = 4096;

constexpr Rect kCanonicalEmpty{0, 0, 0, 0};

constexpr bool is_coord_in_range(const int value) {
    return value >= kMinCoord && value <= kMaxCoord;
}

constexpr bool is_valid_checked_rect(const Rect r) {
    if (!is_coord_in_range(r.left) || !is_coord_in_range(r.top) ||
        !is_coord_in_range(r.right) || !is_coord_in_range(r.bottom)) {
        return false;
    }

    if (r.left > r.right || r.top > r.bottom) {
        return false;
    }

    return true;
}

constexpr int max_int(const int a, const int b) {
    return (a < b) ? b : a;
}

constexpr int min_int(const int a, const int b) {
    return (a < b) ? a : b;
}

// Intersects two checked half-open rectangles [left,right) x [top,bottom).
//
// Contract:
// - Returns false and leaves |out| unchanged if either input rectangle is invalid.
// - Returns true for valid inputs and writes:
//   - overlap rectangle when area is positive,
//   - canonical empty rectangle {0,0,0,0} for no overlap/touch or empty inputs.
bool intersect_checked_half_open(Rect lhs, Rect rhs, Rect& out) {
    if (!is_valid_checked_rect(lhs) || !is_valid_checked_rect(rhs)) {
        return false;
    }

    Rect candidate{};
    candidate.left = max_int(lhs.left, rhs.left);
    candidate.top = max_int(lhs.top, rhs.top);
    candidate.right = min_int(lhs.right, rhs.right);
    candidate.bottom = min_int(lhs.bottom, rhs.bottom);

    // Half-open intersection is empty when width <= 0 or height <= 0.
    if (candidate.left >= candidate.right || candidate.top >= candidate.bottom) {
        out = kCanonicalEmpty;
        return true;
    }

    out = candidate;
    return true;
}

constexpr bool same_rect(const Rect a, const Rect b) {
    return a.left == b.left && a.top == b.top &&
           a.right == b.right && a.bottom == b.bottom;
}

}  // namespace alverit

int main() {
    using alverit::Rect;
    using alverit::intersect_checked_half_open;
    using alverit::kCanonicalEmpty;
    using alverit::same_rect;

    int failures = 0;

    auto expect = [&](const bool condition) {
        if (!condition) {
            ++failures;
        }
    };

    // Exact boundary overlap at limits [0,4096].
    {
        Rect out{77, 88, 99, 111};
        const bool ok = intersect_checked_half_open(
            Rect{0, 0, 4096, 4096},
            Rect{0, 0, 4096, 4096},
            out);
        expect(ok);
        expect(same_rect(out, Rect{0, 0, 4096, 4096}));
    }

    // Proper overlap (strictly positive intersection).
    {
        Rect out{1, 2, 3, 4};
        const bool ok = intersect_checked_half_open(
            Rect{10, 20, 40, 60},
            Rect{30, 10, 50, 30},
            out);
        expect(ok);
        expect(same_rect(out, Rect{30, 20, 40, 30}));
    }

    // Touching edge only -> canonical empty.
    {
        Rect out{5, 6, 7, 8};
        const bool ok = intersect_checked_half_open(
            Rect{0, 0, 10, 10},
            Rect{10, 0, 20, 10},
            out);
        expect(ok);
        expect(same_rect(out, kCanonicalEmpty));
    }

    // Fully outside (disjoint) -> canonical empty.
    {
        Rect out{9, 9, 9, 9};
        const bool ok = intersect_checked_half_open(
            Rect{100, 100, 200, 200},
            Rect{300, 300, 400, 400},
            out);
        expect(ok);
        expect(same_rect(out, kCanonicalEmpty));
    }

    // Valid but empty input rectangle -> canonical empty.
    {
        Rect out{1, 1, 1, 1};
        const bool ok = intersect_checked_half_open(
            Rect{50, 50, 50, 60},  // empty width
            Rect{40, 40, 80, 80},
            out);
        expect(ok);
        expect(same_rect(out, kCanonicalEmpty));
    }

    // Invalid negative coordinate -> false, output unchanged.
    {
        Rect out{7, 7, 7, 7};
        const Rect before = out;
        const bool ok = intersect_checked_half_open(
            Rect{-1, 0, 10, 10},
            Rect{0, 0, 10, 10},
            out);
        expect(!ok);
        expect(same_rect(out, before));
    }

    // Invalid out-of-range coordinate (>4096) -> false, output unchanged.
    {
        Rect out{11, 12, 13, 14};
        const Rect before = out;
        const bool ok = intersect_checked_half_open(
            Rect{0, 0, 5000, 10},
            Rect{0, 0, 10, 10},
            out);
        expect(!ok);
        expect(same_rect(out, before));
    }

    // Invalid ordering left>right / top>bottom -> false, output unchanged.
    {
        Rect out{21, 22, 23, 24};
        const Rect before = out;
        const bool ok = intersect_checked_half_open(
            Rect{5, 5, 4, 6},
            Rect{0, 0, 10, 10},
            out);
        expect(!ok);
        expect(same_rect(out, before));

        const bool ok2 = intersect_checked_half_open(
            Rect{0, 10, 10, 9},
            Rect{0, 0, 10, 10},
            out);
        expect(!ok2);
        expect(same_rect(out, before));
    }

    // Alias-safe value passing: |out| aliases one input object.
    {
        Rect alias{2, 2, 8, 8};
        const bool ok = intersect_checked_half_open(
            alias,
            Rect{4, 4, 10, 10},
            alias);
        expect(ok);
        expect(same_rect(alias, Rect{4, 4, 8, 8}));
    }

    // Explicit return-value checks for both success and failure.
    {
        Rect out{1, 2, 3, 4};
        const bool success_return = intersect_checked_half_open(
            Rect{0, 0, 1, 1}, Rect{0, 0, 1, 1}, out);
        expect(success_return);

        const Rect before = out;
        const bool failure_return = intersect_checked_half_open(
            Rect{-5, 0, 1, 1}, Rect{0, 0, 1, 1}, out);
        expect(!failure_return);
        expect(same_rect(out, before));
    }

    return (failures == 0) ? 0 : 1;
}
