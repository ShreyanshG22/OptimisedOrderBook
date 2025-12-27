#pragma once

#include "benchmark.h"
#include "memory_profiler.h"
#include "order_book_manager.h"
#include "types.h"
#include <vector>
#include <string>
#include <random>
#include <chrono>
#include <functional>
#include <thread>
#include <atomic>

namespace OrderBook {
namespace Benchmark {

/**
 * Throughput measurement results
 */
struct ThroughputStats {
    double operationsPerSecond;     // Operations per second
    double updatesPerSecond;        // Updates per second
    double snapshotsPerSecond;      // Snapshots per second
    size_t totalOperations;         // Total operations processed
    double durationSeconds;         // Test duration in seconds
    LatencyStats latencyStats;      // Latency statistics
    MemoryStats memoryStats;        // Memory usage statistics
    
    ThroughputStats() : operationsPerSecond(0), updatesPerSecond(0), 
                       snapshotsPerSecond(0), totalOperations(0), 
                       durationSeconds(0) {}
};

/**
 * Stress test configuration
 */
struct StressTestConfig {
    size_t symbolCount;             // Number of symbols to test
    size_t priceLevelsPerSide;      // Price levels per side
    size_t updateCount;             // Number of updates to generate
    size_t snapshotCount;           // Number of snapshots to generate
    double updateRatio;             // Ratio of updates to snapshots (0.0-1.0)
    size_t threadCount;             // Number of concurrent threads
    bool enableMemoryTracking;      // Whether to track memory usage
    uint32_t randomSeed;            // Random seed for reproducibility
    
    StressTestConfig() : symbolCount(1000), priceLevelsPerSide(50), 
                        updateCount(100000), snapshotCount(1000),
                        updateRatio(0.9), threadCount(1), 
                        enableMemoryTracking(true), randomSeed(42) {}
};

/**
 * Market data generator for stress testing
 */
class MarketDataGenerator {
public:
    /**
     * Constructor with configuration
     * @param config Stress test configuration
     */
    explicit MarketDataGenerator(const StressTestConfig& config);

    /**
     * Generate a random symbol
     * @return Random trading symbol
     */
    Symbol generateSymbol();

    /**
     * Generate random price levels for a snapshot
     * @param count Number of price levels to generate
     * @param side Bid or ask side
     * @return Vector of price levels
     */
    std::vector<PriceLevel> generatePriceLevels(size_t count, Side side);

    /**
     * Generate a random price update
     * @param side Bid or ask side
     * @return Single price level update
     */
    PriceLevel generatePriceUpdate(Side side);

    /**
     * Generate a complete snapshot event
     * @param symbol Trading symbol
     * @return Pair of bid and ask price levels
     */
    std::pair<std::vector<PriceLevel>, std::vector<PriceLevel>> 
    generateSnapshot(const Symbol& symbol);

    /**
     * Generate a differential update event
     * @param symbol Trading symbol
     * @return Pair of bid and ask price level updates
     */
    std::pair<std::vector<PriceLevel>, std::vector<PriceLevel>> 
    generateUpdate(const Symbol& symbol);

    /**
     * Get list of all generated symbols
     * @return Vector of symbols
     */
    const std::vector<Symbol>& getSymbols() const { return symbols_; }

private:
    StressTestConfig config_;
    std::mt19937 rng_;
    std::vector<Symbol> symbols_;
    std::uniform_real_distribution<double> priceDistribution_;
    std::uniform_real_distribution<double> quantityDistribution_;
    std::uniform_int_distribution<int> symbolDistribution_;

    /**
     * Initialize symbol list
     */
    void initializeSymbols();

    /**
     * Generate a random price around a base value
     * @param basePrice Base price to vary around
     * @param variation Maximum variation percentage
     * @return Generated price
     */
    Price generatePrice(Price basePrice, double variation = 0.1);

    /**
     * Generate a random quantity
     * @return Generated quantity
     */
    Quantity generateQuantity();
};

/**
 * Throughput benchmark for measuring operations per second
 */
class ThroughputBenchmark {
public:
    /**
     * Constructor with configuration
     * @param config Stress test configuration
     */
    explicit ThroughputBenchmark(const StressTestConfig& config);

    /**
     * Run sustained update processing benchmark
     * @param manager Order book manager to test
     * @return Throughput statistics
     */
    ThroughputStats runUpdateThroughputTest(OrderBookManager& manager);

    /**
     * Run snapshot processing benchmark
     * @param manager Order book manager to test
     * @return Throughput statistics
     */
    ThroughputStats runSnapshotThroughputTest(OrderBookManager& manager);

    /**
     * Run mixed workload benchmark (snapshots + updates)
     * @param manager Order book manager to test
     * @return Throughput statistics
     */
    ThroughputStats runMixedWorkloadTest(OrderBookManager& manager);

    /**
     * Run concurrent access benchmark
     * @param manager Order book manager to test
     * @return Throughput statistics
     */
    ThroughputStats runConcurrentAccessTest(OrderBookManager& manager);

private:
    StressTestConfig config_;
    MarketDataGenerator generator_;
    BenchmarkHarness harness_;
    LatencyMeasurement latencyMeasurement_;
};

/**
 * Large-scale multi-symbol stress tester
 */
class MultiSymbolStressTester {
public:
    /**
     * Constructor with configuration
     * @param config Stress test configuration
     */
    explicit MultiSymbolStressTester(const StressTestConfig& config);

    /**
     * Run stress test with many symbols
     * @return Stress test results
     */
    ThroughputStats runStressTest();

    /**
     * Run memory pressure test
     * @return Memory usage statistics
     */
    MemoryStats runMemoryPressureTest();

    /**
     * Run performance regression test
     * @param baselineStats Baseline performance to compare against
     * @return true if performance is within acceptable range
     */
    bool runRegressionTest(const ThroughputStats& baselineStats);

    /**
     * Run endurance test (long-running)
     * @param durationMinutes Test duration in minutes
     * @return Endurance test results
     */
    ThroughputStats runEnduranceTest(size_t durationMinutes);

private:
    StressTestConfig config_;
    MarketDataGenerator generator_;
    std::unique_ptr<OrderBookManager> manager_;
    
    /**
     * Initialize order book manager
     */
    void initializeManager();

    /**
     * Run test operations for specified duration
     * @param durationSeconds Test duration in seconds
     * @return Number of operations completed
     */
    size_t runOperationsForDuration(double durationSeconds);
};

/**
 * Performance regression detector
 */
class RegressionDetector {
public:
    /**
     * Compare throughput statistics for regression
     * @param baseline Baseline performance statistics
     * @param current Current performance statistics
     * @param tolerancePercent Acceptable performance degradation percentage
     * @return true if performance is within tolerance
     */
    static bool checkThroughputRegression(const ThroughputStats& baseline,
                                         const ThroughputStats& current,
                                         double tolerancePercent = 10.0);

    /**
     * Compare latency statistics for regression
     * @param baseline Baseline latency statistics
     * @param current Current latency statistics
     * @param tolerancePercent Acceptable latency increase percentage
     * @return true if latency is within tolerance
     */
    static bool checkLatencyRegression(const LatencyStats& baseline,
                                      const LatencyStats& current,
                                      double tolerancePercent = 20.0);

    /**
     * Compare memory usage for regression
     * @param baseline Baseline memory statistics
     * @param current Current memory statistics
     * @param tolerancePercent Acceptable memory increase percentage
     * @return true if memory usage is within tolerance
     */
    static bool checkMemoryRegression(const MemoryStats& baseline,
                                     const MemoryStats& current,
                                     double tolerancePercent = 15.0);

    /**
     * Generate regression analysis report
     * @param baseline Baseline statistics
     * @param current Current statistics
     * @return Formatted regression report
     */
    static std::string generateRegressionReport(const ThroughputStats& baseline,
                                               const ThroughputStats& current);
};

/**
 * Stress test result formatter
 */
class StressTestReporter {
public:
    /**
     * Format throughput statistics
     * @param stats Throughput statistics to format
     * @param testName Name of the test
     * @return Formatted report string
     */
    static std::string formatThroughputReport(const ThroughputStats& stats,
                                            const std::string& testName);

    /**
     * Format stress test configuration
     * @param config Configuration to format
     * @return Formatted configuration string
     */
    static std::string formatConfig(const StressTestConfig& config);

    /**
     * Generate comprehensive stress test report
     * @param config Test configuration
     * @param results Test results
     * @return Complete formatted report
     */
    static std::string generateComprehensiveReport(const StressTestConfig& config,
                                                  const std::vector<std::pair<std::string, ThroughputStats>>& results);
};

} // namespace Benchmark
} // namespace OrderBook