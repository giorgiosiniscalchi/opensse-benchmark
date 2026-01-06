/**
 * Metrics Implementation
 */

#include "metrics.hpp"

#include <algorithm>
#include <numeric>
#include <cmath>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <fstream>

#ifdef __linux__
#include <sys/resource.h>
#include <unistd.h>
#endif

namespace opensse_bench {

// ============================================================================
// TimingStats
// ============================================================================

TimingStats TimingStats::compute(const std::vector<int64_t>& timings_ns) {
    TimingStats stats;
    stats.samples = static_cast<int>(timings_ns.size());
    
    if (timings_ns.empty()) {
        return stats;
    }
    
    // Convert to milliseconds
    std::vector<double> timings_ms;
    timings_ms.reserve(timings_ns.size());
    for (int64_t ns : timings_ns) {
        timings_ms.push_back(static_cast<double>(ns) / 1'000'000.0);
    }
    
    // Sort for percentiles
    std::vector<double> sorted = timings_ms;
    std::sort(sorted.begin(), sorted.end());
    
    // Min, max
    stats.min_ms = sorted.front();
    stats.max_ms = sorted.back();
    
    // Mean
    double sum = std::accumulate(timings_ms.begin(), timings_ms.end(), 0.0);
    stats.mean_ms = sum / timings_ms.size();
    
    // Standard deviation
    double sq_sum = 0.0;
    for (double t : timings_ms) {
        sq_sum += (t - stats.mean_ms) * (t - stats.mean_ms);
    }
    stats.std_ms = std::sqrt(sq_sum / timings_ms.size());
    
    // Median (P50)
    size_t mid = sorted.size() / 2;
    if (sorted.size() % 2 == 0) {
        stats.median_ms = (sorted[mid - 1] + sorted[mid]) / 2.0;
    } else {
        stats.median_ms = sorted[mid];
    }
    
    // P95
    size_t p95_idx = static_cast<size_t>(sorted.size() * 0.95);
    stats.p95_ms = sorted[std::min(p95_idx, sorted.size() - 1)];
    
    // P99
    size_t p99_idx = static_cast<size_t>(sorted.size() * 0.99);
    stats.p99_ms = sorted[std::min(p99_idx, sorted.size() - 1)];
    
    return stats;
}

// ============================================================================
// Utility Functions
// ============================================================================

std::string get_timestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::stringstream ss;
    ss << std::put_time(std::gmtime(&time), "%Y-%m-%dT%H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count() << 'Z';
    
    return ss.str();
}

MemoryMetrics get_memory_usage() {
    MemoryMetrics mem = {};
    
#ifdef __linux__
    // Read from /proc/self/status
    std::ifstream status("/proc/self/status");
    std::string line;
    
    while (std::getline(status, line)) {
        if (line.find("VmRSS:") == 0) {
            std::istringstream iss(line.substr(6));
            size_t kb;
            iss >> kb;
            mem.current_rss_bytes = kb * 1024;
        } else if (line.find("VmHWM:") == 0) {
            std::istringstream iss(line.substr(6));
            size_t kb;
            iss >> kb;
            mem.peak_rss_bytes = kb * 1024;
        }
    }
    
    // Get heap usage from rusage
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        mem.heap_used_bytes = usage.ru_maxrss * 1024;
    }
#endif
    
    return mem;
}

std::string format_bytes(size_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    int unit_idx = 0;
    double size = static_cast<double>(bytes);
    
    while (size >= 1024.0 && unit_idx < 4) {
        size /= 1024.0;
        unit_idx++;
    }
    
    std::stringstream ss;
    ss << std::fixed << std::setprecision(unit_idx > 0 ? 2 : 0) << size << " " << units[unit_idx];
    return ss.str();
}

std::string format_duration_ms(double ms) {
    std::stringstream ss;
    
    if (ms < 1.0) {
        ss << std::fixed << std::setprecision(3) << (ms * 1000.0) << " µs";
    } else if (ms < 1000.0) {
        ss << std::fixed << std::setprecision(2) << ms << " ms";
    } else {
        ss << std::fixed << std::setprecision(2) << (ms / 1000.0) << " s";
    }
    
    return ss.str();
}

} // namespace opensse_bench
