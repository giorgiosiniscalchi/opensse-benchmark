/**
 * JSON Exporter Implementation
 */

#include "json_exporter.hpp"
#include <nlohmann/json.hpp>

#include <fstream>
#include <iomanip>

using json = nlohmann::json;

namespace opensse_bench {

void export_results_json(const BenchmarkResults& results, const std::string& filename) {
    json j;
    
    // Benchmark info
    j["benchmark_info"] = {
        {"tool", results.tool_name},
        {"version", results.tool_version},
        {"language", results.language},
        {"timestamp", results.timestamp},
        {"system", {
            {"os", results.system.os_name},
            {"os_version", results.system.os_version},
            {"kernel", results.system.kernel_version},
            {"cpu", results.system.cpu_model},
            {"cores", results.system.cpu_cores},
            {"threads", results.system.cpu_threads},
            {"ram_bytes", results.system.ram_bytes},
            {"compiler", results.system.compiler},
            {"compiler_version", results.system.compiler_version},
            {"openssl_version", results.system.openssl_version}
        }}
    };
    
    // Dataset info
    j["dataset"] = {
        {"path", results.dataset.path},
        {"documents", results.dataset.total_documents},
        {"unique_keywords", results.dataset.unique_keywords},
        {"total_pairs", results.dataset.total_pairs},
        {"avg_keywords_per_doc", results.dataset.avg_keywords_per_doc},
        {"source", results.dataset.source}
    };
    
    // Schemes
    j["schemes"] = json::array();
    
    for (const auto& scheme : results.schemes) {
        json s;
        s["name"] = scheme.scheme_name;
        s["type"] = scheme.scheme_type;
        
        s["setup"] = {
            {"time_ms", scheme.index.time_ms},
            {"size_bytes", scheme.index.size_bytes},
            {"entries", scheme.index.num_entries},
            {"keywords", scheme.index.num_keywords},
            {"entries_per_second", scheme.index.entries_per_second}
        };
        
        s["queries"] = json::array();
        for (const auto& q : scheme.queries) {
            s["queries"].push_back({
                {"keyword", q.keyword},
                {"type", q.query_type},
                {"expected_results", q.expected_results},
                {"actual_results", q.actual_results},
                {"correct", q.correct},
                {"timing", {
                    {"mean_ms", q.timing.mean_ms},
                    {"std_ms", q.timing.std_ms},
                    {"min_ms", q.timing.min_ms},
                    {"max_ms", q.timing.max_ms},
                    {"median_ms", q.timing.median_ms},
                    {"p95_ms", q.timing.p95_ms},
                    {"p99_ms", q.timing.p99_ms},
                    {"samples", q.timing.samples}
                }},
                {"trapdoor_size_bytes", q.trapdoor_size_bytes},
                {"response_size_bytes", q.response_size_bytes}
            });
        }
        
        s["aggregates"] = {
            {"avg_search_ms", scheme.avg_search_ms},
            {"median_search_ms", scheme.median_search_ms},
            {"p95_search_ms", scheme.p95_search_ms},
            {"throughput_qps", scheme.throughput_qps},
            {"correctness_ratio", scheme.correctness_ratio}
        };
        
        s["memory"] = {
            {"peak_rss_bytes", scheme.memory.peak_rss_bytes},
            {"current_rss_bytes", scheme.memory.current_rss_bytes},
            {"heap_used_bytes", scheme.memory.heap_used_bytes},
            {"index_memory_bytes", scheme.memory.index_memory_bytes}
        };
        
        s["security"] = {
            {"forward_privacy", scheme.security.forward_privacy},
            {"backward_privacy", scheme.security.backward_privacy},
            {"backward_type", scheme.security.backward_type},
            {"search_pattern_leakage", scheme.security.search_pattern_leakage},
            {"access_pattern_leakage", scheme.security.access_pattern_leakage},
            {"volume_hiding", scheme.security.volume_hiding}
        };
        
        j["schemes"].push_back(s);
    }
    
    // Comparison summary
    j["comparison"] = {
        {"fastest_indexing", results.fastest_indexing},
        {"fastest_search", results.fastest_search},
        {"smallest_index", results.smallest_index},
        {"best_security", results.best_security}
    };
    
    // Write to file
    std::ofstream file(filename);
    file << std::setw(2) << j << std::endl;
}

void export_comparison_csv(const BenchmarkResults& results, const std::string& filename) {
    std::ofstream file(filename);
    
    // Header
    file << "Scheme,Type,Index Time (ms),Index Size (bytes),Avg Search (ms),"
         << "Median Search (ms),P95 Search (ms),Throughput (qps),"
         << "Forward Privacy,Backward Privacy\n";
    
    // Data rows
    for (const auto& scheme : results.schemes) {
        file << scheme.scheme_name << ","
             << scheme.scheme_type << ","
             << std::fixed << std::setprecision(2) << scheme.index.time_ms << ","
             << scheme.index.size_bytes << ","
             << std::setprecision(3) << scheme.avg_search_ms << ","
             << scheme.median_search_ms << ","
             << scheme.p95_search_ms << ","
             << std::setprecision(1) << scheme.throughput_qps << ","
             << (scheme.security.forward_privacy ? "Yes" : "No") << ","
             << (scheme.security.backward_privacy ? "Yes" : "No") << "\n";
    }
}

} // namespace opensse_bench
