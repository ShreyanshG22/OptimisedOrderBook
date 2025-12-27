#pragma once

#include "benchmark.h"
#include "memory_profiler.h"
#include "stress_test.h"
#include "order_book_manager.h"
#include <vector>
#include <string>
#include <memory>
#include <fstream>
#include <map>

namespace OrderBook {
namespace Benchmark {

/**
 * Benchmark suite configuration
 */
struct BenchmarkSuiteConfig {
    std::string outputDirectory;        // Directory for benchmark reports
    std::string baselineFile;          // File containing baseline results
    bool enableMemoryProfiling;        // Enable memory profiling
    bool enableRegressionTesting;      // Enable regression detection
    bool generateDetailedReports;      // Generate detailed HTML/CSV reports
    std::vector<StressTestConfig> testConfigs;  // Test configurations to run
    
    BenchmarkSuiteConfig() : outputDirectory("benchmark_results"),
                            baselineFile("baseline.json"),
                            enableMemoryProfiling(true),
                            enableRegressionTesting(true),
                            generateDetailedReports(true) {}
};

/**
 * Benchmark result with metadata
 */
struct BenchmarkResult {
    std::string testName;
    std::string timestamp;
    StressTestConfig config;
    ThroughputStats throughputStats;
    MemoryStats memoryStats;
    bool passed;
    std::string notes;
    
    BenchmarkResult() : passed(true) {}
};

/**
 * Automated benchmark execution and reporting system
 */
class BenchmarkRunner {
public:
    /**
     * Constructor with suite configuration
     * @param config Benchmark suite configuration
     */
    explicit BenchmarkRunner(const BenchmarkSuiteConfig& config);

    /**
     * Run all configured benchmarks
     * @return Vector of benchmark results
     */
    std::vector<BenchmarkResult> runAllBenchmarks();

    /**
     * Run a specific benchmark configuration
     * @param testConfig Test configuration to run
     * @param testName Name for this test
     * @return Benchmark result
     */
    BenchmarkResult runBenchmark(const StressTestConfig& testConfig, 
                                const std::string& testName);

    /**
     * Run performance comparison against baseline
     * @param baselineResults Baseline results to compare against
     * @return Comparison results
     */
    std::vector<BenchmarkResult> runRegressionTests(
        const std::vector<BenchmarkResult>& baselineResults);

    /**
     * Generate comprehensive benchmark report
     * @param results Benchmark results to report
     * @return Path to generated report file
     */
    std::string generateReport(const std::vector<BenchmarkResult>& results);

    /**
     * Save results to baseline file for future comparisons
     * @param results Results to save as baseline
     * @return true if saved successfully
     */
    bool saveBaseline(const std::vector<BenchmarkResult>& results);

    /**
     * Load baseline results from file
     * @return Baseline results, empty if file doesn't exist
     */
    std::vector<BenchmarkResult> loadBaseline();

private:
    BenchmarkSuiteConfig config_;
    
    /**
     * Create output directory if it doesn't exist
     */
    void ensureOutputDirectory();

    /**
     * Generate timestamp string for results
     * @return Formatted timestamp
     */
    std::string generateTimestamp();

    /**
     * Create default test configurations
     * @return Vector of default test configurations
     */
    std::vector<StressTestConfig> createDefaultConfigurations();
};

/**
 * Benchmark report generator with multiple output formats
 */
class BenchmarkReportGenerator {
public:
    /**
     * Generate HTML report
     * @param results Benchmark results
     * @param outputPath Path for HTML file
     * @return true if generated successfully
     */
    static bool generateHTMLReport(const std::vector<BenchmarkResult>& results,
                                  const std::string& outputPath);

    /**
     * Generate CSV report for data analysis
     * @param results Benchmark results
     * @param outputPath Path for CSV file
     * @return true if generated successfully
     */
    static bool generateCSVReport(const std::vector<BenchmarkResult>& results,
                                 const std::string& outputPath);

    /**
     * Generate JSON report for programmatic access
     * @param results Benchmark results
     * @param outputPath Path for JSON file
     * @return true if generated successfully
     */
    static bool generateJSONReport(const std::vector<BenchmarkResult>& results,
                                  const std::string& outputPath);

    /**
     * Generate text summary report
     * @param results Benchmark results
     * @return Formatted text report
     */
    static std::string generateTextSummary(const std::vector<BenchmarkResult>& results);

    /**
     * Generate performance comparison chart data
     * @param results Benchmark results
     * @return Chart data in JSON format
     */
    static std::string generateChartData(const std::vector<BenchmarkResult>& results);

private:
    /**
     * Escape HTML special characters
     * @param text Text to escape
     * @return HTML-escaped text
     */
    static std::string escapeHTML(const std::string& text);

    /**
     * Format number with appropriate precision
     * @param value Number to format
     * @param precision Decimal places
     * @return Formatted string
     */
    static std::string formatNumber(double value, int precision = 2);
};

/**
 * Performance analysis and comparison tools
 */
class PerformanceAnalyzer {
public:
    /**
     * Analyze performance trends across multiple runs
     * @param results Historical benchmark results
     * @return Performance trend analysis
     */
    static std::string analyzeTrends(const std::vector<BenchmarkResult>& results);

    /**
     * Compare performance across different configurations
     * @param results Benchmark results to compare
     * @return Configuration comparison analysis
     */
    static std::string compareConfigurations(const std::vector<BenchmarkResult>& results);

    /**
     * Identify performance bottlenecks
     * @param result Single benchmark result to analyze
     * @return Bottleneck analysis
     */
    static std::string identifyBottlenecks(const BenchmarkResult& result);

    /**
     * Generate performance recommendations
     * @param results Benchmark results to analyze
     * @return Performance improvement recommendations
     */
    static std::string generateRecommendations(const std::vector<BenchmarkResult>& results);

    /**
     * Calculate performance score
     * @param result Benchmark result
     * @return Performance score (0-100)
     */
    static double calculatePerformanceScore(const BenchmarkResult& result);

private:
    /**
     * Calculate throughput score component
     * @param throughputStats Throughput statistics
     * @return Throughput score (0-100)
     */
    static double calculateThroughputScore(const ThroughputStats& throughputStats);

    /**
     * Calculate latency score component
     * @param latencyStats Latency statistics
     * @return Latency score (0-100)
     */
    static double calculateLatencyScore(const LatencyStats& latencyStats);

    /**
     * Calculate memory efficiency score component
     * @param memoryStats Memory statistics
     * @param config Test configuration
     * @return Memory efficiency score (0-100)
     */
    static double calculateMemoryScore(const MemoryStats& memoryStats, 
                                      const StressTestConfig& config);
};

/**
 * Benchmark execution script generator
 */
class BenchmarkScriptGenerator {
public:
    /**
     * Generate shell script for automated benchmark execution
     * @param config Benchmark suite configuration
     * @param outputPath Path for generated script
     * @return true if generated successfully
     */
    static bool generateExecutionScript(const BenchmarkSuiteConfig& config,
                                       const std::string& outputPath);

    /**
     * Generate continuous integration configuration
     * @param config Benchmark suite configuration
     * @param ciSystem CI system type ("github", "jenkins", "gitlab")
     * @param outputPath Path for generated CI config
     * @return true if generated successfully
     */
    static bool generateCIConfig(const BenchmarkSuiteConfig& config,
                                const std::string& ciSystem,
                                const std::string& outputPath);

    /**
     * Generate Docker configuration for reproducible benchmarks
     * @param config Benchmark suite configuration
     * @param outputPath Path for generated Dockerfile
     * @return true if generated successfully
     */
    static bool generateDockerConfig(const BenchmarkSuiteConfig& config,
                                    const std::string& outputPath);

private:
    /**
     * Generate shell script header
     * @return Shell script header
     */
    static std::string generateScriptHeader();

    /**
     * Generate benchmark execution commands
     * @param config Benchmark configuration
     * @return Execution commands
     */
    static std::string generateExecutionCommands(const BenchmarkSuiteConfig& config);
};

} // namespace Benchmark
} // namespace OrderBook