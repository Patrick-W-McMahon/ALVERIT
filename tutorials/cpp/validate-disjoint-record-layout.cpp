#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <initializer_list>
#include <limits>

namespace example {
using U = std::uint64_t;
constexpr std::size_t capacity = 8;
struct Record { U id, begin, count, element_bytes, alignment; };
struct Layout {
    std::array<Record, capacity> records{};
    std::size_t size = 0;
    U covered_bytes = 0;
};
enum class Result { accepted, too_many, duplicate_id, invalid_id, invalid_layout,
                    arithmetic_overflow, out_of_bounds, overlap, gap };

bool checked_mul(U a, U b, U& output) noexcept {
    if (a != 0 && b > std::numeric_limits<U>::max() / a) return false;
    output = a * b;
    return true;
}
bool range_fits(U start, U length, U limit) noexcept {
    return start <= limit && length <= limit - start;
}

// A toy record format. Nonempty records must not overlap; empty records may
// share positions. Alignment is required even for empty records. IDs are
// unique and nonzero. With contiguous=true, nonempty records cover [0,limit).
// The format has no semantics about authorization or authenticated identity.
Result validate(const std::array<Record, capacity>& input, std::size_t size,
                U limit, bool contiguous, Layout& output) noexcept {
    if (size > capacity) return Result::too_many;
    Layout draft{};
    for (std::size_t i = 0; i < size; ++i) {
        const auto& v = input[i];
        if (v.id == 0) return Result::invalid_id;
        for (std::size_t j = 0; j < i; ++j)
            if (v.id == input[j].id) return Result::duplicate_id;
        if (v.element_bytes == 0 || v.alignment == 0 ||
            (v.alignment & (v.alignment - 1)) != 0 || v.begin % v.alignment != 0)
            return Result::invalid_layout;
        U length = 0;
        if (!checked_mul(v.count, v.element_bytes, length)) return Result::arithmetic_overflow;
        if (!range_fits(v.begin, length, limit)) return Result::out_of_bounds;
        draft.records[i] = v;
    }
    draft.size = size;
    // Deliberately bounded insertion sort: eight trivial records, no allocation.
    auto before = [](const Record& a, const Record& b) noexcept {
        return a.begin < b.begin || (a.begin == b.begin && a.id < b.id);
    };
    for (std::size_t i = 1; i < size; ++i) {
        const Record value = draft.records[i];
        std::size_t j = i;
        while (j != 0 && before(value, draft.records[j - 1])) {
            draft.records[j] = draft.records[j - 1];
            --j;
        }
        draft.records[j] = value;
    }
    U end = 0;
    for (std::size_t i = 0; i < size; ++i) {
        const auto& v = draft.records[i];
        U length = 0;
        if (!checked_mul(v.count, v.element_bytes, length)) return Result::arithmetic_overflow;
        if (length == 0) continue;
        if (v.begin < end) return Result::overlap;
        if (contiguous && v.begin != end) return Result::gap;
        // Prior containment and disjointness ensure length <= limit-covered.
        // Keep the check explicit to make that arithmetic invariant local.
        if (length > limit - draft.covered_bytes) return Result::arithmetic_overflow;
        draft.covered_bytes += length;
        end = v.begin + length; // safe: range_fits already established this
    }
    if (contiguous && end != limit) return Result::gap;
    output = draft;
    return Result::accepted;
}

bool equal(const Layout& a, const Layout& b) noexcept {
    if (a.size != b.size || a.covered_bytes != b.covered_bytes) return false;
    for (std::size_t i = 0; i < capacity; ++i) {
        const auto& x = a.records[i]; const auto& y = b.records[i];
        if (x.id != y.id || x.begin != y.begin || x.count != y.count ||
            x.element_bytes != y.element_bytes || x.alignment != y.alignment) return false;
    }
    return true;
}
} // namespace example

int main() {
    using namespace example;
    unsigned failures = 0, checks = 0;
    const U max = std::numeric_limits<U>::max();
    auto check = [&](bool passed, const char* name) {
        ++checks;
        if (!passed) { ++failures; std::cerr << "FAIL " << name << '\n'; }
        else std::cout << "PASS " << name << '\n';
    };
    Layout sentinel{};
    sentinel.size = 1;
    sentinel.covered_bytes = 123;
    sentinel.records[0] = {99, 4, 8, 2, 4};
    auto run = [&](std::initializer_list<Record> records, U limit, bool contiguous,
                   Result expected, const char* name) {
        std::array<Record, capacity> input{};
        std::copy(records.begin(), records.end(), input.begin());
        Layout out = sentinel;
        const Result result = validate(input, records.size(), limit, contiguous, out);
        check(result == expected && (expected == Result::accepted || equal(out, sentinel)), name);
        return out;
    };
    const auto sorted = run({{2,4,4,1,4},{1,0,2,2,2}},8,true,Result::accepted,"unsorted contiguous layout");
    check(sorted.size == 2 && sorted.records[0].id == 1 && sorted.records[1].id == 2 && sorted.covered_bytes == 8,"normalized sorted immutable result");
    run({{1,0,2,1,1},{2,2,2,1,2}},4,true,Result::accepted,"touching boundaries not overlap");
    run({{1,0,2,1,1},{2,1,2,1,1}},4,false,Result::overlap,"half-open overlap");
    run({{1,0,4,1,1},{2,1,1,1,1}},4,false,Result::overlap,"nested overlap");
    run({{1,0,2,1,1},{2,3,1,1,1}},4,true,Result::gap,"internal gap rejected");
    const auto sparse = run({{1,1,1,1,1},{2,3,1,1,1}},5,false,Result::accepted,"sparse layout allowed");
    check(sparse.covered_bytes == 2,"covered bytes not extent");
    run({{1,1,1,1,1}},2,true,Result::gap,"initial gap rejected");
    run({{1,0,1,1,1}},2,true,Result::gap,"terminal gap rejected");
    run({{1,0,4,1,1},{2,2,0,8,2},{3,4,0,1,1}},4,true,Result::accepted,"empty ranges do not occlude");
    run({{1,5,0,1,1}},4,false,Result::out_of_bounds,"empty beyond limit rejected");
    run({},0,true,Result::accepted,"zero limit empty layout");
    run({},1,true,Result::gap,"positive limit no coverage");
    run({{1,0,1,1,1},{1,1,1,1,1}},2,true,Result::duplicate_id,"duplicate ID rejected");
    run({{0,0,1,1,1}},1,true,Result::invalid_id,"zero ID rejected");
    run({{1,0,1,0,1}},1,false,Result::invalid_layout,"zero element size rejected");
    run({{1,0,1,1,0}},1,false,Result::invalid_layout,"zero alignment rejected");
    run({{1,0,1,1,3}},2,false,Result::invalid_layout,"nonpower alignment rejected");
    run({{1,3,1,1,2}},4,false,Result::invalid_layout,"misalignment rejected");
    run({{1,0,max,2,1}},max,false,Result::arithmetic_overflow,"multiplication overflow rejected");
    run({{1,max-1,3,1,1}},max,false,Result::out_of_bounds,"addition overflow avoided");
    run({{1,max,0,1,1}},max,false,Result::accepted,"maximum empty boundary");
    const auto enormous = run({{1,0,max,1,1}},max,true,Result::accepted,"exact maximum coverage");
    check(enormous.covered_bytes == max,"maximum aggregate correct");
    std::array<Record, capacity> input{};
    Layout out = sentinel;
    check(validate(input,capacity+1,100,false,out)==Result::too_many && equal(out,sentinel),"capacity rejection preserves output");
    for (std::size_t i=0;i<capacity;++i) input[i]={i+1,i,1,1,1};
    check(validate(input,capacity,capacity,true,out)==Result::accepted && out.size==capacity && out.covered_bytes==capacity,"exact capacity accepted");
    U result = 991;
    check(!checked_mul(max,2,result) && result==991,"checked multiply preserves destination");
    std::cout << "TOTAL " << checks-failures << '/' << checks << '\n';
    return failures ? 1 : 0;
}
