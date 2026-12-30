// Synthetic C++17 example. No files, environment, subprocesses, or machine probing.
#include <array>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>

namespace {
using SV = std::string_view;
constexpr std::size_t max_input = 4096;
constexpr std::size_t max_line = 512;
constexpr SV generator = "Fictional Generator 7";
constexpr SV platform = "x64,version=12.0.12345.0";
constexpr SV toolset = "v999,host=x64,version=99.01.12345";
constexpr SV instance = R"(Q:\Example\Build Kits\Toolchain 7)";

struct Expected { SV key; SV value; bool path; };
constexpr std::array<Expected, 7> required{{
    {"CMAKE_GENERATOR", generator, false},
    {"CMAKE_GENERATOR_PLATFORM", platform, false},
    {"CMAKE_GENERATOR_TOOLSET", toolset, false},
    {"CMAKE_GENERATOR_INSTANCE", instance, true},
    {"CMAKE_CACHE_MAJOR_VERSION", "7", false},
    {"CMAKE_CACHE_MINOR_VERSION", "2", false},
    {"CMAKE_CACHE_PATCH_VERSION", "3", false},
}};
enum class Verdict {
    match, too_large, malformed, duplicate, wrong_type, wrong_value, missing
};

constexpr char ascii_lower(char c) {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}
constexpr char path_char(char c) {
    return c == '\\' ? '/' : ascii_lower(c);
}
// Only compare one already-known lexical spelling, not filesystem identity.
bool same_lexical_path(SV got, SV wanted) {
    if (got.size() != wanted.size()) return false;
    for (std::size_t i = 0; i < got.size(); ++i)
        if (path_char(got[i]) != path_char(wanted[i])) return false;
    return true;
}
bool key_char(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') || c == '_' || c == '.' || c == '-';
}
bool upper_token(SV s) {
    if (s.empty()) return false;
    for (char c : s) if (c < 'A' || c > 'Z') return false;
    return true;
}
Verdict verify(SV cache) {
    if (cache.size() > max_input) return Verdict::too_large;
    std::array<bool, required.size()> seen{};
    std::size_t pos = 0;
    while (pos < cache.size()) {
        const std::size_t lf = cache.find('\n', pos);
        const std::size_t end = lf == SV::npos ? cache.size() : lf;
        if (end - pos > max_line) return Verdict::too_large;
        SV line = cache.substr(pos, end - pos);
        pos = lf == SV::npos ? cache.size() : end + 1;
        if (lf != SV::npos && !line.empty() && line.back() == '\r')
            line.remove_suffix(1);
        // This intentionally supports printable ASCII cache rows only.
        for (unsigned char c : line)
            if (c < 0x20 || c > 0x7e) return Verdict::malformed;
        if (line.empty() || line.front() == '#' ||
            (line.size() >= 2 && line.substr(0, 2) == "//")) continue;

        const auto colon = line.find(':');
        const auto equal = line.find('=');
        if (colon == SV::npos || equal == SV::npos || colon == 0 ||
            equal <= colon + 1) return Verdict::malformed;
        const SV key = line.substr(0, colon);
        const SV type = line.substr(colon + 1, equal - colon - 1);
        const SV value = line.substr(equal + 1); // Preserve all value bytes.
        for (char c : key) if (!key_char(c)) return Verdict::malformed;
        if (!upper_token(type)) return Verdict::malformed;

        for (std::size_t i = 0; i < required.size(); ++i) {
            const auto& e = required[i];
            if (key != e.key) continue;
            if (seen[i]) return Verdict::duplicate;
            seen[i] = true;
            if (type != "INTERNAL" &&
                !(e.path && type == "UNINITIALIZED"))
                return Verdict::wrong_type;
            const bool matches = e.path ? same_lexical_path(value, e.value)
                                        : value == e.value;
            if (!matches) return Verdict::wrong_value;
            break;
        }
    }
    for (bool found : seen) if (!found) return Verdict::missing;
    return Verdict::match;
}

constexpr SV good =
    "# Synthetic cache; no real generator or filesystem\n"
    "// The fixture accepts unrelated syntactically valid metadata.\n"
    "NOTE:STRING=some:value=kept\n"
    "CMAKE_GENERATOR:INTERNAL=Fictional Generator 7\n"
    "CMAKE_GENERATOR_PLATFORM:INTERNAL=x64,version=12.0.12345.0\n"
    "CMAKE_GENERATOR_TOOLSET:INTERNAL=v999,host=x64,version=99.01.12345\n"
    "CMAKE_GENERATOR_INSTANCE:INTERNAL=Q:\\Example\\Build Kits\\Toolchain 7\n"
    "CMAKE_CACHE_MAJOR_VERSION:INTERNAL=7\n"
    "CMAKE_CACHE_MINOR_VERSION:INTERNAL=2\n"
    "CMAKE_CACHE_PATCH_VERSION:INTERNAL=3\n";

std::string changed(SV needle, SV replacement) {
    std::string s(good);
    const auto at = s.find(needle);
    if (at == std::string::npos ||
        s.find(needle, at + needle.size()) != std::string::npos) {
        std::cerr << "fixture construction failure\n";
        std::exit(2);
    }
    s.replace(at, needle.size(), replacement);
    return s;
}
// Extend valid input with bounded comment rows so the total-input cap is
// independently tested, even if the physical-row cap remains enforced.
std::string sized_valid(std::size_t target) {
    std::string s(good);
    if (target < s.size() || target > max_input + 1) {
        std::cerr << "fixture size construction failure\n";
        std::exit(2);
    }
    while (target - s.size() > max_line) {
        s.append(max_line - 1, '#');
        s.push_back('\n');
    }
    s.append(target - s.size(), '#');
    return s;
}
constexpr SV gen_row = "CMAKE_GENERATOR:INTERNAL=Fictional Generator 7\n";
constexpr SV inst_row =
    "CMAKE_GENERATOR_INSTANCE:INTERNAL=Q:\\Example\\Build Kits\\Toolchain 7\n";
struct Case { const char* name; std::string input; Verdict expected; };
} // namespace

int main() {
    std::string crlf;
    for (char c : good) {
        if (c == '\n') crlf.push_back('\r');
        crlf.push_back(c);
    }
    std::string nul(good);
    nul.insert(nul.begin(), '\0');
    const std::array<Case, 32> cases{{
        {"exact", std::string(good), Verdict::match},
        {"crlf", crlf, Verdict::match},
        {"no_final_newline", std::string(good.substr(0, good.size()-1)), Verdict::match},
        {"instance_uninitialized_slash_case", changed(inst_row,
            "CMAKE_GENERATOR_INSTANCE:UNINITIALIZED=q:/example/BUILD KITS/toolchain 7\n"),
            Verdict::match},
        {"instance_internal_slash_case", changed(inst_row,
            "CMAKE_GENERATOR_INSTANCE:INTERNAL=q:/example/BUILD KITS/toolchain 7\n"),
            Verdict::match},
        {"exact_physical_line_with_crlf",
            std::string(good) + std::string(max_line-1, '#') + "\r\n", Verdict::match},
        {"exact_input", sized_valid(max_input), Verdict::match},
        {"generator_wrong_type", changed(gen_row,
            "CMAKE_GENERATOR:STRING=Fictional Generator 7\n"), Verdict::wrong_type},
        {"unexpected_uninitialized", changed(gen_row,
            "CMAKE_GENERATOR:UNINITIALIZED=Fictional Generator 7\n"), Verdict::wrong_type},
        {"instance_wrong_type", changed(inst_row,
            "CMAKE_GENERATOR_INSTANCE:PATH=Q:\\Example\\Build Kits\\Toolchain 7\n"),
            Verdict::wrong_type},
        {"generator_suffix", changed(gen_row,
            "CMAKE_GENERATOR:INTERNAL=Fictional Generator 70\n"), Verdict::wrong_value},
        {"sdk_mismatch", changed("12.0.12345.0", "12.0.12345.1"), Verdict::wrong_value},
        {"toolset_mismatch", changed("99.01.12345", "99.01.12346"), Verdict::wrong_value},
        {"cache_version_mismatch", changed("CMAKE_CACHE_PATCH_VERSION:INTERNAL=3",
            "CMAKE_CACHE_PATCH_VERSION:INTERNAL=30"), Verdict::wrong_value},
        {"path_prefix", changed("Q:\\Example", "Q:\\Other\\Example"), Verdict::wrong_value},
        {"path_suffix", changed(inst_row,
            "CMAKE_GENERATOR_INSTANCE:INTERNAL=Q:\\Example\\Build Kits\\Toolchain 70\n"),
            Verdict::wrong_value},
        {"dot_segment", changed("Q:\\Example", "Q:\\Example\\."), Verdict::wrong_value},
        {"path_trailing_space", changed(inst_row,
            "CMAKE_GENERATOR_INSTANCE:INTERNAL=Q:\\Example\\Build Kits\\Toolchain 7 \n"),
            Verdict::wrong_value},
        {"missing", changed(gen_row, ""), Verdict::missing},
        {"field_substring", changed(gen_row,
            "NOTE2:STRING=CMAKE_GENERATOR:INTERNAL=Fictional Generator 7\n"), Verdict::missing},
        {"comment_not_evidence", changed(gen_row,
            "//CMAKE_GENERATOR:INTERNAL=Fictional Generator 7\n"), Verdict::missing},
        {"duplicate", std::string(good) + std::string(gen_row), Verdict::duplicate},
        {"duplicate_conflict", std::string(good) +
            "CMAKE_GENERATOR:STRING=some other generator\n", Verdict::duplicate},
        {"malformed_row", changed(gen_row,
            "CMAKE_GENERATOR=Fictional Generator 7\n"), Verdict::malformed},
        {"empty_type", changed(gen_row,
            "CMAKE_GENERATOR:=Fictional Generator 7\n"), Verdict::malformed},
        {"lowercase_type", changed(gen_row,
            "CMAKE_GENERATOR:internal=Fictional Generator 7\n"), Verdict::malformed},
        {"embedded_nul", nul, Verdict::malformed},
        {"non_ascii_comment", std::string(good) + "# " + std::string("\x80", 1),
            Verdict::malformed},
        {"bare_cr_comment", std::string(good) + "# bare CR\r", Verdict::malformed},
        {"long_line", std::string(good) + std::string(max_line+1, '#'), Verdict::too_large},
        {"long_physical_line_with_crlf",
            std::string(good) + std::string(max_line, '#') + "\r\n", Verdict::too_large},
        {"long_input", sized_valid(max_input+1), Verdict::too_large}
    }};
    for (const auto& test : cases) {
        if (verify(test.input) != test.expected) {
            std::cerr << "FAIL " << test.name << '\n';
            return 1;
        }
        // Repeat after unrelated failure/success cases; verification has no retained state.
    }
    if (verify(good) != Verdict::match) {
        std::cerr << "FAIL repeat_exact\n";
        return 1;
    }
    std::cout << "PASS 33 synthetic cache verification checks\n";
    return 0;
}
