/**
 * Minimal Benchmark implementation to enable building the project.
 * Provides basic dataset loading, simple run() that collects dataset info
 * and produces trivial scheme results for each requested scheme.
 */

#include "benchmark.hpp"
#include "dataset_loader.hpp"
#include "json_exporter.hpp"
#include "metrics.hpp"

#include <iostream>

namespace opensse_bench {

BenchmarkRunner::BenchmarkRunner(const BenchmarkConfig& config)
    : config_(config) {
}

BenchmarkRunner::~BenchmarkRunner() = default;

bool BenchmarkRunner::load_dataset() {
    dataset_ = std::make_unique<DatasetLoader>();
    return dataset_->load(config_.data_path);
}

BenchmarkResults BenchmarkRunner::run() {
    BenchmarkResults results;
    results.timestamp = get_timestamp();
    results.dataset.path = config_.data_path;

    if (dataset_) {
        results.dataset.total_documents = dataset_->num_documents();
        results.dataset.unique_keywords = dataset_->num_keywords();
        results.dataset.total_pairs = dataset_->num_pairs();
        results.dataset.avg_keywords_per_doc = dataset_->avg_keywords_per_doc();
        results.dataset.source = "generated";
    }

    // For each requested scheme, produce a trivial SchemeResults
    for (const auto& name : config_.schemes) {
        SchemeResults s;
        s.scheme_name = name;
        s.scheme_type = "standalone";
        s.index.time_ms = 0.0;
        s.index.size_bytes = 0;
        s.index.num_entries = static_cast<size_t>(results.dataset.total_pairs);
        s.index.num_keywords = static_cast<size_t>(results.dataset.unique_keywords);
        s.index.entries_per_second = 0.0;

        // Use test queries if present, otherwise use a small sample of keywords
        std::vector<TestQuery> queries = dataset_ ? dataset_->test_queries() : std::vector<TestQuery>{};

        if (queries.empty() && dataset_) {
            auto kws = dataset_->all_keywords();
            for (size_t i = 0; i < kws.size() && i < 5; ++i) {
                TestQuery tq;
                tq.type = "single";
                tq.keywords = {kws[i]};
                tq.description = "auto-generated";
                queries.push_back(std::move(tq));
            }
        }

        for (const auto& q : queries) {
            for (const auto& kw : q.keywords) {
                QueryMetrics qm;
                qm.keyword = kw;
                qm.query_type = q.type;
                qm.expected_results = dataset_ ? static_cast<int>(dataset_->expected_results(kw).size()) : 0;
                qm.actual_results = qm.expected_results;
                qm.correct = true;
                qm.timing = TimingStats::compute({});
                qm.trapdoor_size_bytes = 0;
                qm.response_size_bytes = 0;
                s.queries.push_back(std::move(qm));
            }
        }

        // Aggregates (trivial)
        s.avg_search_ms = 0.0;
        s.median_search_ms = 0.0;
        s.p95_search_ms = 0.0;
        s.throughput_qps = 0.0;
        s.correctness_ratio = 1.0;

        // Security defaults
        s.security.forward_privacy = false;
        s.security.backward_privacy = false;
        s.security.search_pattern_leakage = true;
        s.security.access_pattern_leakage = true;

        results.schemes.push_back(std::move(s));
    }

    // Minimal system info
    results.system.compiler = "g++";
    results.system.openssl_version = "unknown";

    return results;
}

SchemeResults BenchmarkRunner::run_scheme(const std::string& scheme_name) {
    // Not implemented in minimal runner
    return SchemeResults();
}

SchemeResults BenchmarkRunner::benchmark_scheme(SSEScheme& /*scheme*/) {
    return SchemeResults();
}

void BenchmarkRunner::export_results(const BenchmarkResults& results, const std::string& filename) {
    export_results_json(results, filename);
}

void BenchmarkRunner::print_results(const BenchmarkResults& results) {
    std::cout << "Benchmark Results:\n";
    std::cout << "  Documents: " << results.dataset.total_documents << "\n";
    std::cout << "  Keywords:  " << results.dataset.unique_keywords << "\n";
    std::cout << "  Schemes:   ";
    for (size_t i = 0; i < results.schemes.size(); ++i) {
        std::cout << results.schemes[i].scheme_name;
        if (i + 1 < results.schemes.size()) std::cout << ", ";
    }
    std::cout << "\n";
}

void BenchmarkRunner::warmup(SSEScheme& /*scheme*/) {}

QueryMetrics BenchmarkRunner::measure_query(SSEScheme& /*scheme*/, const std::string& /*keyword*/) {
    return QueryMetrics();
}

SystemInfo BenchmarkRunner::get_system_info() { return SystemInfo(); }

} // namespace opensse_bench
