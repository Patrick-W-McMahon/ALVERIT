// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Patrick W. McMahon
#include <array>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>

// Teaching policy for a bounded, nonempty UTF-8 text field destined for a
// filesystem path. It rejects embedded NUL. It is not a filename, containment,
// permission or filesystem identity validator. This example performs no filesystem I/O.
constexpr std::size_t input_limit = 256;
constexpr bool admissible_path_text(std::string_view input) noexcept {
    if (input.empty() || input.size() > input_limit) return false;
    for (std::size_t i=0; i<input.size();) {
        const auto lead=static_cast<unsigned char>(input[i++]);
        if (lead==0) return false;
        if (lead<0x80) continue;
        unsigned remaining=0, scalar=0, minimum=0;
        if (lead>=0xc2 && lead<=0xdf) {
            remaining=1; scalar=lead&0x1fU; minimum=0x80;
        } else if (lead>=0xe0 && lead<=0xef) {
            remaining=2; scalar=lead&0x0fU; minimum=0x800;
        } else if (lead>=0xf0 && lead<=0xf4) {
            remaining=3; scalar=lead&0x07U; minimum=0x10000;
        } else {
            return false;
        }
        if (remaining>input.size()-i) return false;
        for (unsigned n=0; n<remaining; ++n) {
            const auto next=static_cast<unsigned char>(input[i++]);
            if ((next&0xc0U)!=0x80U) return false;
            scalar=(scalar<<6)|(next&0x3fU);
        }
        if (scalar<minimum || scalar>0x10ffff ||
            (scalar>=0xd800 && scalar<=0xdfff)) return false;
    }
    return true;
}

// nullopt means input admission failed. Allocation or platform-specific
// conversion exceptions are intentionally not mislabeled as malformed UTF-8;
// callers can catch/report those separately at their application boundary.
std::optional<std::filesystem::path> path_from_utf8(std::string_view input) {
    if (!admissible_path_text(input)) return std::nullopt;
    return std::filesystem::path(std::u8string(input.begin(),input.end()));
}

// Extract UTF-8 code units as char bytes without interpreting them in a locale.
std::string utf8_bytes(std::u8string_view code_units) {
    if (code_units.empty()) return {};
    return {reinterpret_cast<const char*>(code_units.data()),code_units.size()};
}

int main() {
    unsigned checks=0, failures=0;
    auto check=[&](bool condition,std::string_view label) {
        ++checks;
        if (!condition) { ++failures; std::cerr<<"FAIL "<<label<<'\n'; }
    };
    // Use original single-component synthetic paths, avoiding platform
    // separator normalization or accessing an actual file.
    const std::array accepted{
        std::u8string_view(u8"campus.map"),
        std::u8string_view(u8"caf\u00e9.map"),
        std::u8string_view(u8"\u6f22\u5b57.map"),
        std::u8string_view(u8"trail-\U0001f680.map"),
        std::u8string_view(u8"\u00e9-\u03a9-\u6f22-\U0001f680.map"),
        std::u8string_view(u8"with spaces.map")
    };
    for (const auto expected: accepted) {
        const auto raw=utf8_bytes(expected);
        try {
            const auto path=path_from_utf8(raw);
            check(path && path->u8string()==expected &&
                  utf8_bytes(path->u8string())==raw,"exact UTF-8 roundtrip");
        } catch (const std::exception&) {
            check(false,"accepted path conversion threw on this platform");
        }
    }

    // This is a byte-policy boundary, not a promise an OS accepts such a
    // filename. The value is never opened or written.
    const std::string limit(input_limit,'a');
    const auto bounded=path_from_utf8(limit);
    check(bounded && utf8_bytes(bounded->u8string())==limit,"exact byte limit");
    check(!path_from_utf8(limit+"a"),"above byte limit");

    struct Invalid { std::string_view bytes, reason; };
    const std::array invalid{
        Invalid{"","empty"},
        Invalid{std::string_view("ab\0cd",5),"embedded NUL"},
        Invalid{"\x80","isolated continuation"},
        Invalid{"\xc2","truncated two-byte"},
        Invalid{"\xe2\x82","truncated three-byte"},
        Invalid{"\xf0\x9f\x9a","truncated four-byte"},
        Invalid{"\xc2" "A","missing continuation"},
        Invalid{"\xe2\x28\xa1","bad middle continuation"},
        Invalid{"\xc0\xaf","overlong two-byte"},
        Invalid{"\xe0\x80\xaf","overlong three-byte"},
        Invalid{"\xf0\x80\x80\xaf","overlong four-byte"},
        Invalid{"\xed\xa0\x80","high surrogate"},
        Invalid{"\xed\xbf\xbf","low surrogate"},
        Invalid{"\xf4\x90\x80\x80","above Unicode maximum"},
        Invalid{"\xf5\x80\x80\x80","out-of-range lead"},
        Invalid{"\xff","invalid lead"}
    };
    for (const auto& item:invalid) {
        try {
            check(!path_from_utf8(item.bytes),item.reason);
        } catch (const std::exception&) {
            // A conversion exception is not successful admission rejection.
            check(false,item.reason);
        }
    }
    std::cout<<"Validated UTF-8 path: "<<checks<<" checks, "<<failures<<" failures\n";
    return failures==0?0:1;
}
