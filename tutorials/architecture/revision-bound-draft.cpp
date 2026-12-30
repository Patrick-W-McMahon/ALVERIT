#include <cstdint>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>

namespace example {
class Store final {
    struct Session final {};
public:
    enum class Result { InvalidDraft, WrongSession, Stale, InvalidValue, NoChange, Exhausted, Changed };
    class Draft final {
    public:
        Draft() = default;
    private:
        friend class Store;
        Draft(const std::shared_ptr<const Session>& session, std::uint32_t revision, int value)
            : session_(session), revision_(revision), value_(value), issued_(true) {}
        std::weak_ptr<const Session> session_;
        std::uint32_t revision_ = 0;
        int value_ = 0;
        bool issued_ = false;
    };

    // An initial revision can be restored from a trusted snapshot, but opening
    // a store always creates a new session. The example is single-threaded.
    explicit Store(int initial, std::uint32_t initial_revision = 0)
        : value_(checked_initial(initial)), revision_(initial_revision),
          session_(std::make_shared<const Session>()) {}
    Store(const Store&) = delete;
    Store& operator=(const Store&) = delete;
    Store(Store&&) = delete;
    Store& operator=(Store&&) = delete;

    Draft draft(int proposed) const { return Draft(session_, revision_, proposed); }
    Result apply(const Draft& draft) {
        if (!draft.issued_) return Result::InvalidDraft;
        const auto owner = draft.session_.lock();
        if (!owner || owner != session_) return Result::WrongSession;
        if (draft.revision_ != revision_) return Result::Stale;
        if (!valid(draft.value_)) return Result::InvalidValue;
        if (draft.value_ == value_) return Result::NoChange;
        if (revision_ == (std::numeric_limits<std::uint32_t>::max)()) return Result::Exhausted;

        // All checks above this point leave state untouched. These scalar
        // assignments cannot throw. No synchronization or durable save implied.
        value_ = draft.value_;
        ++revision_;
        dirty_ = true;
        return Result::Changed;
    }
    int value() const { return value_; }
    std::uint32_t revision() const { return revision_; }
    bool dirty() const { return dirty_; }
private:
    static bool valid(int value) { return value >= 0 && value <= 100; }
    static int checked_initial(int value) {
        if (!valid(value)) throw std::invalid_argument("invalid initial value");
        return value;
    }
    int value_;
    std::uint32_t revision_;
    bool dirty_ = false;
    const std::shared_ptr<const Session> session_;
};
} // namespace example

int main() {
    using example::Store;
    using R = Store::Result;
    unsigned total = 0, passed = 0;
    const auto check = [&](bool ok, const char* label) {
        ++total;
        if (ok) ++passed;
        else std::cerr << "FAILED " << label << '\n';
    };
    const auto unchanged = [](const Store& s, int v, std::uint32_t r, bool dirty) {
        return s.value() == v && s.revision() == r && s.dirty() == dirty;
    };
    Store a(40), b(40);
    check(unchanged(a, 40, 0, false), "initial");
    check(a.apply(Store::Draft{}) == R::InvalidDraft, "default draft");
    check(unchanged(a, 40, 0, false), "default unchanged");
    check(b.apply(a.draft(50)) == R::WrongSession, "different live store");
    check(unchanged(b, 40, 0, false), "wrong owner unchanged");
    check(a.apply(a.draft(-1)) == R::InvalidValue, "negative");
    check(a.apply(a.draft(101)) == R::InvalidValue, "above bound");
    check(unchanged(a, 40, 0, false), "invalid unchanged");
    check(a.apply(a.draft(40)) == R::NoChange, "clean no-op");
    check(unchanged(a, 40, 0, false), "clean no-op unchanged");
    const auto stale_change = a.draft(60);
    const auto stale_noop = a.draft(50);
    auto current = a.draft(50);
    check(a.apply(current) == R::Changed, "first commit");
    check(unchanged(a, 50, 1, true), "first complete");
    check(a.apply(stale_change) == R::Stale, "stale change");
    check(a.apply(stale_noop) == R::Stale, "stale even if no-op");
    check(a.apply(current) == R::Stale, "consumed revision");
    check(unchanged(a, 50, 1, true), "stale unchanged");
    check(a.apply(a.draft(50)) == R::NoChange && unchanged(a, 50, 1, true), "dirty no-op");
    check(a.apply(a.draft(0)) == R::Changed && unchanged(a, 0, 2, true), "lower bound");
    check(a.apply(a.draft(100)) == R::Changed && unchanged(a, 100, 3, true), "upper bound");

    // Reopen in the same inline storage; no lifetime token is held by Draft.
    std::optional<Store> slot;
    slot.emplace(20, 7);
    const auto expired = slot->draft(21);
    const auto first_address = reinterpret_cast<std::uintptr_t>(&*slot);
    slot.reset();
    slot.emplace(20, 7);
    check(reinterpret_cast<std::uintptr_t>(&*slot) == first_address, "same storage");
    check(slot->apply(expired) == R::WrongSession, "same address and revision, new session");
    check(unchanged(*slot, 20, 7, false), "reopened unchanged");
    check(slot->apply(slot->draft(21)) == R::Changed && unchanged(*slot, 21, 8, true), "new session usable");
    const auto max = (std::numeric_limits<std::uint32_t>::max)();
    Store last(1, max - 1);
    check(last.apply(last.draft(2)) == R::Changed && unchanged(last, 2, max, true), "last revision");
    check(last.apply(last.draft(3)) == R::Exhausted && unchanged(last, 2, max, true), "no wrap");
    check(last.apply(last.draft(2)) == R::NoChange && unchanged(last, 2, max, true), "max no-op");
    Store clean_max(1, max);
    check(clean_max.apply(clean_max.draft(1)) == R::NoChange && unchanged(clean_max, 1, max, false), "max clean no-op");
    bool refused = false;
    try { Store malformed(101); } catch (const std::invalid_argument&) { refused = true; }
    check(refused, "invalid snapshot");
    const auto cancelled = a.draft(22);
    (void)cancelled; // no apply: no state changes
    check(unchanged(a, 100, 3, true), "cancel");
    std::cout << "TOTAL " << passed << '/' << total << '\n';
    return passed == total ? 0 : 1;
}
