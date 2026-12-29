// Original C++17 teaching fixture: deterministic joined-worker ownership.
#include <atomic>
#include <condition_variable>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <type_traits>

struct MetricsSink {
    std::atomic<int> acquired{0}, released{0}, live{0};
    std::atomic<int> launched{0}, started{0}, exited{0}, joined{0};
    std::atomic<int> release_before_join{0}, observed{0};
};

struct Buffer {
    MetricsSink& metrics;
    int values[4]{19, 23, 0, 0};

    explicit Buffer(MetricsSink& m) noexcept : metrics(m) {
        ++metrics.acquired;
        ++metrics.live;
    }
    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;
    ~Buffer() noexcept {
        if (metrics.launched.load() != metrics.joined.load())
            ++metrics.release_before_join;
        --metrics.live;
        ++metrics.released;
    }
};

class SessionRunner {
public:
    // Use a fresh, dedicated MetricsSink for each fixture SessionRunner.
    // The borrowed sink must outlive construction, worker use and shutdown.
    explicit SessionRunner(MetricsSink& metrics, bool fail_before_launch = false)
        : metrics_(metrics), buffer_(std::make_unique<Buffer>(metrics_)) {
        if (fail_before_launch)
            throw std::runtime_error("injected before launch");
        // All dependencies are constructed; no fallible work after launch.
        worker_ = std::thread([this] { run(); });
        ++metrics_.launched;
    }

    SessionRunner(const SessionRunner&) = delete;
    SessionRunner& operator=(const SessionRunner&) = delete;
    SessionRunner(SessionRunner&&) = delete;
    SessionRunner& operator=(SessionRunner&&) = delete;

    // Owner-thread methods only; concurrent shutdown and self-join are invalid.
    void wait_started() {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this] { return entered_; });
    }

    void shutdown() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stop_ = true;
        }
        cv_.notify_all();
        // Do not hold the mutex while joining.
        if (worker_.joinable()) {
            worker_.join();
            ++metrics_.joined;
        }
    }

    ~SessionRunner() noexcept {
        try {
            shutdown();
        } catch (...) {
            // No safe destruction of borrowed worker state if join fails.
            std::terminate();
        }
    }

private:
    void run() {
        ++metrics_.started;
        metrics_.observed.store(buffer_->values[0] + buffer_->values[1]);
        {
            std::unique_lock<std::mutex> lock(mutex_);
            entered_ = true;
            cv_.notify_all();
            cv_.wait(lock, [this] { return stop_; });
        }
        ++metrics_.exited;
    }

    MetricsSink& metrics_;
    std::unique_ptr<Buffer> buffer_;
    std::mutex mutex_;
    std::condition_variable cv_;
    bool stop_ = false;
    bool entered_ = false;
    std::thread worker_; // declared last; destroyed before dependencies
};

static_assert(!std::is_copy_constructible_v<SessionRunner>);
static_assert(!std::is_move_constructible_v<SessionRunner>);

bool balanced(const MetricsSink& m, int workers) {
    return m.acquired.load() == 1 && m.released.load() == 1 &&
           m.live.load() == 0 && m.launched.load() == workers &&
           m.started.load() == workers && m.exited.load() == workers &&
           m.joined.load() == workers && m.release_before_join.load() == 0 &&
           m.observed.load() == (workers ? 42 : 0);
}

void require(bool ok, const char* what) {
    if (!ok) throw std::runtime_error(what);
}

int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string_view(argv[1]) == "--negative") {
            MetricsSink m;
            {
                SessionRunner runner(m);
                runner.wait_started();
                // Calibrate the oracle on an intentionally still-live owner.
                // Scope exit below still joins and frees the real fixture.
                require(!balanced(m, 1), "negative oracle missed live state");
                require(m.live.load() == 1 && m.joined.load() == 0,
                        "negative fixture not live");
            }
            require(balanced(m, 1), "negative fixture cleanup");
            std::cerr << "expected live-state regression: live=1 joined=0\n";
            return 1;
        }
        require(argc == 1, "invalid arguments");
        {
            MetricsSink m;
            { SessionRunner runner(m); runner.wait_started();
              require(m.live.load() == 1 && m.observed.load() == 42,
                      "normal fixture not active"); }
            require(balanced(m, 1), "normal scope cleanup");
        }
        {
            MetricsSink m;
            { SessionRunner runner(m); runner.wait_started();
              runner.shutdown(); runner.shutdown();
              require(m.joined.load() == 1 && m.exited.load() == 1 &&
                      m.live.load() == 1, "explicit repeat shutdown"); }
            require(balanced(m, 1), "explicit shutdown cleanup");
        }
        {
            MetricsSink m;
            bool refused = false;
            try { SessionRunner runner(m, true); }
            catch (const std::runtime_error& e) {
                refused = std::string_view(e.what()) == "injected before launch";
            }
            require(refused && balanced(m, 0), "partial construction rollback");
        }
        {
            MetricsSink m;
            bool caught = false;
            try {
                SessionRunner runner(m); runner.wait_started();
                throw std::runtime_error("injected caller failure");
            } catch (const std::runtime_error& e) {
                caught = std::string_view(e.what()) == "injected caller failure";
            }
            require(caught && balanced(m, 1), "caller exception cleanup");
        }
        {
            MetricsSink m;
            { SessionRunner runner(m); } // entry/stop order is not forced
            require(balanced(m, 1), "immediate destruction cleanup");
        }
        std::cout << "5 joined-worker ownership cases passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "unexpected fixture failure: " << e.what() << '\n';
        return EXIT_FAILURE;
    }
}
