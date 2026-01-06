#ifndef OPENSSE_METRICS_HPP
#define OPENSSE_METRICS_HPP

#include <string>
#include <vector>
#include <cstdint>
#include <chrono>

namespace opensse_bench {

/**
 * System information
 */
struct SystemInfo {
    std::string os_name;
    std::string os_version;
    std::string kernel_version;
    std::string cpu_model;
    int cpu_cores;
    int cpu_threads;
    uint64_t ram_bytes;
    std::string compiler;
    std::string compiler_version;
    std::string openssl_version;
};

/**
 * Dataset statistics
 */
struct DatasetInfo {
    std::string path;
    int total_documents;
    int unique_keywords;
    int total_pairs;  // keyword-document pairs
    double avg_keywords_per_doc;
    std::string source;  // e.g., "synthetic_ehealth_v1"
};

/**
 * Timing statistics for a measurement
 */
struct TimingStats {
    double mean_ms;
    double std_ms;
    double min_ms;
    double max_ms;
    double median_ms;
    double p95_ms;
    double p99_ms;
    int samples;
    
    /**
     * Compute statistics from raw timing data
     * @param timings Vector of timing measurements in nanoseconds
     */
    static TimingStats compute(const std::vector<int64_t>& timings_ns);
};

/**
 * Metrics for a single query
 */
struct QueryMetrics {
    std::string keyword;
    std::string query_type = "single";  // "single", "AND", "OR"
    int expected_results;
    int actual_results;
    bool correct;
    TimingStats timing;
    size_t trapdoor_size_bytes;
    size_t response_size_bytes;
};

/**
 * Index building metrics
 */
struct IndexMetrics {
    double time_ms;
    size_t size_bytes;
    size_t num_entries;
    size_t num_keywords;
    double entries_per_second;
};

/**
 * Memory usage metrics
 */
struct MemoryMetrics {
    size_t peak_rss_bytes;
    size_t current_rss_bytes;
    size_t heap_used_bytes;
    size_t index_memory_bytes;
};

/**
 * Security analysis results
 */
struct SecurityMetrics {
    bool forward_privacy;
    bool backward_privacy;
    std::string backward_type;
    bool search_pattern_leakage;
    bool access_pattern_leakage;
    bool volume_hiding;
    std::vector<std::string> notes;
};

/**
 * Results for a single scheme
 */
struct SchemeResults {
    std::string scheme_name;
    std::string scheme_type;
    IndexMetrics index;
    std::vector<QueryMetrics> queries;
    MemoryMetrics memory;
    SecurityMetrics security;
    
    // Computed aggregates
    double avg_search_ms;
    double median_search_ms;
    double p95_search_ms;
    double throughput_qps;
    double correctness_ratio;
};

/**
 * Complete benchmark results
 */
struct BenchmarkResults {
    // Metadata
    std::string tool_name = "OpenSSE Benchmark";
    std::string tool_version = "1.0.0";
    std::string language = "C++17";
    std::string timestamp;
    
    // System and dataset info
    SystemInfo system;
    DatasetInfo dataset;
    
    // Results per scheme
    std::vector<SchemeResults> schemes;
    
    // Cross-scheme comparison
    std::string fastest_indexing;
    std::string fastest_search;
    std::string smallest_index;
    std::string best_security;
};

/**
 * Get current timestamp in ISO 8601 format
 */
std::string get_timestamp();

/**
 * Get current memory usage
 */
MemoryMetrics get_memory_usage();

/**
 * Format bytes as human-readable string
 */
std::string format_bytes(size_t bytes);

/**
 * Format duration as human-readable string
 */
std::string format_duration_ms(double ms);

} // namespace opensse_bench

#endif // OPENSSE_METRICS_HPP
