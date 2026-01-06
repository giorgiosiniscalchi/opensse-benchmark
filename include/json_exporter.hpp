#ifndef OPENSSE_JSON_EXPORTER_HPP
#define OPENSSE_JSON_EXPORTER_HPP

#include "metrics.hpp"
#include <string>

namespace opensse_bench {

/**
 * Export benchmark results to JSON file
 */
void export_results_json(const BenchmarkResults& results, const std::string& filename);

/**
 * Export comparison table to CSV
 */
void export_comparison_csv(const BenchmarkResults& results, const std::string& filename);

} // namespace opensse_bench

#endif // OPENSSE_JSON_EXPORTER_HPP
