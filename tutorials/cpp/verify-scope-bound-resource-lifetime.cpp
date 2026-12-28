#include <array>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>

struct AcquisitionError {};
struct WorkError {};

// A deterministic, in-memory resource fixture: no OS handles or heap leases.
class Pool {
public:
    struct Slot { bool live = false; };
private:
    std::array<Slot, 2> slots_{};
    unsigned attempts_ = 0;
    unsigned fail_on_;
public:
    unsigned acquired = 0;
    unsigned released = 0;
    unsigned invalid_releases = 0;
    std::array<unsigned, 8> release_order{};

    explicit Pool(unsigned fail_on = 0) : fail_on_(fail_on) {}
    Pool(const Pool&) = delete;
    Pool& operator=(const Pool&) = delete;

    Slot* acquire() {
        if (++attempts_ == fail_on_) throw AcquisitionError{};
        for (auto& slot : slots_) {
            if (!slot.live) {
                slot.live = true;
                ++acquired;
                return &slot;
            }
        }
        throw AcquisitionError{};
    }

    void release(Slot* handle) noexcept {
        for (unsigned i = 0; i < slots_.size(); ++i) {
            if (handle == &slots_[i] && slots_[i].live) {
                slots_[i].live = false;
                if (released < release_order.size())
                    release_order[released] = i;
                ++released;
                return;
            }
        }
        ++invalid_releases;
    }

    unsigned live() const noexcept {
        unsigned n = 0;
        for (const auto& slot : slots_)
            if (slot.live) ++n;
        return n;
    }
};

struct ReturnToPool {
    Pool* pool; // borrowed; this pool must outlive its leases
    void operator()(Pool::Slot* slot) const noexcept { pool->release(slot); }
};
using Lease = std::unique_ptr<Pool::Slot, ReturnToPool>;

static_assert(!std::is_copy_constructible_v<Lease>);
static_assert(!std::is_copy_assignable_v<Lease>);
static_assert(std::is_nothrow_move_constructible_v<Lease>);
static_assert(std::is_nothrow_move_assignable_v<Lease>);

Lease acquire_lease(Pool& pool) {
    // The deleter and unique_ptr construction cannot throw after acquire().
    return Lease{pool.acquire(), ReturnToPool{&pool}};
}

bool balanced(const Pool& pool, unsigned expected) {
    return pool.live() == 0 && pool.acquired == expected &&
           pool.released == expected && pool.invalid_releases == 0;
}
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
void run_batch(Pool& pool, bool early_return, bool fail_work) {
    auto first = acquire_lease(pool);
    if (early_return) return;
    auto second = acquire_lease(pool);
    require(pool.live() == 2, "batch must hold two live leases");
    if (fail_work) throw WorkError{};
}

int positive_cases() {
    {
        Pool pool;
        run_batch(pool, false, false);
        require(balanced(pool, 2) && pool.release_order[0] == 1 &&
                pool.release_order[1] == 0, "normal scope order");
    }
    {
        Pool pool;
        run_batch(pool, true, false);
        require(balanced(pool, 1), "early return");
    }
    {
        Pool pool{2};
        bool caught = false;
        try { run_batch(pool, false, false); }
        catch (const AcquisitionError&) { caught = true; }
        require(caught && balanced(pool, 1), "partial acquisition");
    }
    {
        Pool pool;
        bool caught = false;
        try { run_batch(pool, false, true); }
        catch (const WorkError&) { caught = true; }
        require(caught && balanced(pool, 2) && pool.release_order[0] == 1 &&
                pool.release_order[1] == 0, "exception scope order");
    }
    {
        Pool pool;
        bool caught = false;
        try {
            auto owner = acquire_lease(pool);
            throw WorkError{};
        } catch (const WorkError&) { caught = true; }
        require(caught && balanced(pool, 1), "single-lease work exception");
    }
    {
        Pool pool;
        {
            auto a = acquire_lease(pool);
            auto b = acquire_lease(pool);
            auto moved = std::move(a);
            require(!a && moved && pool.live() == 2 && pool.released == 0,
                    "move construction transfers ownership");
            b = std::move(moved);
            require(!moved && b && pool.live() == 1 && pool.released == 1 &&
                    pool.release_order[0] == 1, "move assignment releases old lease");
            b.reset();
            require(!b && balanced(pool, 2) && pool.release_order[1] == 0,
                    "explicit reset releases transferred lease");
        }
        require(balanced(pool, 2), "moved-from and reset destructors are inert");
    }
    std::cout << "6 RAII lifetime cases passed\n";
    return EXIT_SUCCESS;
}

// Intentional defective manual-ownership baseline; run separately.
// Recover the fixture slot after recording the actual failed oracle.
int manual_negative() {
    Pool pool;
    auto* raw = pool.acquire();
    bool caught = false;
    try {
        throw WorkError{};
        pool.release(raw); // intentionally unreachable manual cleanup
    } catch (const WorkError&) { caught = true; }
    const bool failed_oracle = !balanced(pool, 1);
    const unsigned live = pool.live();
    const unsigned released = pool.released;
    pool.release(raw); // test-harness recovery, not baseline behavior
    require(caught && failed_oracle && live == 1 && released == 0 &&
            balanced(pool, 1), "negative control did not reproduce the defect");
    std::cerr << "expected manual regression: acquired=1 released=0 live=1\n";
    return EXIT_FAILURE;
}

int main(int argc, char* argv[]) {
    try {
        if (argc == 1) return positive_cases();
        if (argc == 2 && std::string_view{argv[1]} == "--manual-negative")
            return manual_negative();
        std::cerr << "usage: resource-lifetime [--manual-negative]\n";
        return 2;
    } catch (const std::exception& e) {
        std::cerr << "unexpected failure: " << e.what() << '\n';
    } catch (...) {
        std::cerr << "unexpected nonstandard exception\n";
    }
    return 2;
}
