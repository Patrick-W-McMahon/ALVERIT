#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

enum class DepthRelation {
    Behind,
    Front,
    Tie,
    Invalid
};

struct EntityDepthInput {
    std::string id;
    double worldY = 0.0;      // World-space anchor Y (e.g., torso/root)
    double footOffsetY = 0.0; // Positive offset from anchor to foot contact
    double worldX = 0.0;      // Secondary deterministic tie-breaker
};

struct ValidationResult {
    bool ok = false;
    std::string reason;
};

static constexpr std::size_t kMaxSortableEntities = 4096;
static constexpr std::size_t kMaxIdBytes = 96;

static bool IsFinite(double v) {
    return std::isfinite(v) != 0;
}

static ValidationResult Validate(const EntityDepthInput& e) {
    if (e.id.empty()) {
        return {false, "id must be non-empty"};
    }
    if (e.id.size() > kMaxIdBytes) {
        return {false, "id length exceeds max bytes"};
    }
    if (!IsFinite(e.worldY)) {
        return {false, "worldY must be finite"};
    }
    if (!IsFinite(e.footOffsetY)) {
        return {false, "footOffsetY must be finite"};
    }
    if (!IsFinite(e.worldX)) {
        return {false, "worldX must be finite"};
    }
    if (e.footOffsetY < 0.0) {
        return {false, "footOffsetY must be >= 0"};
    }

    // Critical: reject finite+finite overflow/underflow to non-finite depth baseline.
    const double baselineY = e.worldY + e.footOffsetY;
    if (!IsFinite(baselineY)) {
        return {false, "worldY + footOffsetY must be finite"};
    }

    return {true, ""};
}

// Finite depth baseline from the foot contact point in world Y.
static double DepthBaselineY(const EntityDepthInput& e) {
    return e.worldY + e.footOffsetY;
}

// Deterministic pairwise rule:
// 1) Larger baseline Y is in front.
// 2) If baselines tie, larger worldX is in front.
// 3) If both tie, result is semantic Tie.
//
// Note: pairwise CompareDepth intentionally reports Tie for equal numeric keys even
// when ids differ. Global list sorting still uses id as a final deterministic key,
// so a total order exists without changing pairwise tie semantics.
//
// Screen Y convention preserved: larger world/foot baseline is visually in front.
static DepthRelation CompareDepth(const EntityDepthInput& a, const EntityDepthInput& b) {
    const ValidationResult va = Validate(a);
    const ValidationResult vb = Validate(b);
    if (!va.ok || !vb.ok) {
        return DepthRelation::Invalid;
    }

    const double ay = DepthBaselineY(a);
    const double by = DepthBaselineY(b);

    if (ay < by) return DepthRelation::Behind;
    if (ay > by) return DepthRelation::Front;

    if (a.worldX < b.worldX) return DepthRelation::Behind;
    if (a.worldX > b.worldX) return DepthRelation::Front;

    return DepthRelation::Tie;
}

static const char* ToString(DepthRelation r) {
    switch (r) {
        case DepthRelation::Behind: return "Behind";
        case DepthRelation::Front: return "Front";
        case DepthRelation::Tie: return "Tie";
        case DepthRelation::Invalid: return "Invalid";
        default: return "(unknown)";
    }
}

static bool SameEntityList(const std::vector<EntityDepthInput>& a,
                           const std::vector<EntityDepthInput>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].id != b[i].id) return false;
        if (a[i].worldY != b[i].worldY) return false;
        if (a[i].footOffsetY != b[i].footOffsetY) return false;
        if (a[i].worldX != b[i].worldX) return false;
    }
    return true;
}

// Sort back-to-front for draw order (behind first, front last).
// Returns false and leaves output unchanged if any input is invalid, ids are
// duplicated, or explicit capacity/id-size bounds are exceeded.
// Admission order is fixed: max count, then per-entity validation (including max id
// bytes), then duplicate-id detection, then sort/copy.
static bool SortBackToFront(const std::vector<EntityDepthInput>& input,
                            std::vector<EntityDepthInput>* out,
                            std::string* error) {
    if (out == nullptr) {
        if (error) *error = "out pointer is null";
        return false;
    }

    if (input.size() > kMaxSortableEntities) {
        if (error) {
            *error = "input exceeds capacity bound: size=" + std::to_string(input.size()) +
                     ", max=" + std::to_string(kMaxSortableEntities);
        }
        return false;
    }

    std::unordered_set<std::string> seenIds;
    seenIds.reserve(input.size());

    for (std::size_t i = 0; i < input.size(); ++i) {
        const auto& e = input[i];
        const ValidationResult v = Validate(e);
        if (!v.ok) {
            if (error) {
                *error = "invalid entity at index " + std::to_string(i) + ": " + v.reason;
            }
            return false;
        }

        const auto inserted = seenIds.insert(e.id);
        if (!inserted.second) {
            if (error) {
                *error = "duplicate id rejected at index " + std::to_string(i);
            }
            return false;
        }
    }

    std::vector<EntityDepthInput> tmp = input;
    std::stable_sort(tmp.begin(), tmp.end(), [](const EntityDepthInput& a, const EntityDepthInput& b) {
        const double ay = DepthBaselineY(a);
        const double by = DepthBaselineY(b);
        if (ay != by) return ay < by;                             // lower baseline behind
        if (a.worldX != b.worldX) return a.worldX < b.worldX;     // lower X behind
        return a.id < b.id;                                       // deterministic final order
    });

    *out = std::move(tmp);
    if (error) error->clear();
    return true;
}

struct TestResult {
    std::string name;
    bool passed = false;
    std::string detail;
};

static TestResult TestPairwiseFrontBehindTie() {
    const EntityDepthInput a{"A", 10.0, 2.0, 1.0}; // baseline 12
    const EntityDepthInput b{"B", 10.0, 4.0, 1.0}; // baseline 14
    const EntityDepthInput c{"C", 10.0, 2.0, 1.0}; // same numeric keys as A

    const DepthRelation ab = CompareDepth(a, b);
    const DepthRelation ba = CompareDepth(b, a);
    const DepthRelation ac = CompareDepth(a, c);

    const bool ok = (ab == DepthRelation::Behind) &&
                    (ba == DepthRelation::Front) &&
                    (ac == DepthRelation::Tie);

    std::ostringstream oss;
    oss << "ab=" << ToString(ab) << ", ba=" << ToString(ba)
        << ", ac=" << ToString(ac);
    return {"pairwise front/behind/tie", ok, oss.str()};
}

static TestResult TestDeterministicSortWithTieBreakers() {
    std::vector<EntityDepthInput> input{
        {"M", 5.0, 2.0, 4.0},  // baseline 7, x 4
        {"A", 5.0, 2.0, 4.0},  // baseline 7, x 4
        {"Z", 3.0, 1.0, 0.0},  // baseline 4
        {"B", 5.0, 2.0, 2.0}   // baseline 7, x 2
    };

    std::vector<EntityDepthInput> sorted;
    std::string error;
    const bool okSort = SortBackToFront(input, &sorted, &error);

    std::string got;
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        if (i) got += ",";
        got += sorted[i].id;
    }

    // Expected back-to-front by (baselineY, worldX, id):
    // Z(4,0) then B(7,2) then A(7,4) then M(7,4)
    const std::string expected = "Z,B,A,M";
    const bool ok = okSort && got == expected;

    std::ostringstream oss;
    oss << "okSort=" << std::boolalpha << okSort
        << ", order=" << got
        << ", expected=" << expected;
    if (!error.empty()) {
        oss << ", error=" << error;
    }
    return {"deterministic back-to-front sort", ok, oss.str()};
}

static TestResult TestRejectsNonFinite() {
    EntityDepthInput bad{"NF", std::numeric_limits<double>::quiet_NaN(), 1.0, 0.0};
    EntityDepthInput good{"OK", 0.0, 1.0, 0.0};

    const DepthRelation r = CompareDepth(bad, good);

    std::vector<EntityDepthInput> sorted;
    std::string error;
    const bool okSort = SortBackToFront({good, bad}, &sorted, &error);

    const bool ok = (r == DepthRelation::Invalid) && !okSort && !error.empty();

    std::ostringstream oss;
    oss << "compare=" << ToString(r)
        << ", okSort=" << std::boolalpha << okSort
        << ", error=" << error;
    return {"reject nonfinite input", ok, oss.str()};
}

static TestResult TestRejectsInvalidFootOffset() {
    EntityDepthInput bad{"NEG", 2.0, -0.5, 0.0};

    std::vector<EntityDepthInput> sorted;
    std::string error;
    const bool okSort = SortBackToFront({bad}, &sorted, &error);

    const bool ok = !okSort && error.find("footOffsetY") != std::string::npos;

    std::ostringstream oss;
    oss << "okSort=" << std::boolalpha << okSort << ", error=" << error;
    return {"reject invalid input (negative foot offset)", ok, oss.str()};
}

static TestResult TestRejectsDuplicateIdsAndPreservesOutput() {
    const std::vector<EntityDepthInput> input{
        {"DUP", 0.0, 1.0, 0.0},
        {"DUP", 1.0, 1.0, 0.0}
    };

    std::vector<EntityDepthInput> out{
        {"KEEP0", 10.0, 1.0, 10.0},
        {"KEEP1", 20.0, 2.0, 20.0}
    };
    const std::vector<EntityDepthInput> before = out;

    std::string error;
    const bool okSort = SortBackToFront(input, &out, &error);
    const bool unchanged = SameEntityList(out, before);

    const bool ok = !okSort && unchanged &&
                    error.find("duplicate id rejected") != std::string::npos;

    std::ostringstream oss;
    oss << "okSort=" << std::boolalpha << okSort
        << ", unchanged=" << unchanged
        << ", error=" << error;
    return {"reject duplicate ids and preserve output on refusal", ok, oss.str()};
}

static TestResult TestRejectsOverCapacityAndPreservesOutput() {
    std::vector<EntityDepthInput> input(kMaxSortableEntities + 1, {"X", 0.0, 1.0, 0.0});

    std::vector<EntityDepthInput> out{
        {"KEEP", 1.0, 1.0, 1.0}
    };
    const std::vector<EntityDepthInput> before = out;

    std::string error;
    const bool okSort = SortBackToFront(input, &out, &error);
    const bool unchanged = SameEntityList(out, before);

    const bool ok = !okSort && unchanged &&
                    error.find("capacity bound") != std::string::npos;

    std::ostringstream oss;
    oss << "okSort=" << std::boolalpha << okSort
        << ", unchanged=" << unchanged
        << ", error=" << error;
    return {"reject over-capacity input and preserve output on refusal", ok, oss.str()};
}

static TestResult TestRejectsFiniteOverflowAndPreservesOutput() {
    const double maxv = std::numeric_limits<double>::max();
    const std::vector<EntityDepthInput> input{
        {"OK", 0.0, 1.0, 0.0},
        {"OVR", maxv, maxv, 0.0} // finite + finite => +inf, must be rejected
    };

    std::vector<EntityDepthInput> out{
        {"KEEP0", 3.0, 1.0, 0.0},
        {"KEEP1", 4.0, 1.0, 0.0}
    };
    const std::vector<EntityDepthInput> before = out;

    std::string error;
    const bool okSort = SortBackToFront(input, &out, &error);
    const bool unchanged = SameEntityList(out, before);

    const bool ok = !okSort && unchanged &&
                    error.find("worldY + footOffsetY must be finite") != std::string::npos;

    std::ostringstream oss;
    oss << "okSort=" << std::boolalpha << okSort
        << ", unchanged=" << unchanged
        << ", error=" << error;
    return {"reject finite max+max overflow and preserve output on refusal", ok, oss.str()};
}

static TestResult TestRejectsOverMaxIdLengthAndPreservesOutput() {
    const std::string longId(kMaxIdBytes + 1, 'L');
    const std::vector<EntityDepthInput> input{
        {"OK", 1.0, 1.0, 0.0},
        {longId, 2.0, 1.0, 0.0}
    };

    std::vector<EntityDepthInput> out{
        {"KEEP0", 7.0, 1.0, 0.0},
        {"KEEP1", 8.0, 1.0, 0.0}
    };
    const std::vector<EntityDepthInput> before = out;

    std::string error;
    const bool okSort = SortBackToFront(input, &out, &error);
    const bool unchanged = SameEntityList(out, before);
    const bool leakedLongId = error.find(longId) != std::string::npos;

    const bool ok = !okSort && unchanged &&
                    error.find("id length exceeds max bytes") != std::string::npos &&
                    !leakedLongId;

    std::ostringstream oss;
    oss << "okSort=" << std::boolalpha << okSort
        << ", unchanged=" << unchanged
        << ", leakedLongId=" << leakedLongId
        << ", error=" << error;
    return {"reject over-max id length and preserve output on refusal", ok, oss.str()};
}

int main() {
    std::vector<TestResult> tests;
    tests.push_back(TestPairwiseFrontBehindTie());
    tests.push_back(TestDeterministicSortWithTieBreakers());
    tests.push_back(TestRejectsNonFinite());
    tests.push_back(TestRejectsInvalidFootOffset());
    tests.push_back(TestRejectsDuplicateIdsAndPreservesOutput());
    tests.push_back(TestRejectsOverCapacityAndPreservesOutput());
    tests.push_back(TestRejectsFiniteOverflowAndPreservesOutput());
    tests.push_back(TestRejectsOverMaxIdLengthAndPreservesOutput());

    std::size_t passed = 0;
    for (const auto& t : tests) {
        if (t.passed) {
            ++passed;
        }
        std::cout << (t.passed ? "[PASS] " : "[FAIL] ")
                  << t.name << " -- " << t.detail << "\n";
    }

    std::cout << "\nSummary: " << passed << "/" << tests.size() << " tests passed.\n";
    return (passed == tests.size()) ? 0 : 1;
}
