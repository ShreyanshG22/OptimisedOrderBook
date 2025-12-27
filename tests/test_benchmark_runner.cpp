#include "benchmark_runner.h"
#include <cassert>
#include <iostream>
#include <filesystem>

using namespace OrderBook::Benchmark;

void testBenchmarkRunner() {
    std::cout << "Testing BenchmarkRunner..." << std::endl;
    
    BenchmarkSuiteConfig config;
    config.outputDirectory = "test_benchmark_output";
    config.enableMemoryProfiling = false;  // Disable for simpler test
    config.enableRegressionTesting = false;
    config.generateDetailedReports = true;
    
    // Create a simple test configuration
    StressTestConfig testConfig;
    testConfig.symbolCount = 5;
    testConfig.priceLevelsPerSide = 10;
    testConfig.updateCount = 100;
    testConfig.snapshotCount = 10;
    testConfig.updateRatio = 0.8;
    
    config.testConfigs.push_back(testConfig);
    
    BenchmarkRunner runner(config);
    
    // Test single benchmark run
    BenchmarkResult result = runner.runBenchmark(testConfig, "TestBenchmark");
    assert(!result.testName.empty());
    assert(!result.timestamp.empty());
    assert(result.throughputStats.totalOperations > 0);
    
    std::cout << "Single benchmark test passed." << std::endl;
    std::cout << "Throughput: " << result.throughputStats.operationsPerSecond << " ops/sec" << std::endl;
    
    // Test full benchmark suite
    std::vector<BenchmarkResult> results = runner.runAllBenchmarks();
    assert(!results.empty());
    assert(results[0].passed);
    
    // Test report generation
    std::string reportPath = runner.generateReport(results);
    assert(!reportPath.empty());
    
    // Verify report file exists
    assert(std::filesystem::exists(reportPath));
    
    std::cout << "BenchmarkRunner test passed." << std::endl;
}

void testBenchmarkReportGenerator() {
    std::cout << "Testing BenchmarkReportGenerator..." << std::endl;
    
    // Create test results
    std::vector<BenchmarkResult> results;
    
    BenchmarkResult result1;
    result1.testName = "Test1";
    result1.timestamp = "20240101_120000";
    result1.passed = true;
    result1.throughputStats.operationsPerSecond = 50000.0;
    result1.throughputStats.totalOperations = 10000;
    result1.throughputStats.latencyStats.mean = 1500.0;
    result1.throughputStats.latencyStats.p95 = 2500.0;
    result1.config.symbolCount = 100;
    result1.config.updateCount = 10000;
    
    BenchmarkResult result2;
    result2.testName = "Test2";
    result2.timestamp = "20240101_120100";
    result2.passed = false;
    result2.notes = "Test failure";
    result2.throughputStats.operationsPerSecond = 0.0;
    result2.config.symbolCount = 200;
    
    results.push_back(result1);
    results.push_back(result2);
    
    // Test text summary generation
    std::string textSummary = BenchmarkReportGenerator::generateTextSummary(results);
    assert(textSummary.find("BENCHMARK SUITE SUMMARY") != std::string::npos);
    assert(textSummary.find("Test1") != std::string::npos);
    assert(textSummary.find("Test2") != std::string::npos);
    assert(textSummary.find("PASSED") != std::string::npos);
    assert(textSummary.find("FAILED") != std::string::npos);
    
    // Test CSV generation
    std::string csvPath = "test_report.csv";
    bool csvGenerated = BenchmarkReportGenerator::generateCSVReport(results, csvPath);
    assert(csvGenerated);
    assert(std::filesystem::exists(csvPath));
    
    // Test JSON generation
    std::string jsonPath = "test_report.json";
    bool jsonGenerated = BenchmarkReportGenerator::generateJSONReport(results, jsonPath);
    assert(jsonGenerated);
    assert(std::filesystem::exists(jsonPath));
    
    // Test HTML generation
    std::string htmlPath = "test_report.html";
    bool htmlGenerated = BenchmarkReportGenerator::generateHTMLReport(results, htmlPath);
    assert(htmlGenerated);
    assert(std::filesystem::exists(htmlPath));
    
    // Clean up test files
    std::filesystem::remove(csvPath);
    std::filesystem::remove(jsonPath);
    std::filesystem::remove(htmlPath);
    
    std::cout << "BenchmarkReportGenerator test passed." << std::endl;
}

void testPerformanceAnalyzer() {
    std::cout << "Testing PerformanceAnalyzer..." << std::endl;
    
    // Create test results for analysis
    std::vector<BenchmarkResult> results;
    
    BenchmarkResult highPerf;
    highPerf.testName = "HighPerformance";
    highPerf.passed = true;
    highPerf.throughputStats.operationsPerSecond = 100000.0;
    highPerf.throughputStats.latencyStats.mean = 500.0;  // 0.5 microseconds
    highPerf.memoryStats.currentUsage = 1024 * 100;  // 100KB
    highPerf.config.symbolCount = 100;
    
    BenchmarkResult lowPerf;
    lowPerf.testName = "LowPerformance";
    lowPerf.passed = true;
    lowPerf.throughputStats.operationsPerSecond = 5000.0;
    lowPerf.throughputStats.latencyStats.mean = 5000.0;  // 5 microseconds
    lowPerf.memoryStats.currentUsage = 1024 * 1024;  // 1MB
    lowPerf.config.symbolCount = 100;
    
    results.push_back(highPerf);
    results.push_back(lowPerf);
    
    // Test performance score calculation
    double highScore = PerformanceAnalyzer::calculatePerformanceScore(highPerf);
    double lowScore = PerformanceAnalyzer::calculatePerformanceScore(lowPerf);
    
    assert(highScore > lowScore);  // High performance should have higher score
    assert(highScore > 50.0);      // Should be a good score
    assert(lowScore < highScore);  // Low performance should have lower score
    
    // Test trend analysis
    std::string trends = PerformanceAnalyzer::analyzeTrends(results);
    assert(trends.find("PERFORMANCE ANALYSIS") != std::string::npos);
    assert(trends.find("Average Throughput") != std::string::npos);
    
    // Test recommendations
    std::string recommendations = PerformanceAnalyzer::generateRecommendations(results);
    assert(recommendations.find("PERFORMANCE RECOMMENDATIONS") != std::string::npos);
    assert(recommendations.find("Best Performance") != std::string::npos);
    
    std::cout << "PerformanceAnalyzer test passed." << std::endl;
    std::cout << "High performance score: " << highScore << std::endl;
    std::cout << "Low performance score: " << lowScore << std::endl;
}

void testEndToEndBenchmarkSuite() {
    std::cout << "Testing end-to-end benchmark suite..." << std::endl;
    
    BenchmarkSuiteConfig config;
    config.outputDirectory = "e2e_benchmark_output";
    config.enableMemoryProfiling = false;
    config.enableRegressionTesting = false;
    config.generateDetailedReports = true;
    
    // Create multiple test configurations
    StressTestConfig small;
    small.symbolCount = 10;
    small.updateCount = 100;
    small.snapshotCount = 10;
    
    StressTestConfig medium;
    medium.symbolCount = 50;
    medium.updateCount = 500;
    medium.snapshotCount = 50;
    
    config.testConfigs.push_back(small);
    config.testConfigs.push_back(medium);
    
    BenchmarkRunner runner(config);
    
    // Run complete benchmark suite
    std::vector<BenchmarkResult> results = runner.runAllBenchmarks();
    assert(results.size() == 2);
    
    // Generate comprehensive report
    std::string reportPath = runner.generateReport(results);
    assert(!reportPath.empty());
    assert(std::filesystem::exists(reportPath));
    
    // Verify all tests passed
    bool allPassed = std::all_of(results.begin(), results.end(),
        [](const BenchmarkResult& r) { return r.passed; });
    assert(allPassed);
    
    std::cout << "End-to-end benchmark suite test passed." << std::endl;
    std::cout << "Generated report: " << reportPath << std::endl;
    
    // Display summary
    for (const auto& result : results) {
        std::cout << result.testName << ": " 
                  << result.throughputStats.operationsPerSecond << " ops/sec" << std::endl;
    }
}

int main() {
    try {
        testBenchmarkRunner();
        testBenchmarkReportGenerator();
        testPerformanceAnalyzer();
        testEndToEndBenchmarkSuite();
        
        std::cout << "\nAll benchmark runner tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Test failed with unknown exception" << std::endl;
        return 1;
    }
}