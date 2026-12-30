#include <cstdint>

namespace {

constexpr std::int32_t kMinCount = 0;
constexpr std::int32_t kMaxCount = 4096;
constexpr std::int32_t kRequiredNoneSentinel = -1;

bool StabilizeEditorSelectionIndex(std::int32_t previous_count,
                                   std::int32_t new_count,
                                   std::int32_t none_sentinel,
                                   std::int32_t previous_selected_index,
                                   std::int32_t* out_selected_index) {
    if (out_selected_index == nullptr) {
        return false;
    }

    if (previous_count < kMinCount || previous_count > kMaxCount) {
        return false;
    }
    if (new_count < kMinCount || new_count > kMaxCount) {
        return false;
    }
    if (none_sentinel != kRequiredNoneSentinel) {
        return false;
    }

    std::int32_t next_index = none_sentinel;

    const bool had_valid_previous_selection =
        previous_selected_index >= 0 && previous_selected_index < previous_count;

    if (had_valid_previous_selection && previous_selected_index < new_count) {
        next_index = previous_selected_index;
    }

    *out_selected_index = next_index;
    return true;
}

}  // namespace

int main() {
    constexpr std::int32_t kNone = -1;
    std::int32_t out = 777;

    // Keep valid selection across unchanged count.
    if (!StabilizeEditorSelectionIndex(10, 10, kNone, 9, &out) || out != 9) {
        return 1;
    }

    // Drop to none when selection becomes out of range after shrink.
    if (!StabilizeEditorSelectionIndex(10, 9, kNone, 9, &out) || out != kNone) {
        return 2;
    }

    // Keep valid selection when count grows.
    if (!StabilizeEditorSelectionIndex(3, 8, kNone, 2, &out) || out != 2) {
        return 3;
    }

    // Corrupt prior selection is not retained, even if it would fit new count.
    if (!StabilizeEditorSelectionIndex(3, 8, kNone, 5, &out) || out != kNone) {
        return 4;
    }

    // Zero new count always clears to none.
    if (!StabilizeEditorSelectionIndex(4, 0, kNone, 0, &out) || out != kNone) {
        return 5;
    }

    // Upper boundary count accepts max valid index.
    if (!StabilizeEditorSelectionIndex(4096, 4096, kNone, 4095, &out) ||
        out != 4095) {
        return 6;
    }

    // Previous count at lower boundary keeps explicit none.
    if (!StabilizeEditorSelectionIndex(0, 0, kNone, kNone, &out) || out != kNone) {
        return 7;
    }

    // Invalid previous count rejected and output preserved.
    out = 123;
    if (StabilizeEditorSelectionIndex(-1, 0, kNone, kNone, &out)) {
        return 8;
    }
    if (out != 123) {
        return 9;
    }

    // Invalid new count rejected and output preserved.
    out = 123;
    if (StabilizeEditorSelectionIndex(0, 4097, kNone, kNone, &out)) {
        return 10;
    }
    if (out != 123) {
        return 11;
    }

    // Invalid sentinel rejected and output preserved.
    out = 123;
    if (StabilizeEditorSelectionIndex(1, 1, 0, 0, &out)) {
        return 12;
    }
    if (out != 123) {
        return 13;
    }

    // Null output pointer is rejected.
    if (StabilizeEditorSelectionIndex(1, 1, kNone, 0, nullptr)) {
        return 14;
    }

    return 0;
}
