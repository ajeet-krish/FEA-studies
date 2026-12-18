#pragma once
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>

#ifdef _OPENMP
#include <omp.h>
#endif

#ifdef __APPLE__
#include <mach/mach.h>
#include <sys/resource.h>
#include <libproc.h>
#elif defined(__linux__)
#include <sys/resource.h>
#include <unistd.h>
#endif

// ==========================================================================
// RUNTIME SAFETY -- thread caps, deadlines, cancellation, memory telemetry
// ==========================================================================

namespace runtime {

enum class Profile { ECO, BALANCED, MAX };

struct Budget {
    Profile profile = Profile::BALANCED;
    int threads = 1;
    int memory_mb = 4096;
    double wall_timeout_s = 600.0;
};

inline int hardware_threads() {
    unsigned n = std::thread::hardware_concurrency();
    return n > 0 ? static_cast<int>(n) : 1;
}

inline bool parse_profile(const std::string& s, Profile& out) {
    if (s == "eco") { out = Profile::ECO; return true; }
    if (s == "balanced") { out = Profile::BALANCED; return true; }
    if (s == "max") { out = Profile::MAX; return true; }
    return false;
}

inline const char* profile_name(Profile p) {
    switch (p) {
        case Profile::ECO: return "eco";
        case Profile::BALANCED: return "balanced";
        case Profile::MAX: return "max";
    }
    return "balanced";
}

// Safe defaults: never claim every hardware thread. Eco leaves most cores free,
// balanced uses half, max leaves two threads for the OS and other apps.
inline Budget profile_budget(Profile p) {
    const int hw = hardware_threads();
    Budget b;
    b.profile = p;
    switch (p) {
        case Profile::ECO:
            b.threads = std::max(1, std::min(2, hw / 4));
            b.memory_mb = 2048;
            b.wall_timeout_s = 300.0;
            break;
        case Profile::MAX:
            b.threads = std::max(1, hw - 2);
            b.memory_mb = 8192;
            b.wall_timeout_s = 1200.0;
            break;
        case Profile::BALANCED:
        default:
            b.threads = std::max(1, hw / 2);
            b.memory_mb = 4096;
            b.wall_timeout_s = 600.0;
            break;
    }
    return b;
}

inline void set_threads(int n) {
#ifdef _OPENMP
    if (n > 0) {
        omp_set_dynamic(0);
        omp_set_max_active_levels(1);
        omp_set_num_threads(n);
    }
#else
    (void)n;
#endif
}

inline int active_threads() {
#ifdef _OPENMP
    return omp_get_max_threads();
#else
    return 1;
#endif
}

inline int current_team_size() {
#ifdef _OPENMP
    return omp_get_num_threads();
#else
    return 1;
#endif
}

// Install low-spin wait policy defaults once, before the first parallel region.
inline void init_process_defaults() {
    static std::atomic<bool> done{false};
    if (done.exchange(true)) return;
    // setenv with overwrite=0: respect an explicit user choice.
    setenv("OMP_WAIT_POLICY", "PASSIVE", 0);
    setenv("GOMP_SPINCOUNT", "0", 0);
    setenv("KMP_BLOCKTIME", "0", 0);
    int default_threads = profile_budget(Profile::BALANCED).threads;
    if (const char* env = std::getenv("OMP_NUM_THREADS")) {
        char* end = nullptr;
        long v = std::strtol(env, &end, 10);
        if (end != env && v > 0) {
            default_threads = std::max(1, std::min(static_cast<int>(v), hardware_threads()));
        }
    }
    set_threads(default_threads);
}

// Runs before main in every translation unit that includes this header, so
// even benchmark mains that never construct a SolverConfig stay capped.
struct Bootstrap {
    Bootstrap() { init_process_defaults(); }
};
inline Bootstrap g_bootstrap;

struct ScopedThreads {
    int previous = 0;
    bool changed = false;

    explicit ScopedThreads(int n) {
        if (n > 0) {
            previous = active_threads();
            if (n != previous) {
                set_threads(n);
                changed = true;
            }
        }
    }
    ScopedThreads(const ScopedThreads&) = delete;
    ScopedThreads& operator=(const ScopedThreads&) = delete;
    ~ScopedThreads() {
        if (changed) set_threads(previous);
    }
};

// ------------------------------------------------------------------
// Cancellation and wall-clock deadline
// ------------------------------------------------------------------
struct CancellationToken {
    std::atomic<bool> cancelled{false};
    void cancel() { cancelled.store(true, std::memory_order_relaxed); }
    bool is_cancelled() const { return cancelled.load(std::memory_order_relaxed); }
};

enum class InterruptReason { CANCELLED, TIMED_OUT, MEMORY_BUDGET };

inline const char* interrupt_code(InterruptReason r) {
    switch (r) {
        case InterruptReason::CANCELLED: return "cancelled";
        case InterruptReason::TIMED_OUT: return "timed_out";
        case InterruptReason::MEMORY_BUDGET: return "memory_budget_exceeded";
    }
    return "cancelled";
}

struct Interrupted : std::runtime_error {
    InterruptReason reason;
    Interrupted(InterruptReason r, const std::string& msg)
        : std::runtime_error(msg), reason(r) {}
};

struct Deadline {
    std::chrono::steady_clock::time_point start;
    double limit_s = 0.0;

    explicit Deadline(double seconds)
        : start(std::chrono::steady_clock::now()), limit_s(seconds) {}

    double elapsed_s() const {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    }
    bool enabled() const { return limit_s > 0.0; }
    bool expired() const { return limit_s > 0.0 && elapsed_s() >= limit_s; }
    double remaining_s() const {
        if (limit_s <= 0.0) return 1e30;
        return std::max(0.0, limit_s - elapsed_s());
    }
};

// Check both cancellation and deadline. Throws Interrupted on trigger.
inline void check_interrupt(const CancellationToken* token, const Deadline* deadline) {
    if (token && token->is_cancelled())
        throw Interrupted(InterruptReason::CANCELLED, "solve cancelled by request");
    if (deadline && deadline->expired())
        throw Interrupted(InterruptReason::TIMED_OUT,
                          "wall-time limit exceeded (" + std::to_string(deadline->limit_s) + " s)");
}

// Per-thread active control so solve loops can check without threading
// extra parameters through every call site.
inline thread_local const CancellationToken* tls_token = nullptr;
inline thread_local const Deadline* tls_deadline = nullptr;
inline thread_local long long tls_memory_budget_bytes = 0;

inline long long current_rss_bytes();
inline long long peak_rss_bytes();

inline void check_interrupt_now() {
    check_interrupt(tls_token, tls_deadline);
    if (tls_memory_budget_bytes > 0 && current_rss_bytes() > tls_memory_budget_bytes) {
        throw Interrupted(InterruptReason::MEMORY_BUDGET,
                          "memory budget exceeded during solve");
    }
}

struct ScopedControl {
    const CancellationToken* prev_token;
    const Deadline* prev_deadline;
    long long prev_budget;

    ScopedControl(const CancellationToken* token, const Deadline* deadline,
                  long long memory_budget_bytes)
        : prev_token(tls_token), prev_deadline(tls_deadline),
          prev_budget(tls_memory_budget_bytes) {
        tls_token = token;
        tls_deadline = deadline;
        tls_memory_budget_bytes = memory_budget_bytes;
    }
    ScopedControl(const ScopedControl&) = delete;
    ScopedControl& operator=(const ScopedControl&) = delete;
    ~ScopedControl() {
        tls_token = prev_token;
        tls_deadline = prev_deadline;
        tls_memory_budget_bytes = prev_budget;
    }
};

// ------------------------------------------------------------------
// Memory telemetry
// ------------------------------------------------------------------
inline long long current_rss_bytes() {
#ifdef __APPLE__
    mach_task_basic_info_data_t info;
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO,
                  reinterpret_cast<task_info_t>(&info), &count) == KERN_SUCCESS) {
        return static_cast<long long>(info.resident_size);
    }
    return 0;
#elif defined(__linux__)
    std::ifstream f("/proc/self/statm");
    long long size = 0, resident = 0;
    if (f >> size >> resident) {
        long long page = sysconf(_SC_PAGESIZE);
        return resident * page;
    }
    return 0;
#else
    return 0;
#endif
}

inline long long peak_rss_bytes() {
#if defined(__APPLE__) || defined(__linux__)
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
#ifdef __APPLE__
        return static_cast<long long>(ru.ru_maxrss);
#else
        return static_cast<long long>(ru.ru_maxrss) * 1024LL;
#endif
    }
#endif
    return current_rss_bytes();
}

inline long long current_rss_mb() { return current_rss_bytes() / (1024LL * 1024LL); }
inline long long peak_rss_mb() { return peak_rss_bytes() / (1024LL * 1024LL); }

// Resident set of another process (batch watchdog). Returns -1 if unavailable.
inline long long process_rss_bytes(long long pid) {
#ifdef __APPLE__
    struct rusage_info_v2 info;
    std::memset(&info, 0, sizeof(info));
    if (proc_pid_rusage(static_cast<int>(pid), RUSAGE_INFO_V2,
                        reinterpret_cast<rusage_info_t*>(&info)) == 0) {
        return static_cast<long long>(info.ri_resident_size);
    }
    return -1;
#elif defined(__linux__)
    std::ifstream f("/proc/" + std::to_string(pid) + "/statm");
    long long size = 0, resident = 0;
    if (f >> size >> resident) {
        long long page = sysconf(_SC_PAGESIZE);
        return resident * page;
    }
    return -1;
#else
    (void)pid;
    return -1;
#endif
}

inline long long process_rss_mb(long long pid) {
    long long b = process_rss_bytes(pid);
    return b >= 0 ? b / (1024LL * 1024LL) : -1;
}

// ------------------------------------------------------------------
// Human-readable summary used in result.json and tests
// ------------------------------------------------------------------
inline std::string telemetry_json() {
    std::ostringstream os;
    os << "{\"peak_rss_mb\":" << peak_rss_mb()
       << ",\"current_rss_mb\":" << current_rss_mb()
       << ",\"threads_active\":" << active_threads()
       << ",\"hardware_threads\":" << hardware_threads() << "}";
    return os.str();
}

}  // namespace runtime
