#ifndef OPENSSE_BENCHMARK_HPP
#define OPENSSE_BENCHMARK_HPP

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <functional>

#include "dataset_loader.hpp"
#include "metrics.hpp"
#include "schemes.hpp"

namespace opensse_bench {

/**
 * Configuration for benchmark execution
 */
struct BenchmarkConfig {
    std::string data_path = "./dataset/data";
    std::string output_path = "./results";
    std::vector<std::string> schemes = {"diana", "baseline"};
    int warmup_iterations = 5;
    int measurement_iterations = 10;
    bool enable_security_analysis = false;
    bool verbose = false;
    int num_threads = 0;  // 0 = auto-detect
    std::string db_path = "/tmp/opensse_bench";
};

/**
 * Main benchmark runner class
 */
class BenchmarkRunner {
public:
    explicit BenchmarkRunner(const BenchmarkConfig& config);
    ~BenchmarkRunner();
    
    // Delete copy/move for safety
    BenchmarkRunner(const BenchmarkRunner&) = delete;
    BenchmarkRunner& operator=(const BenchmarkRunner&) = delete;
    
    /**
     * Load dataset from disk
     * @return true if successful
     */
    bool load_dataset();
    
    /**
     * Run benchmarks for all configured schemes
     * @return Combined results for all schemes
     */
    BenchmarkResults run();
    
    /**
     * Run benchmark for a specific scheme
     * @param scheme_name Name of the scheme to benchmark
     * @return Results for this scheme
     */
    SchemeResults run_scheme(const std::string& scheme_name);
    
    /**
     * Export results to JSON file
     * @param results Results to export
     * @param filename Output filename
     */
    void export_results(const BenchmarkResults& results, const std::string& filename);
    
    /**
     * Print results to console
     * @param results Results to print
     */
    void print_results(const BenchmarkResults& results);
    
private:
    BenchmarkConfig config_;
    std::unique_ptr<DatasetLoader> dataset_;
    std::vector<std::unique_ptr<SSEScheme>> schemes_;
    
    // Initialize scheme by name
    std::unique_ptr<SSEScheme> create_scheme(const std::string& name);
    
    // Benchmark a single scheme
    SchemeResults benchmark_scheme(SSEScheme& scheme);
    
    // Run warmup iterations
    void warmup(SSEScheme& scheme);
    
    // Measure single query
    QueryMetrics measure_query(SSEScheme& scheme, const std::string& keyword);
    
    // Get system information
    SystemInfo get_system_info();
};

/**
 * Print formatted banner
 */
void print_banner();

/**
 * Parse command line arguments
 * @param argc Argument count
 * @param argv Argument values
 * @return Parsed configuration
 */
BenchmarkConfig parse_args(int argc, char* argv[]);

/**
 * Print usage information
 * @param program_name Name of the executable
 */
void print_usage(const char* program_name);

} // namespace opensse_bench

#endif // OPENSSE_BENCHMARK_HPP
