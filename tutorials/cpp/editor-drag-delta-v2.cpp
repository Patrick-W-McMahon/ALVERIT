#include <cstdint>
#include <limits>

// Computes a bounded signed drag delta: current_pos - start_pos.
// On failure, *out_delta is left unchanged.
bool ComputeEditorDragDelta(std::int32_t start_pos,
                            std::int32_t current_pos,
                            std::int32_t max_abs_delta,
                            std::int32_t* out_delta) {
    if (out_delta == nullptr) {
        return false;
    }
    if (max_abs_delta < 0) {
        return false;
    }

    const std::int64_t widened_start = static_cast<std::int64_t>(start_pos);
    const std::int64_t widened_current = static_cast<std::int64_t>(current_pos);
    const std::int64_t widened_delta = widened_current - widened_start;

    const std::int64_t limit = static_cast<std::int64_t>(max_abs_delta);

    std::int64_t clamped = widened_delta;
    if (clamped > limit) {
        clamped = limit;
    } else if (clamped < -limit) {
        clamped = -limit;
    }

    *out_delta = static_cast<std::int32_t>(clamped);
    return true;
}

int main() {
    std::int32_t out = 123;

    // Basic in-range deltas.
    if (!ComputeEditorDragDelta(10, 25, 100, &out) || out != 15) {
        return 1;
    }
    if (!ComputeEditorDragDelta(25, 10, 100, &out) || out != -15) {
        return 2;
    }

    // Clamp positive and negative.
    if (!ComputeEditorDragDelta(0, 1000, 50, &out) || out != 50) {
        return 3;
    }
    if (!ComputeEditorDragDelta(1000, 0, 50, &out) || out != -50) {
        return 4;
    }

    // Max of zero forces a zero result.
    if (!ComputeEditorDragDelta(7, -100, 0, &out) || out != 0) {
        return 5;
    }

    // Extreme int32 endpoints: subtraction must be widened first.
    if (!ComputeEditorDragDelta(std::numeric_limits<std::int32_t>::min(),
                                std::numeric_limits<std::int32_t>::max(),
                                std::numeric_limits<std::int32_t>::max(),
                                &out) ||
        out != std::numeric_limits<std::int32_t>::max()) {
        return 6;
    }

    if (!ComputeEditorDragDelta(std::numeric_limits<std::int32_t>::max(),
                                std::numeric_limits<std::int32_t>::min(),
                                std::numeric_limits<std::int32_t>::max(),
                                &out) ||
        out != -std::numeric_limits<std::int32_t>::max()) {
        return 7;
    }

    // Invalid max is rejected and output is unchanged.
    out = 77;
    if (ComputeEditorDragDelta(0, 10, -1, &out)) {
        return 8;
    }
    if (out != 77) {
        return 9;
    }

    // Null output pointer is rejected.
    if (ComputeEditorDragDelta(0, 10, 5, nullptr)) {
        return 10;
    }

    return 0;
}
