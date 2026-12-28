#include <array>
#include <cstddef>
#include <iostream>
#include <memory_resource>
#include <stdexcept>
#include <vector>

struct Counts {
    std::size_t alloc = 0, free = 0;
};

class CountingResource final : public std::pmr::memory_resource {
    std::pmr::memory_resource* upstream_ = std::pmr::new_delete_resource();
public:
    Counts calls;
private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        void* p = upstream_->allocate(bytes, alignment);
        ++calls.alloc;
        return p;
    }
    void do_deallocate(void* p, std::size_t bytes,
                       std::size_t alignment) override {
        upstream_->deallocate(p, bytes, alignment);
        ++calls.free;
    }
    bool do_is_equal(const std::pmr::memory_resource& other)
        const noexcept override { return this == &other; }
};

struct Record {
    std::array<int, 16> trace{};
    std::size_t used = 0;
    unsigned nested_rejections = 0;
    void append(int n) { trace.at(used++) = n; }
};

class Dispatcher {
public:
    using Callback = void (*)(Dispatcher&, Record&, int);
private:
    class DispatchGuard {
        bool& busy_;
    public:
        explicit DispatchGuard(bool& busy) : busy_(busy) { busy_ = true; }
        ~DispatchGuard() { busy_ = false; }
    };
    struct ClearBatch {
        std::vector<int>& pending;
        ~ClearBatch() { pending.clear(); }
    };
    CountingResource& resource_;
    bool skip_idle_;
    bool busy_ = false;
    std::vector<Callback> callbacks_;
    std::vector<int> pending_;
    std::size_t drains_ = 0;
public:
    Dispatcher(CountingResource& resource, bool skip_idle)
        : resource_(resource), skip_idle_(skip_idle) {}
    void subscribe(Callback cb) {
        if (!cb) throw std::invalid_argument("null callback");
        callbacks_.push_back(cb);
    }
    bool enqueue(int value) {
        if (busy_) return false; // fixed batch: no enqueue during dispatch
        pending_.push_back(value);
        return true;
    }
    std::size_t drains() const { return drains_; }
    std::size_t queued() const { return pending_.size(); }
    std::size_t retained_capacity() const { return pending_.capacity(); }

    bool drain(Record& record) {
        if (busy_) return false;
        DispatchGuard guard{busy_};
        ++drains_; // counts accepted attempts, even idle or throwing
        if (skip_idle_ && pending_.empty()) return true;

        std::pmr::vector<Callback> snapshot{&resource_};
        snapshot.assign(callbacks_.begin(), callbacks_.end());
        if (pending_.empty()) return true;

        // No event was consumed if snapshot construction threw.
        ClearBatch consume{pending_};
        for (int event : pending_)
            for (Callback cb : snapshot) cb(*this, record, event);
        return true;
    }
};

void require(bool ok, const char* what) {
    if (!ok) throw std::runtime_error(what);
}
void first(Dispatcher& d, Record& r, int n) {
    r.append(n);
    if (!d.drain(r)) ++r.nested_rejections;
    require(!d.enqueue(999), "enqueue during drain must be rejected");
}
void second(Dispatcher&, Record& r, int n) {
    r.append(-n);
    if (n == 9) throw std::logic_error("intentional callback exception");
}
void late(Dispatcher&, Record& r, int n) { r.append(100 + n); }
void install_late(Dispatcher& d, Record&, int n) {
    if (n == 1) d.subscribe(late);
}

Counts delta(Counts before, Counts after) {
    return {after.alloc - before.alloc, after.free - before.free};
}
struct Result { Counts idle, active, thrown, recovered; Record record; };

Result exercise(bool skip_idle) {
    CountingResource resource; // outlives dispatcher and all snapshots
    Dispatcher d{resource, skip_idle};
    d.subscribe(first);
    d.subscribe(second);
    d.subscribe(install_late);
    Result result{};
    auto& r = result.record;

    require(d.enqueue(1) && d.enqueue(2), "warm enqueue");
    const auto capacity = d.retained_capacity();
    const auto active_before = resource.calls;
    require(d.drain(r), "active drain");
    result.active = delta(active_before, resource.calls);
    require(d.queued() == 0 && d.retained_capacity() == capacity,
            "active drain must clear size, retain capacity");
    require(r.used == 4 && r.nested_rejections == 2, "active count");
    require(r.trace[0] == 1 && r.trace[1] == -1 &&
            r.trace[2] == 2 && r.trace[3] == -2, "snapshot order");

    // Four registered callbacks, zero queued events, retained queue capacity.
    const auto idle_before = resource.calls;
    for (int i = 0; i < 100; ++i) require(d.drain(r), "idle drain");
    result.idle = delta(idle_before, resource.calls);
    require(d.drains() == 101 && r.used == 4 &&
            d.queued() == 0 && d.retained_capacity() == capacity,
            "idle semantics or retained capacity changed");

    require(d.enqueue(9) && d.enqueue(8), "throwing enqueue");
    const auto throw_before = resource.calls;
    bool caught = false;
    try { d.drain(r); }
    catch (const std::logic_error&) { caught = true; }
    result.thrown = delta(throw_before, resource.calls);
    require(caught && d.drains() == 102 && d.queued() == 0 &&
            d.retained_capacity() == capacity && r.used == 6 &&
            r.trace[4] == 9 && r.trace[5] == -9,
            "throw policy must clear abandoned batch and propagate");

    require(d.enqueue(3), "recovery enqueue");
    const auto recovery_before = resource.calls;
    require(d.drain(r), "RAII recovery");
    result.recovered = delta(recovery_before, resource.calls);
    require(d.drains() == 103 && d.queued() == 0 &&
            d.retained_capacity() == capacity && r.used == 9 &&
            r.nested_rejections == 4 && r.trace[6] == 3 &&
            r.trace[7] == -3 && r.trace[8] == 103,
            "recovery callback order or behavior");
    return result;
}

bool equal(Counts a, Counts b) {
    return a.alloc == b.alloc && a.free == b.free;
}
int main() {
    const auto baseline = exercise(false);
    const auto candidate = exercise(true);
    require(baseline.idle.alloc > 0 && baseline.idle.free > 0 &&
            baseline.idle.alloc == baseline.idle.free, "uncalibrated baseline");
    require(candidate.idle.alloc == 0 && candidate.idle.free == 0,
            "candidate idle snapshot allocation");
    for (auto counts : {baseline.active, baseline.thrown, baseline.recovered})
        require(counts.alloc > 0 && counts.alloc == counts.free,
                "uncalibrated active snapshot");
    require(equal(baseline.active, candidate.active) &&
            equal(baseline.thrown, candidate.thrown) &&
            equal(baseline.recovered, candidate.recovered) &&
            baseline.record.trace == candidate.record.trace &&
            baseline.record.used == candidate.record.used &&
            baseline.record.nested_rejections ==
                candidate.record.nested_rejections, "behavior changed");
    std::cout << "baseline idle: " << baseline.idle.alloc << " allocations, "
              << baseline.idle.free << " deallocations\n"
              << "candidate idle: " << candidate.idle.alloc << " allocations, "
              << candidate.idle.free << " deallocations\n"
              << "matching active, throwing and recovery controls\n";
}
