#include <cstddef>
#include <cstdint>
#include <limits>

namespace alverit {

constexpr std::size_t kMinDimension = 1;
constexpr std::size_t kMaxDimension = 4096;
constexpr std::size_t kBytesPerPixel = 4;

constexpr bool checked_mul_size_t(const std::size_t a,
                                  const std::size_t b,
                                  std::size_t& out) {
    if (a == 0 || b == 0) {
        out = 0;
        return true;
    }

    if (a > (std::numeric_limits<std::size_t>::max() / b)) {
        return false;
    }

    out = a * b;
    return true;
}

constexpr bool checked_add_size_t(const std::size_t a,
                                  const std::size_t b,
                                  std::size_t& out) {
    if (a > (std::numeric_limits<std::size_t>::max() - b)) {
        return false;
    }

    out = a + b;
    return true;
}

// Computes the byte offset for pixel (x,y) in a caller-owned RGBA buffer.
//
// Contract:
// - Returns false and leaves |out_offset_bytes| unchanged on any invalid input.
// - Returns true and writes |out_offset_bytes| when all checks pass.
//
// Required checks:
// - width and height in [1, 4096]
// - x < width, y < height
// - row_stride_bytes >= width * 4
// - row_stride_bytes != size_t max
// - total image bytes (row_stride_bytes * height) <= capacity_bytes
// - selected pixel bytes [offset, offset+4) within capacity_bytes
bool checked_pixel_offset_rgba(const std::size_t width,
                               const std::size_t height,
                               const std::size_t x,
                               const std::size_t y,
                               const std::size_t row_stride_bytes,
                               const std::size_t capacity_bytes,
                               std::size_t& out_offset_bytes) {
    if (width < kMinDimension || width > kMaxDimension ||
        height < kMinDimension || height > kMaxDimension) {
        return false;
    }

    if (x >= width || y >= height) {
        return false;
    }

    if (row_stride_bytes == std::numeric_limits<std::size_t>::max()) {
        return false;
    }

    std::size_t min_row_bytes = 0;
    if (!checked_mul_size_t(width, kBytesPerPixel, min_row_bytes)) {
        return false;
    }
    if (row_stride_bytes < min_row_bytes) {
        return false;
    }

    std::size_t total_image_bytes = 0;
    if (!checked_mul_size_t(row_stride_bytes, height, total_image_bytes)) {
        return false;
    }
    if (total_image_bytes > capacity_bytes) {
        return false;
    }

    std::size_t row_base = 0;
    if (!checked_mul_size_t(y, row_stride_bytes, row_base)) {
        return false;
    }

    std::size_t col_base = 0;
    if (!checked_mul_size_t(x, kBytesPerPixel, col_base)) {
        return false;
    }

    std::size_t offset = 0;
    if (!checked_add_size_t(row_base, col_base, offset)) {
        return false;
    }

    std::size_t pixel_end = 0;
    if (!checked_add_size_t(offset, kBytesPerPixel, pixel_end)) {
        return false;
    }
    if (pixel_end > capacity_bytes) {
        return false;
    }

    out_offset_bytes = offset;
    return true;
}

}  // namespace alverit

int main() {
    using alverit::checked_pixel_offset_rgba;

    int failures = 0;

    auto expect = [&](const bool condition) {
        if (!condition) {
            ++failures;
        }
    };

    // Minimum valid image and first pixel.
    {
        std::size_t out = 123;
        const bool ok = checked_pixel_offset_rgba(
            1, 1, 0, 0,
            4, 4,
            out);
        expect(ok);
        expect(out == 0);
    }

    // Maximum bounds at final pixel.
    {
        std::size_t out = 999;
        const std::size_t width = 4096;
        const std::size_t height = 4096;
        const std::size_t stride = width * 4;
        const std::size_t cap = stride * height;
        const bool ok = checked_pixel_offset_rgba(
            width, height,
            width - 1, height - 1,
            stride, cap,
            out);
        expect(ok);
        expect(out == (height - 1) * stride + (width - 1) * 4);
    }

    // Valid with padded stride.
    {
        std::size_t out = 777;
        const bool ok = checked_pixel_offset_rgba(
            4, 3,
            2, 1,
            20, 60,
            out);
        expect(ok);
        expect(out == 28);  // 1*20 + 2*4
    }

    // Invalid width below minimum -> false, output unchanged.
    {
        std::size_t out = 55;
        const std::size_t before = out;
        const bool ok = checked_pixel_offset_rgba(
            0, 1,
            0, 0,
            4, 4,
            out);
        expect(!ok);
        expect(out == before);
    }

    // Invalid height above maximum -> false, output unchanged.
    {
        std::size_t out = 56;
        const std::size_t before = out;
        const bool ok = checked_pixel_offset_rgba(
            1, 4097,
            0, 0,
            4, 16388,
            out);
        expect(!ok);
        expect(out == before);
    }

    // x out of range -> false, output unchanged.
    {
        std::size_t out = 57;
        const std::size_t before = out;
        const bool ok = checked_pixel_offset_rgba(
            8, 8,
            8, 0,
            32, 256,
            out);
        expect(!ok);
        expect(out == before);
    }

    // y out of range -> false, output unchanged.
    {
        std::size_t out = 58;
        const std::size_t before = out;
        const bool ok = checked_pixel_offset_rgba(
            8, 8,
            0, 8,
            32, 256,
            out);
        expect(!ok);
        expect(out == before);
    }

    // Stride smaller than width*4 -> false, output unchanged.
    {
        std::size_t out = 59;
        const std::size_t before = out;
        const bool ok = checked_pixel_offset_rgba(
            3, 2,
            1, 1,
            11, 22,
            out);
        expect(!ok);
        expect(out == before);
    }

    // Capacity too small for full image -> false, output unchanged.
    {
        std::size_t out = 60;
        const std::size_t before = out;
        const bool ok = checked_pixel_offset_rgba(
            4, 4,
            0, 0,
            16, 63,
            out);
        expect(!ok);
        expect(out == before);
    }

    // Reject size_t max stride explicitly -> false, output unchanged.
    {
        std::size_t out = 61;
        const std::size_t before = out;
        const bool ok = checked_pixel_offset_rgba(
            1, 1,
            0, 0,
            std::numeric_limits<std::size_t>::max(),
            std::numeric_limits<std::size_t>::max(),
            out);
        expect(!ok);
        expect(out == before);
    }

    // Explicit success/failure return-value checks with unchanged output on failure.
    {
        std::size_t out = 62;
        const bool success = checked_pixel_offset_rgba(
            2, 2,
            1, 1,
            8, 16,
            out);
        expect(success);
        expect(out == 12);

        const std::size_t before = out;
        const bool fail = checked_pixel_offset_rgba(
            2, 2,
            1, 1,
            8, 15,
            out);
        expect(!fail);
        expect(out == before);
    }

    return (failures == 0) ? 0 : 1;
}
