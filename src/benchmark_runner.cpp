#include "benchmark_runner.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <fstream>
#include <chrono>
#include <filesystem>
#include <algorithm>

namespace OrderBook {
namespace Benchmark {

// BenchmarkRunner implementation
BenchmarkRunner::BenchmarkRunner(const BenchmarkSuiteConfig& config) : config_(config) {
    ensureOutputDirectory();
    
    // Create default configurations if none provided
    if (config_.testConfigs.empty()) {
        config_.testConfigs = createDefaultConfigurations();
    }
}

std::vector<BenchmarkResult> BenchmarkRunner::runAllBenchmarks() {
    std::vector<BenchmarkResult> results;
    
    std::cout << "Starting benchmark suite execution..." << std::endl;
    std::cout << "Output directory: " << config_.outputDirectory << std::endl;
    
    for (size_t i = 0; i < config_.testConfigs.size(); ++i) {
        std::string testName = "Test_" + std::to_string(i + 1);
        std::cout << "\nRunning " << testName << "..." << std::endl;
        
        BenchmarkResult result = runBenchmark(config_.testConfigs[i], testName);
        results.push_back(result);
        
        std::cout << "Completed " << testName << " - " 
                  << (result.passed ? "PASSED" : "FAILED") << std::endl;
        std::cout << "Throughput: " << result.throughputStats.operationsPerSecond 
                  << " ops/sec" << std::endl;
    }
    
    return results;
}

BenchmarkResult BenchmarkRunner::runBenchmark(const StressTestConfig& testConfig, 
                                             const std::string& testName) {
    BenchmarkResult result;
    result.testName = testName;
    result.timestamp = generateTimestamp();
    result.config = testConfig;
    
    try {
        // Enable memory profiling if configured
        if (config_.enableMemoryProfiling) {
            MemoryProfiler::getInstance().setEnabled(true);
            MemoryProfiler::getInstance().reset();
        }
        
        // Run the stress test
        MultiSymbolStressTester tester(testConfig);
        result.throughputStats = tester.runStressTest();
        
        // Get memory statistics if enabled
        if (config_.enableMemoryProfiling) {
            result.memoryStats = MemoryProfiler::getInstance().getStats();
        }
        
        // Validate results
        result.passed = (result.throughputStats.operationsPerSecond > 0 && 
                        result.throughputStats.totalOperations > 0);
        
        if (!result.passed) {
            result.notes = "Benchmark failed: Invalid throughput results";
        }
        
    } catch (const std::exception& e) {
        result.passed = false;
        result.notes = "Benchmark failed with exception: " + std::string(e.what());
    }
    
    return result;
}

std::vector<BenchmarkResult> BenchmarkRunner::runRegressionTests(
    const std::vector<BenchmarkResult>& baselineResults) {
    
    std::vector<BenchmarkResult> regressionResults;
    
    if (!config_.enableRegressionTesting || baselineResults.empty()) {
        return regressionResults;
    }
    
    std::cout << "\nRunning regression tests against baseline..." << std::endl;
    
    for (const auto& baseline : baselineResults) {
        BenchmarkResult current = runBenchmark(baseline.config, 
                                              baseline.testName + "_regression");
        
        // Check for regression
        bool throughputOk = RegressionDetector::checkThroughputRegression(
            baseline.throughputStats, current.throughputStats, 10.0);
        bool latencyOk = RegressionDetector::checkLatencyRegression(
            baseline.throughputStats.latencyStats, 
            current.throughputStats.latencyStats, 20.0);
        
        current.passed = throughputOk && latencyOk;
        
        if (!current.passed) {
            current.notes = "Performance regression detected";
        }
        
        regressionResults.push_back(current);
    }
    
    return regressionResults;
}

std::string BenchmarkRunner::generateReport(const std::vector<BenchmarkResult>& results) {
    std::string timestamp = generateTimestamp();
    std::string reportPath = config_.outputDirectory + "/benchmark_report_" + timestamp;
    
    // Generate text summary
    std::string textReport = BenchmarkReportGenerator::generateTextSummary(results);
    std::ofstream textFile(reportPath + ".txt");
    textFile << textReport;
    textFile.close();
    
    if (config_.generateDetailedReports) {
        // Generate HTML report
        BenchmarkReportGenerator::generateHTMLReport(results, reportPath + ".html");
        
        // Generate CSV report
        BenchmarkReportGenerator::generateCSVReport(results, reportPath + ".csv");
        
        // Generate JSON report
        BenchmarkReportGenerator::generateJSONReport(results, reportPath + ".json");
    }
    
    std::cout << "\nBenchmark reports generated:" << std::endl;
    std::cout << "Text: " << reportPath << ".txt" << std::endl;
    if (config_.generateDetailedReports) {
        std::cout << "HTML: " << reportPath << ".html" << std::endl;
        std::cout << "CSV:  " << reportPath << ".csv" << std::endl;
        std::cout << "JSON: " << reportPath << ".json" << std::endl;
    }
    
    return reportPath + ".txt";
}

bool BenchmarkRunner::saveBaseline(const std::vector<BenchmarkResult>& results) {
    std::string baselinePath = config_.outputDirectory + "/" + config_.baselineFile;
    return BenchmarkReportGenerator::generateJSONReport(results, baselinePath);
}

std::vector<BenchmarkResult> BenchmarkRunner::loadBaseline() {
    std::string baselinePath = config_.outputDirectory + "/" + config_.baselineFile;
    
    // For simplicity, return empty vector if file doesn't exist
    // In a full implementation, this would parse the JSON file
    std::ifstream file(baselinePath);
    if (!file.is_open()) {
        return {};
    }
    
    // Placeholder - would implement JSON parsing here
    return {};
}

void BenchmarkRunner::ensureOutputDirectory() {
    std::filesystem::create_directories(config_.outputDirectory);
}

std::string BenchmarkRunner::generateTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time_t), "%Y%m%d_%H%M%S");
    return oss.str();
}

std::vector<StressTestConfig> BenchmarkRunner::createDefaultConfigurations() {
    std::vector<StressTestConfig> configs;
    
    // Small scale test
    StressTestConfig small;
    small.symbolCount = 100;
    small.priceLevelsPerSide = 20;
    small.updateCount = 10000;
    small.snapshotCount = 100;
    configs.push_back(small);
    
    // Medium scale test
    StressTestConfig medium;
    medium.symbolCount = 500;
    medium.priceLevelsPerSide = 50;
    medium.updateCount = 50000;
    medium.snapshotCount = 500;
    configs.push_back(medium);
    
    // Large scale test
    StressTestConfig large;
    large.symbolCount = 1000;
    large.priceLevelsPerSide = 100;
    large.updateCount = 100000;
    large.snapshotCount = 1000;
    configs.push_back(large);
    
    return configs;
}

// BenchmarkReportGenerator implementation
bool BenchmarkReportGenerator::generateHTMLReport(const std::vector<BenchmarkResult>& results,
                                                 const std::string& outputPath) {
    std::ofstream file(outputPath);
    if (!file.is_open()) {
        return false;
    }
    
    file << "<!DOCTYPE html>\n<html>\n<head>\n";
    file << "<title>Benchmark Report</title>\n";
    file << "<style>\n";
    file << "body { font-family: Arial, sans-serif; margin: 20px; }\n";
    file << "table { border-collapse: collapse; width: 100%; }\n";
    file << "th, td { border: 1px solid #ddd; padding: 8px; text-align: left; }\n";
    file << "th { background-color: #f2f2f2; }\n";
    file << ".passed { color: green; }\n";
    file << ".failed { color: red; }\n";
    file << "</style>\n</head>\n<body>\n";
    
    file << "<h1>Benchmark Report</h1>\n";
    file << "<p>Generated: " << results.front().timestamp << "</p>\n";
    
    file << "<table>\n<tr>\n";
    file << "<th>Test Name</th><th>Status</th><th>Throughput (ops/sec)</th>";
    file << "<th>Mean Latency</th><th>Memory Usage</th><th>Notes</th>\n</tr>\n";
    
    for (const auto& result : results) {
        file << "<tr>\n";
        file << "<td>" << escapeHTML(result.testName) << "</td>\n";
        file << "<td class=\"" << (result.passed ? "passed" : "failed") << "\">";
        file << (result.passed ? "PASSED" : "FAILED") << "</td>\n";
        file << "<td>" << formatNumber(result.throughputStats.operationsPerSecond) << "</td>\n";
        file << "<td>" << ResultFormatter::formatLatency(result.throughputStats.latencyStats.mean) << "</td>\n";
        file << "<td>" << MemoryReporter::formatMemorySize(result.memoryStats.currentUsage) << "</td>\n";
        file << "<td>" << escapeHTML(result.notes) << "</td>\n";
        file << "</tr>\n";
    }
    
    file << "</table>\n</body>\n</html>\n";
    file.close();
    
    return true;
}

bool BenchmarkReportGenerator::generateCSVReport(const std::vector<BenchmarkResult>& results,
                                                const std::string& outputPath) {
    std::ofstream file(outputPath);
    if (!file.is_open()) {
        return false;
    }
    
    // CSV header
    file << "TestName,Timestamp,Status,ThroughputOpsPerSec,MeanLatencyNs,";
    file << "MedianLatencyNs,P95LatencyNs,P99LatencyNs,MemoryUsageBytes,";
    file << "SymbolCount,UpdateCount,Notes\n";
    
    // CSV data
    for (const auto& result : results) {
        file << result.testName << ",";
        file << result.timestamp << ",";
        file << (result.passed ? "PASSED" : "FAILED") << ",";
        file << result.throughputStats.operationsPerSecond << ",";
        file << result.throughputStats.latencyStats.mean << ",";
        file << result.throughputStats.latencyStats.median << ",";
        file << result.throughputStats.latencyStats.p95 << ",";
        file << result.throughputStats.latencyStats.p99 << ",";
        file << result.memoryStats.currentUsage << ",";
        file << result.config.symbolCount << ",";
        file << result.config.updateCount << ",";
        file << "\"" << result.notes << "\"\n";
    }
    
    file.close();
    return true;
}

bool BenchmarkReportGenerator::generateJSONReport(const std::vector<BenchmarkResult>& results,
                                                 const std::string& outputPath) {
    std::ofstream file(outputPath);
    if (!file.is_open()) {
        return false;
    }
    
    file << "{\n  \"benchmarkResults\": [\n";
    
    for (size_t i = 0; i < results.size(); ++i) {
        const auto& result = results[i];
        
        file << "    {\n";
        file << "      \"testName\": \"" << result.testName << "\",\n";
        file << "      \"timestamp\": \"" << result.timestamp << "\",\n";
        file << "      \"passed\": " << (result.passed ? "true" : "false") << ",\n";
        file << "      \"throughputStats\": {\n";
        file << "        \"operationsPerSecond\": " << result.throughputStats.operationsPerSecond << ",\n";
        file << "        \"totalOperations\": " << result.throughputStats.totalOperations << ",\n";
        file << "        \"durationSeconds\": " << result.throughputStats.durationSeconds << "\n";
        file << "      },\n";
        file << "      \"latencyStats\": {\n";
        file << "        \"mean\": " << result.throughputStats.latencyStats.mean << ",\n";
        file << "        \"median\": " << result.throughputStats.latencyStats.median << ",\n";
        file << "        \"p95\": " << result.throughputStats.latencyStats.p95 << ",\n";
        file << "        \"p99\": " << result.throughputStats.latencyStats.p99 << "\n";
        file << "      },\n";
        file << "      \"config\": {\n";
        file << "        \"symbolCount\": " << result.config.symbolCount << ",\n";
        file << "        \"updateCount\": " << result.config.updateCount << "\n";
        file << "      },\n";
        file << "      \"notes\": \"" << result.notes << "\"\n";
        file << "    }";
        
        if (i < results.size() - 1) {
            file << ",";
        }
        file << "\n";
    }
    
    file << "  ]\n}\n";
    file.close();
    
    return true;
}

std::string BenchmarkReportGenerator::generateTextSummary(const std::vector<BenchmarkResult>& results) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    
    oss << "BENCHMARK SUITE SUMMARY\n";
    oss << "=======================\n\n";
    
    if (results.empty()) {
        oss << "No benchmark results available.\n";
        return oss.str();
    }
    
    oss << "Generated: " << results.front().timestamp << "\n";
    oss << "Total Tests: " << results.size() << "\n";
    
    size_t passed = std::count_if(results.begin(), results.end(), 
                                 [](const BenchmarkResult& r) { return r.passed; });
    oss << "Passed: " << passed << "\n";
    oss << "Failed: " << (results.size() - passed) << "\n\n";
    
    // Individual test results
    for (const auto& result : results) {
        oss << "Test: " << result.testName << "\n";
        oss << "Status: " << (result.passed ? "PASSED" : "FAILED") << "\n";
        oss << "Throughput: " << result.throughputStats.operationsPerSecond << " ops/sec\n";
        oss << "Mean Latency: " << ResultFormatter::formatLatency(result.throughputStats.latencyStats.mean) << "\n";
        oss << "Memory Usage: " << MemoryReporter::formatMemorySize(result.memoryStats.currentUsage) << "\n";
        
        if (!result.notes.empty()) {
            oss << "Notes: " << result.notes << "\n";
        }
        oss << "\n";
    }
    
    // Performance analysis
    oss << PerformanceAnalyzer::analyzeTrends(results) << "\n";
    oss << PerformanceAnalyzer::generateRecommendations(results) << "\n";
    
    return oss.str();
}

std::string BenchmarkReportGenerator::escapeHTML(const std::string& text) {
    std::string escaped = text;
    std::replace(escaped.begin(), escaped.end(), '<', ' ');
    std::replace(escaped.begin(), escaped.end(), '>', ' ');
    std::replace(escaped.begin(), escaped.end(), '&', ' ');
    return escaped;
}

std::string BenchmarkReportGenerator::formatNumber(double value, int precision) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision) << value;
    return oss.str();
}

// PerformanceAnalyzer implementation
std::string PerformanceAnalyzer::analyzeTrends(const std::vector<BenchmarkResult>& results) {
    std::ostringstream oss;
    
    oss << "PERFORMANCE ANALYSIS\n";
    oss << "===================\n";
    
    if (results.size() < 2) {
        oss << "Insufficient data for trend analysis.\n";
        return oss.str();
    }
    
    // Calculate average performance metrics
    double avgThroughput = 0.0;
    double avgLatency = 0.0;
    size_t validResults = 0;
    
    for (const auto& result : results) {
        if (result.passed) {
            avgThroughput += result.throughputStats.operationsPerSecond;
            avgLatency += result.throughputStats.latencyStats.mean;
            validResults++;
        }
    }
    
    if (validResults > 0) {
        avgThroughput /= validResults;
        avgLatency /= validResults;
        
        oss << "Average Throughput: " << avgThroughput << " ops/sec\n";
        oss << "Average Latency: " << ResultFormatter::formatLatency(avgLatency) << "\n";
    }
    
    return oss.str();
}

std::string PerformanceAnalyzer::compareConfigurations(const std::vector<BenchmarkResult>& results) {
    std::ostringstream oss;
    
    oss << "CONFIGURATION COMPARISON\n";
    oss << "=======================\n";
    
    // Group results by symbol count for comparison
    std::map<size_t, std::vector<const BenchmarkResult*>> configGroups;
    
    for (const auto& result : results) {
        configGroups[result.config.symbolCount].push_back(&result);
    }
    
    for (const auto& group : configGroups) {
        oss << "Symbol Count " << group.first << ":\n";
        
        double avgThroughput = 0.0;
        size_t count = 0;
        
        for (const auto* result : group.second) {
            if (result->passed) {
                avgThroughput += result->throughputStats.operationsPerSecond;
                count++;
            }
        }
        
        if (count > 0) {
            avgThroughput /= count;
            oss << "  Average Throughput: " << avgThroughput << " ops/sec\n";
        }
    }
    
    return oss.str();
}

std::string PerformanceAnalyzer::generateRecommendations(const std::vector<BenchmarkResult>& results) {
    std::ostringstream oss;
    
    oss << "PERFORMANCE RECOMMENDATIONS\n";
    oss << "===========================\n";
    
    if (results.empty()) {
        return oss.str();
    }
    
    // Find best and worst performing tests
    auto bestResult = std::max_element(results.begin(), results.end(),
        [](const BenchmarkResult& a, const BenchmarkResult& b) {
            return a.throughputStats.operationsPerSecond < b.throughputStats.operationsPerSecond;
        });
    
    auto worstResult = std::min_element(results.begin(), results.end(),
        [](const BenchmarkResult& a, const BenchmarkResult& b) {
            return a.throughputStats.operationsPerSecond < b.throughputStats.operationsPerSecond;
        });
    
    oss << "Best Performance: " << bestResult->testName 
        << " (" << bestResult->throughputStats.operationsPerSecond << " ops/sec)\n";
    oss << "Worst Performance: " << worstResult->testName 
        << " (" << worstResult->throughputStats.operationsPerSecond << " ops/sec)\n\n";
    
    // General recommendations
    oss << "Recommendations:\n";
    oss << "- Monitor latency percentiles (P95, P99) for consistent performance\n";
    oss << "- Consider memory usage scaling with symbol count\n";
    oss << "- Optimize for your specific workload characteristics\n";
    
    return oss.str();
}

double PerformanceAnalyzer::calculatePerformanceScore(const BenchmarkResult& result) {
    if (!result.passed) {
        return 0.0;
    }
    
    double throughputScore = calculateThroughputScore(result.throughputStats);
    double latencyScore = calculateLatencyScore(result.throughputStats.latencyStats);
    double memoryScore = calculateMemoryScore(result.memoryStats, result.config);
    
    // Weighted average
    return (throughputScore * 0.4 + latencyScore * 0.4 + memoryScore * 0.2);
}

double PerformanceAnalyzer::calculateThroughputScore(const ThroughputStats& throughputStats) {
    // Score based on operations per second (higher is better)
    // Normalize to 0-100 scale based on expected performance ranges
    double opsPerSec = throughputStats.operationsPerSecond;
    
    if (opsPerSec >= 100000) return 100.0;  // Excellent
    if (opsPerSec >= 50000) return 80.0;    // Good
    if (opsPerSec >= 10000) return 60.0;    // Acceptable
    if (opsPerSec >= 1000) return 40.0;     // Poor
    return 20.0;  // Very poor
}

double PerformanceAnalyzer::calculateLatencyScore(const LatencyStats& latencyStats) {
    // Score based on mean latency (lower is better)
    double meanLatencyUs = latencyStats.mean / 1000.0;  // Convert to microseconds
    
    if (meanLatencyUs <= 1.0) return 100.0;    // Excellent (sub-microsecond)
    if (meanLatencyUs <= 10.0) return 80.0;    // Good
    if (meanLatencyUs <= 100.0) return 60.0;   // Acceptable
    if (meanLatencyUs <= 1000.0) return 40.0;  // Poor
    return 20.0;  // Very poor
}

double PerformanceAnalyzer::calculateMemoryScore(const MemoryStats& memoryStats, 
                                                const StressTestConfig& config) {
    if (config.symbolCount == 0) return 100.0;
    
    // Calculate memory per symbol
    double memoryPerSymbol = static_cast<double>(memoryStats.currentUsage) / config.symbolCount;
    
    // Score based on memory efficiency (lower usage per symbol is better)
    if (memoryPerSymbol <= 1024) return 100.0;      // Excellent (< 1KB per symbol)
    if (memoryPerSymbol <= 4096) return 80.0;       // Good (< 4KB per symbol)
    if (memoryPerSymbol <= 16384) return 60.0;      // Acceptable (< 16KB per symbol)
    if (memoryPerSymbol <= 65536) return 40.0;      // Poor (< 64KB per symbol)
    return 20.0;  // Very poor
}

} // namespace Benchmark
} // namespace OrderBook