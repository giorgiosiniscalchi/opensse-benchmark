/**
 * OpenSSE Benchmark - Main Entry Point
 * =====================================
 * 
 * High-performance Searchable Symmetric Encryption benchmark suite.
 * Tests forward-private schemes (Diana, Sophos) and baseline implementations.
 * 
 * Usage:
 *   ./opensse_benchmark [OPTIONS]
 * 
 * Options:
 *   -d, --data <path>      Path to dataset directory
 *   -o, --output <path>    Output directory for results
 *   -s, --schemes <list>   Comma-separated list of schemes
 *   --warmup <n>           Warmup iterations
 *   -i, --iterations <n>   Measurement iterations
 *   --security             Enable security analysis
 *   -v, --verbose          Verbose output
 *   -h, --help             Show help
 * 
 * @author Thesis Chapter 3 - SSE Implementation
 */

#include "../include/benchmark.hpp"
#include "../include/json_exporter.hpp"

#include <iostream>
#include <cstring>
#include <algorithm>
#include <sstream>

namespace opensse_bench {

void print_banner() {
    std::cout << R"(
╔═══════════════════════════════════════════════════════════════════════════════╗
║                                                                               ║
║   ██████╗ ██████╗ ███████╗███╗   ██╗███████╗███████╗███████╗                  ║
║  ██╔═══██╗██╔══██╗██╔════╝████╗  ██║██╔════╝██╔════╝██╔════╝                  ║
║  ██║   ██║██████╔╝█████╗  ██╔██╗ ██║███████╗███████╗█████╗                    ║
║  ██║   ██║██╔═══╝ ██╔══╝  ██║╚██╗██║╚════██║╚════██║██╔══╝                    ║
║  ╚██████╔╝██║     ███████╗██║ ╚████║███████║███████║███████╗                  ║
║   ╚═════╝ ╚═╝     ╚══════╝╚═╝  ╚═══╝╚══════╝╚══════╝╚══════╝                  ║
║                                                                               ║
║   Searchable Symmetric Encryption Benchmark                                   ║
║   Forward-Private SSE Schemes: Diana, Sophos, Janus                          ║
║                                                                               ║
╚═══════════════════════════════════════════════════════════════════════════════╝
)" << std::endl;
}

void print_usage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [OPTIONS]\n\n"
              << "Options:\n"
              << "  -d, --data <path>      Path to dataset directory (default: ./dataset/data)\n"
              << "  -o, --output <path>    Output directory for results (default: ./results)\n"
              << "  -s, --schemes <list>   Comma-separated schemes: baseline,diana,sophos\n"
              << "                         (default: diana,baseline)\n"
              << "  --warmup <n>           Number of warmup iterations (default: 5)\n"
              << "  -i, --iterations <n>   Number of measurement iterations (default: 10)\n"
              << "  --db-path <path>       Path for database storage (default: /tmp/opensse_bench)\n"
              << "  --security             Enable security analysis\n"
              << "  -v, --verbose          Verbose output\n"
              << "  -j, --threads <n>      Number of threads (default: auto)\n"
              << "  -h, --help             Show this help message\n"
              << "\nExamples:\n"
              << "  " << program_name << " -d ../dataset/data -s diana\n"
              << "  " << program_name << " -s diana,sophos,baseline -i 20 --security\n"
              << "  " << program_name << " --verbose -o ./my_results\n"
              << std::endl;
}

std::vector<std::string> split_string(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;
    while (std::getline(ss, token, delimiter)) {
        // Trim whitespace
        token.erase(0, token.find_first_not_of(" \t"));
        token.erase(token.find_last_not_of(" \t") + 1);
        if (!token.empty()) {
            tokens.push_back(token);
        }
    }
    return tokens;
}

BenchmarkConfig parse_args(int argc, char* argv[]) {
    BenchmarkConfig config;
    
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            print_usage(argv[0]);
            std::exit(0);
        }
        else if (arg == "-v" || arg == "--verbose") {
            config.verbose = true;
        }
        else if (arg == "--security") {
            config.enable_security_analysis = true;
        }
        else if ((arg == "-d" || arg == "--data") && i + 1 < argc) {
            config.data_path = argv[++i];
        }
        else if ((arg == "-o" || arg == "--output") && i + 1 < argc) {
            config.output_path = argv[++i];
        }
        else if ((arg == "-s" || arg == "--schemes") && i + 1 < argc) {
            config.schemes = split_string(argv[++i], ',');
        }
        else if (arg == "--warmup" && i + 1 < argc) {
            config.warmup_iterations = std::stoi(argv[++i]);
        }
        else if ((arg == "-i" || arg == "--iterations") && i + 1 < argc) {
            config.measurement_iterations = std::stoi(argv[++i]);
        }
        else if (arg == "--db-path" && i + 1 < argc) {
            config.db_path = argv[++i];
        }
        else if ((arg == "-j" || arg == "--threads") && i + 1 < argc) {
            config.num_threads = std::stoi(argv[++i]);
        }
        else if (arg[0] != '-') {
            // Positional argument = data path
            config.data_path = arg;
        }
        else {
            std::cerr << "Unknown option: " << arg << "\n";
            print_usage(argv[0]);
            std::exit(1);
        }
    }
    
    return config;
}

} // namespace opensse_bench

int main(int argc, char* argv[]) {
    using namespace opensse_bench;
    
    print_banner();
    
    // Parse command line arguments
    BenchmarkConfig config = parse_args(argc, argv);
    
    // Print configuration
    std::cout << "Configuration:\n";
    std::cout << "  Data path:    " << config.data_path << "\n";
    std::cout << "  Output path:  " << config.output_path << "\n";
    std::cout << "  Schemes:      ";
    for (size_t i = 0; i < config.schemes.size(); ++i) {
        std::cout << config.schemes[i];
        if (i < config.schemes.size() - 1) std::cout << ", ";
    }
    std::cout << "\n";
    std::cout << "  Warmup:       " << config.warmup_iterations << " iterations\n";
    std::cout << "  Measurement:  " << config.measurement_iterations << " iterations\n";
    std::cout << "  Security:     " << (config.enable_security_analysis ? "enabled" : "disabled") << "\n";
    std::cout << "  Verbose:      " << (config.verbose ? "yes" : "no") << "\n";
    std::cout << std::endl;
    
    try {
        // Create benchmark runner
        BenchmarkRunner runner(config);
        
        // Load dataset
        std::cout << "Loading dataset...\n";
        if (!runner.load_dataset()) {
            std::cerr << "\nError: Failed to load dataset from: " << config.data_path << "\n";
            std::cerr << "Please run the dataset generator first:\n";
            std::cerr << "  cd dataset && python generate_dataset.py --num-docs 1000\n";
            return 1;
        }
        
        // Run benchmarks
        std::cout << "\nRunning benchmarks...\n";
        BenchmarkResults results = runner.run();
        
        // Print results to console
        runner.print_results(results);
        
        // Export results to JSON
        std::string json_file = config.output_path + "/benchmark_results.json";
        runner.export_results(results, json_file);
        
        std::cout << "\n";
        std::cout << std::string(70, '=') << "\n";
        std::cout << "Benchmark completed successfully!\n";
        std::cout << "Results saved to: " << json_file << "\n";
        std::cout << std::string(70, '=') << "\n";
        
    } catch (const std::exception& e) {
        std::cerr << "\nError: " << e.what() << "\n";
        return 1;
    }
    
    return 0;
}
