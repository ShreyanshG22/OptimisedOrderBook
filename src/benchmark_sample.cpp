#include "benchmark_runner.h"
#include "order_book_manager.h"
#include <iostream>
#include <vector>

using namespace OrderBook;
using namespace OrderBook::Benchmark;

/**
 * Sample application demonstrating the complete benchmarking suite
 */
int main(int argc, char* argv[]) {
    std::cout << "Optimized Price Point Book - Performance Benchmark Suite" << std::endl;
    std::cout << "========================================================" << std::endl;
    
    try {
        // Configure benchmark suite
        BenchmarkSuiteConfig config;
        config.outputDirectory = "benchmark_results";
        config.enableMemoryProfiling = true;
        config.enableRegressionTesting = false;  // No baseline for first run
        config.generateDetailedReports = true;
        
        // Create test configurations for different scales
        std::vector<StressTestConfig> testConfigs;
        
        // Small scale - suitable for development testing
        StressTestConfig small;
        small.symbolCount = 100;
        small.priceLevelsPerSide = 20;
        small.updateCount = 10000;
        small.snapshotCount = 100;
        small.updateRatio = 0.9;
        small.threadCount = 1;
        small.enableMemoryTracking = true;
        testConfigs.push_back(small);
        
        // Medium scale - realistic production load
        StressTestConfig medium;
        medium.symbolCount = 500;
        medium.priceLevelsPerSide = 50;
        medium.updateCount = 50000;
        medium.snapshotCount = 500;
        medium.updateRatio = 0.85;
        medium.threadCount = 1;
        medium.enableMemoryTracking = true;
        testConfigs.push_back(medium);
        
        // Large scale - stress testing
        StressTestConfig large;
        large.symbolCount = 1000;
        large.priceLevelsPerSide = 100;
        large.updateCount = 100000;
        large.snapshotCount = 1000;
        large.updateRatio = 0.8;
        large.threadCount = 1;
        large.enableMemoryTracking = true;
        testConfigs.push_back(large);
        
        // Concurrent access test
        StressTestConfig concurrent;
        concurrent.symbolCount = 200;
        concurrent.priceLevelsPerSide = 30;
        concurrent.updateCount = 20000;
        concurrent.snapshotCount = 200;
        concurrent.updateRatio = 0.9;
        concurrent.threadCount = 4;  // Multi-threaded
        concurrent.enableMemoryTracking = true;
        testConfigs.push_back(concurrent);
        
        config.testConfigs = testConfigs;
        
        // Create benchmark runner
        BenchmarkRunner runner(config);
        
        std::cout << "\nStarting benchmark suite with " << testConfigs.size() << " test configurations..." << std::endl;
        
        // Run all benchmarks
        std::vector<BenchmarkResult> results = runner.runAllBenchmarks();
        
        // Generate comprehensive report
        std::cout << "\nGenerating benchmark reports..." << std::endl;
        std::string reportPath = runner.generateReport(results);
        
        // Display summary results
        std::cout << "\n" << BenchmarkReportGenerator::generateTextSummary(results) << std::endl;
        
        // Save as baseline for future regression testing
        if (runner.saveBaseline(results)) {
            std::cout << "Results saved as baseline for future regression testing." << std::endl;
        }
        
        // Performance analysis
        std::cout << "\nPerformance Analysis:" << std::endl;
        std::cout << "====================" << std::endl;
        
        for (const auto& result : results) {
            double score = PerformanceAnalyzer::calculatePerformanceScore(result);
            std::cout << result.testName << " - Performance Score: " << score << "/100" << std::endl;
        }
        
        // Check if all tests passed
        bool allPassed = std::all_of(results.begin(), results.end(),
            [](const BenchmarkResult& r) { return r.passed; });
        
        if (allPassed) {
            std::cout << "\n✓ All benchmark tests PASSED!" << std::endl;
            std::cout << "Main report generated: " << reportPath << std::endl;
            return 0;
        } else {
            std::cout << "\n✗ Some benchmark tests FAILED!" << std::endl;
            
            // Show failed tests
            for (const auto& result : results) {
                if (!result.passed) {
                    std::cout << "FAILED: " << result.testName << " - " << result.notes << std::endl;
                }
            }
            return 1;
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Benchmark suite failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Benchmark suite failed with unknown exception" << std::endl;
        return 1;
    }
}