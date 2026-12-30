#include <array>
#include <cstddef>
#include <string_view>

namespace alverit {

namespace {
constexpr std::size_t kMaxIdBytes = 64;
constexpr std::size_t kLabelStorageBytes = kMaxIdBytes + 1; // +1 for '\0'.

[[nodiscard]] constexpr bool IsAllowedIdChar(const char c) noexcept {
    return (c >= 'A' && c <= 'Z') ||
           (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') ||
           c == '_' ||
           c == '-';
}
} // namespace

// Writes a display label from a borrowed ID span into fixed storage.
// Contract:
// - id is a valid borrowed span for this call.
// - available_length is the caller-advertised byte budget in [1, 64].
// - id length must be in [1, 64] and <= available_length (no truncation).
// - id may contain only: A-Z, a-z, 0-9, '_' and '-'.
// - On failure, output and output_length remain unchanged.
[[nodiscard]] bool TryWriteBoundedIdLabel(
    const std::string_view id,
    const std::size_t available_length,
    std::array<char, kLabelStorageBytes>& output,
    std::size_t& output_length) noexcept {
    if (available_length < 1 || available_length > kMaxIdBytes) {
        return false;
    }

    const std::size_t id_length = id.size();
    if (id_length < 1 || id_length > kMaxIdBytes) {
        return false;
    }

    if (id_length > available_length) {
        return false; // Reject instead of truncating.
    }

    for (const char c : id) {
        if (!IsAllowedIdChar(c)) {
            return false;
        }
    }

    std::array<char, kLabelStorageBytes> draft{};
    for (std::size_t i = 0; i < id_length; ++i) {
        draft[i] = id[i];
    }
    draft[id_length] = '\0';

    output = draft;
    output_length = id_length;
    return true;
}

// Instructional boundary/negative cases.
// Returns true only if all expectations hold.
[[nodiscard]] bool BoundedIdLabelCaseChecks() {
    {
        std::array<char, kLabelStorageBytes> out{};
        std::size_t out_len = 0;
        if (!TryWriteBoundedIdLabel("A", 1, out, out_len)) {
            return false; // Min valid length.
        }
        if (out_len != 1 || out[0] != 'A' || out[1] != '\0') {
            return false;
        }
    }

    {
        constexpr std::string_view kMax64 =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-";
        static_assert(kMax64.size() == 64, "Expected exactly 64 bytes");

        std::array<char, kLabelStorageBytes> out{};
        std::size_t out_len = 0;
        if (!TryWriteBoundedIdLabel(kMax64, 64, out, out_len)) {
            return false; // Max valid length.
        }
        if (out_len != 64 || out[64] != '\0') {
            return false;
        }
    }

    {
        std::array<char, kLabelStorageBytes> out{};
        std::size_t out_len = 0;
        if (TryWriteBoundedIdLabel("", 1, out, out_len)) {
            return false; // Reject zero-length ID.
        }
    }

    {
        constexpr std::string_view kTooLong65 =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-A";
        static_assert(kTooLong65.size() == 65, "Expected exactly 65 bytes");

        std::array<char, kLabelStorageBytes> out{};
        std::size_t out_len = 0;
        if (TryWriteBoundedIdLabel(kTooLong65, 64, out, out_len)) {
            return false; // Reject >64-byte ID.
        }
    }

    {
        std::array<char, kLabelStorageBytes> out{};
        std::size_t out_len = 0;
        if (TryWriteBoundedIdLabel("AB", 0, out, out_len)) {
            return false; // Reject unavailable length below 1.
        }
        if (TryWriteBoundedIdLabel("AB", 65, out, out_len)) {
            return false; // Reject unavailable length above 64.
        }
    }

    {
        std::array<char, kLabelStorageBytes> out{};
        out[0] = 'X';
        out[1] = 'X';
        out[2] = '\0';
        std::size_t out_len = 2;

        const auto before_out = out;
        const std::size_t before_len = out_len;

        if (TryWriteBoundedIdLabel("ABCDE", 4, out, out_len)) {
            return false; // Reject truncation path.
        }
        if (out != before_out || out_len != before_len) {
            return false; // Output unchanged on failure.
        }
    }

    {
        std::array<char, kLabelStorageBytes> out{};
        out[0] = 'K';
        out[1] = '\0';
        std::size_t out_len = 1;

        const auto before_out = out;
        const std::size_t before_len = out_len;

        if (TryWriteBoundedIdLabel("bad space", 64, out, out_len)) {
            return false; // Reject disallowed printable character.
        }
        if (TryWriteBoundedIdLabel(std::string_view("A\0B", 3), 64, out, out_len)) {
            return false; // Reject embedded NUL.
        }
        if (TryWriteBoundedIdLabel("line\nfeed", 64, out, out_len)) {
            return false; // Reject control character.
        }
        if (out != before_out || out_len != before_len) {
            return false; // Still unchanged after all failures.
        }
    }

    return true;
}

} // namespace alverit
