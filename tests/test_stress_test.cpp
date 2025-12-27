#include "stress_test.h"
#include "order_book_manager.h"
#include <cassert>
#include <iostream>

using namespace OrderBook;
using namespace OrderBook::Benchmark;

void testMarketDataGenerator() {
    std::cout << "Testing MarketDataGenerator..." << std::endl;
    
    StressTestConfig config;
    config.symbolCount = 10;
    config.priceLevelsPerSide = 5;
    
    MarketDataGenerator generator(config);
    
    // Test symbol generation
    Symbol symbol = generator.generateSymbol();
    assert(!symbol.empty());
    assert(symbol.find("SYM") == 0);  // Should start with "SYM"
    
    // Test price level generation
    auto bidLevels = generator.generatePriceLevels(5, Side::BID);
    assert(bidLevels.size() == 5);
    
    auto askLevels = generator.generatePriceLevels(5, Side::ASK);
    assert(askLevels.size() == 5);
    
    // Test snapshot generation
    auto snapshot = generator.generateSnapshot("TEST");
    assert(!snapshot.first.empty());   // Bids
    assert(!snapshot.second.empty());  // Asks
    
    // Test update generation
    auto update = generator.generateUpdate("TEST");
    assert(!update.first.empty() || !update.second.empty());  // At least one side should have updates
    
    std::cout << "MarketDataGenerator test passed." << std::endl;
}

void testThroughputBenchmark() {
    std::cout << "Testing ThroughputBenchmark..." << std::endl;
    
    StressTestConfig config;
    config.symbolCount = 5;
    config.priceLevelsPerSide = 10;
    config.updateCount = 100;
    config.snapshotCount = 10;
    config.updateRatio = 0.8;
    config.threadCount = 1;
    
    OrderBookManager manager;
    ThroughputBenchmark benchmark(config);
    
    // Test update throughput
    ThroughputStats updateStats = benchmark.runUpdateThroughputTest(manager);
    assert(updateStats.totalOperations == config.updateCount);
    assert(updateStats.operationsPerSecond > 0);
    assert(updateStats.durationSeconds > 0);
    
    std::cout << "Update throughput: " << updateStats.operationsPerSecond << " ops/sec" << std::endl;
    
    // Test snapshot throughput
    OrderBookManager manager2;
    ThroughputStats snapshotStats = benchmark.runSnapshotThroughputTest(manager2);
    assert(snapshotStats.totalOperations == config.snapshotCount);
    assert(snapshotStats.operationsPerSecond > 0);
    
    std::cout << "Snapshot throughput: " << snapshotStats.operationsPerSecond << " ops/sec" << std::endl;
    
    std::cout << "ThroughputBenchmark test passed." << std::endl;
}

void testMultiSymbolStressTester() {
    std::cout << "Testing MultiSymbolStressTester..." << std::endl;
    
    StressTestConfig config;
    config.symbolCount = 20;
    config.priceLevelsPerSide = 10;
    config.updateCount = 200;
    config.snapshotCount = 20;
    config.updateRatio = 0.9;
    config.enableMemoryTracking = true;
    
    MultiSymbolStressTester tester(config);
    
    // Test stress test
    ThroughputStats stressStats = tester.runStressTest();
    assert(stressStats.totalOperations > 0);
    assert(stressStats.operationsPerSecond > 0);
    
    std::cout << "Stress test throughput: " << stressStats.operationsPerSecond << " ops/sec" << std::endl;
    
    // Test memory pressure test
    MemoryStats memoryStats = tester.runMemoryPressureTest();
    // Memory stats might be empty if tracking is not enabled, but should not crash
    
    std::cout << "MultiSymbolStressTester test passed." << std::endl;
}

void testRegressionDetector() {
    std::cout << "Testing RegressionDetector..." << std::endl;
    
    // Create baseline stats
    ThroughputStats baseline;
    baseline.operationsPerSecond = 10000.0;
    baseline.latencyStats.mean = 1000.0;  // 1 microsecond
    
    // Test no regression case
    ThroughputStats current = baseline;
    current.operationsPerSecond = 9500.0;  // 5% slower
    current.latencyStats.mean = 1100.0;    // 10% higher latency
    
    bool throughputOk = RegressionDetector::checkThroughputRegression(baseline, current, 10.0);
    bool latencyOk = RegressionDetector::checkLatencyRegression(baseline.latencyStats, current.latencyStats, 15.0);
    
    assert(throughputOk);  // Within 10% tolerance
    assert(latencyOk);     // Within 15% tolerance
    
    // Test regression case
    ThroughputStats regressed = baseline;
    regressed.operationsPerSecond = 8000.0;  // 20% slower
    regressed.latencyStats.mean = 1500.0;    // 50% higher latency
    
    bool throughputRegressed = RegressionDetector::checkThroughputRegression(baseline, regressed, 10.0);
    bool latencyRegressed = RegressionDetector::checkLatencyRegression(baseline.latencyStats, regressed.latencyStats, 15.0);
    
    assert(!throughputRegressed);  // Beyond 10% tolerance
    assert(!latencyRegressed);     // Beyond 15% tolerance
    
    // Test report generation
    std::string report = RegressionDetector::generateRegressionReport(baseline, current);
    assert(report.find("Performance Regression Analysis") != std::string::npos);
    
    std::cout << "RegressionDetector test passed." << std::endl;
}

void testStressTestReporter() {
    std::cout << "Testing StressTestReporter..." << std::endl;
    
    StressTestConfig config;
    config.symbolCount = 100;
    config.updateCount = 1000;
    
    ThroughputStats stats;
    stats.totalOperations = 1000;
    stats.operationsPerSecond = 5000.0;
    stats.durationSeconds = 0.2;
    stats.latencyStats.mean = 500.0;
    stats.latencyStats.p95 = 800.0;
    stats.latencyStats.count = 1000;
    
    // Test throughput report
    std::string throughputReport = StressTestReporter::formatThroughputReport(stats, "Test Benchmark");
    assert(throughputReport.find("Test Benchmark") != std::string::npos);
    assert(throughputReport.find("5000.00") != std::string::npos);  // Operations per second
    
    // Test config report
    std::string configReport = StressTestReporter::formatConfig(config);
    assert(configReport.find("100") != std::string::npos);  // Symbol count
    assert(configReport.find("1000") != std::string::npos); // Update count
    
    std::cout << "StressTestReporter test passed." << std::endl;
}

void testEndToEndStressTest() {
    std::cout << "Testing end-to-end stress test..." << std::endl;
    
    StressTestConfig config;
    config.symbolCount = 10;
    config.priceLevelsPerSide = 5;
    config.updateCount = 50;
    config.snapshotCount = 10;
    config.updateRatio = 0.8;
    config.threadCount = 1;
    config.enableMemoryTracking = false;  // Disable for simpler test
    
    MultiSymbolStressTester tester(config);
    ThroughputStats results = tester.runStressTest();
    
    // Verify results make sense
    assert(results.totalOperations > 0);
    assert(results.operationsPerSecond > 0);
    assert(results.durationSeconds > 0);
    
    // Generate comprehensive report
    std::vector<std::pair<std::string, ThroughputStats>> testResults;
    testResults.emplace_back("End-to-End Test", results);
    
    std::string report = StressTestReporter::generateComprehensiveReport(config, testResults);
    assert(!report.empty());
    
    std::cout << "End-to-end stress test completed successfully." << std::endl;
    std::cout << "Throughput: " << results.operationsPerSecond << " ops/sec" << std::endl;
}

int main() {
    try {
        testMarketDataGenerator();
        testThroughputBenchmark();
        testMultiSymbolStressTester();
        testRegressionDetector();
        testStressTestReporter();
        testEndToEndStressTest();
        
        std::cout << "\nAll stress test framework tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Test failed with unknown exception" << std::endl;
        return 1;
    }
}