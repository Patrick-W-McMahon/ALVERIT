#include <cstdint>

namespace alverit {

struct GridCell {
    std::uint16_t row;
    std::uint16_t column;
};

constexpr std::uint32_t kMaxItems = 4096;
constexpr std::uint32_t kMinColumns = 1;
constexpr std::uint32_t kMaxColumns = 64;

// Converts a linear item index into (row, column) for a fixed-column grid.
// Returns false on rejection and leaves io_cell unchanged.
[[nodiscard]] bool TryIndexToGridCell(
    const std::uint32_t count,
    const std::uint32_t columns,
    const std::uint32_t index,
    GridCell& io_cell) noexcept {
    if (count > kMaxItems) {
        return false;
    }
    if (columns < kMinColumns || columns > kMaxColumns) {
        return false;
    }
    if (count == 0) {
        return false; // Empty grid has no valid item index.
    }
    if (index >= count) {
        return false;
    }

    GridCell draft{};
    draft.row = static_cast<std::uint16_t>(index / columns);
    draft.column = static_cast<std::uint16_t>(index % columns);

    io_cell = draft;
    return true;
}

} // namespace alverit

int main() {
    using alverit::GridCell;
    using alverit::TryIndexToGridCell;
    using alverit::kMaxItems;

    // 1) Zero index (minimum valid item).
    {
        GridCell cell{99, 99};
        if (!TryIndexToGridCell(1, 1, 0, cell)) {
            return 1;
        }
        if (cell.row != 0 || cell.column != 0) {
            return 2;
        }
    }

    // 2) Item boundary: last valid item for this grid.
    {
        GridCell cell{99, 99};
        if (!TryIndexToGridCell(10, 3, 9, cell)) {
            return 3;
        }
        if (cell.row != 3 || cell.column != 0) {
            return 4;
        }
    }

    // 3) Max supported count and max supported columns.
    {
        GridCell cell{99, 99};
        if (!TryIndexToGridCell(kMaxItems, 64, kMaxItems - 1, cell)) {
            return 5;
        }
        if (cell.row != 63 || cell.column != 63) {
            return 6;
        }
    }

    // 4) Empty grid must reject and keep output unchanged.
    {
        GridCell cell{7, 8};
        const GridCell before = cell;
        if (TryIndexToGridCell(0, 4, 0, cell)) {
            return 7;
        }
        if (cell.row != before.row || cell.column != before.column) {
            return 8;
        }
    }

    // 5) Reject index >= count and keep output unchanged.
    {
        GridCell cell{11, 22};
        const GridCell before = cell;
        if (TryIndexToGridCell(10, 3, 10, cell)) {
            return 9;
        }
        if (cell.row != before.row || cell.column != before.column) {
            return 10;
        }
    }

    // 6) Reject invalid column counts and keep output unchanged.
    {
        GridCell cell{31, 32};
        const GridCell before = cell;

        if (TryIndexToGridCell(5, 0, 0, cell)) {
            return 11;
        }
        if (TryIndexToGridCell(5, 65, 0, cell)) {
            return 12;
        }
        if (cell.row != before.row || cell.column != before.column) {
            return 13;
        }
    }

    // 7) Reject count above fixed maximum and keep output unchanged.
    {
        GridCell cell{41, 42};
        const GridCell before = cell;
        if (TryIndexToGridCell(kMaxItems + 1, 64, 0, cell)) {
            return 14;
        }
        if (cell.row != before.row || cell.column != before.column) {
            return 15;
        }
    }

    return 0;
}
