#include <cstdint>
#include <limits>

namespace {

constexpr std::int32_t kMinZoomIndex = 0;
constexpr std::int32_t kMaxZoomIndex = 15;

bool StepEditorZoomIndex(std::int32_t current_index,
                         std::int32_t delta,
                         std::int32_t* out_index) {
    if (out_index == nullptr) {
        return false;
    }
    if (current_index < kMinZoomIndex || current_index > kMaxZoomIndex) {
        return false;
    }

    const std::int64_t widened = static_cast<std::int64_t>(current_index) +
                                 static_cast<std::int64_t>(delta);

    std::int64_t clamped = widened;
    if (clamped < static_cast<std::int64_t>(kMinZoomIndex)) {
        clamped = static_cast<std::int64_t>(kMinZoomIndex);
    } else if (clamped > static_cast<std::int64_t>(kMaxZoomIndex)) {
        clamped = static_cast<std::int64_t>(kMaxZoomIndex);
    }

    *out_index = static_cast<std::int32_t>(clamped);
    return true;
}

}  // namespace

int main() {
    std::int32_t out = -1;

    // Basic forward/backward steps.
    if (!StepEditorZoomIndex(7, 3, &out) || out != 10) {
        return 1;
    }
    if (!StepEditorZoomIndex(7, -4, &out) || out != 3) {
        return 2;
    }

    // Clamp at bounds.
    if (!StepEditorZoomIndex(0, std::numeric_limits<std::int32_t>::max(), &out) ||
        out != 15) {
        return 3;
    }
    if (!StepEditorZoomIndex(15, std::numeric_limits<std::int32_t>::min(), &out) ||
        out != 0) {
        return 4;
    }

    // Valid no-op transitions succeed and output current index.
    if (!StepEditorZoomIndex(0, -1, &out) || out != 0) {
        return 5;
    }
    if (!StepEditorZoomIndex(15, 1, &out) || out != 15) {
        return 6;
    }
    if (!StepEditorZoomIndex(8, 0, &out) || out != 8) {
        return 7;
    }

    // Invalid input index is rejected and leaves output unchanged.
    out = 314;
    if (StepEditorZoomIndex(-1, 1, &out)) {
        return 8;
    }
    if (out != 314) {
        return 9;
    }

    out = 271;
    if (StepEditorZoomIndex(16, -1, &out)) {
        return 10;
    }
    if (out != 271) {
        return 11;
    }

    // Null output pointer is rejected.
    if (StepEditorZoomIndex(5, 1, nullptr)) {
        return 12;
    }

    return 0;
}
