#include "stress_test.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <future>

namespace OrderBook {
namespace Benchmark {

// MarketDataGenerator implementation
MarketDataGenerator::MarketDataGenerator(const StressTestConfig& config) 
    : config_(config), rng_(config.randomSeed),
      priceDistribution_(1.0, 1000.0),
      quantityDistribution_(0.1, 100.0),
      symbolDistribution_(0, static_cast<int>(config.symbolCount - 1)) {
    initializeSymbols();
}

void MarketDataGenerator::initializeSymbols() {
    symbols_.reserve(config_.symbolCount);
    for (size_t i = 0; i < config_.symbolCount; ++i) {
        symbols_.push_back("SYM" + std::to_string(i));
    }
}

Symbol MarketDataGenerator::generateSymbol() {
    if (symbols_.empty()) {
        return "DEFAULT";
    }
    return symbols_[symbolDistribution_(rng_)];
}

std::vector<PriceLevel> MarketDataGenerator::generatePriceLevels(size_t count, Side side) {
    std::vector<PriceLevel> levels;
    levels.reserve(count);
    
    Price basePrice = doubleToPrice(priceDistribution_(rng_));
    
    for (size_t i = 0; i < count; ++i) {
        Price price;
        if (side == Side::BID) {
            // Bids should be descending from base price
            price = basePrice - doubleToPrice(i * 0.01);
        } else {
            // Asks should be ascending from base price
            price = basePrice + doubleToPrice(i * 0.01);
        }
        
        Quantity quantity = generateQuantity();
        levels.emplace_back(price, quantity);
    }
    
    return levels;
}

PriceLevel MarketDataGenerator::generatePriceUpdate(Side side) {
    Price basePrice = doubleToPrice(priceDistribution_(rng_));
    Price price = generatePrice(basePrice, 0.05);  // 5% variation
    Quantity quantity = generateQuantity();
    
    // 10% chance of zero quantity (removal)
    std::uniform_real_distribution<double> removalChance(0.0, 1.0);
    if (removalChance(rng_) < 0.1) {
        quantity = ZERO_QUANTITY;
    }
    
    return PriceLevel(price, quantity);
}

std::pair<std::vector<PriceLevel>, std::vector<PriceLevel>> 
MarketDataGenerator::generateSnapshot(const Symbol& symbol) {
    auto bids = generatePriceLevels(config_.priceLevelsPerSide, Side::BID);
    auto asks = generatePriceLevels(config_.priceLevelsPerSide, Side::ASK);
    return std::make_pair(std::move(bids), std::move(asks));
}

std::pair<std::vector<PriceLevel>, std::vector<PriceLevel>> 
MarketDataGenerator::generateUpdate(const Symbol& symbol) {
    std::vector<PriceLevel> bids, asks;
    
    // Generate 1-5 bid updates
    std::uniform_int_distribution<int> updateCount(1, 5);
    int bidUpdates = updateCount(rng_);
    int askUpdates = updateCount(rng_);
    
    for (int i = 0; i < bidUpdates; ++i) {
        bids.push_back(generatePriceUpdate(Side::BID));
    }
    
    for (int i = 0; i < askUpdates; ++i) {
        asks.push_back(generatePriceUpdate(Side::ASK));
    }
    
    return std::make_pair(std::move(bids), std::move(asks));
}

Price MarketDataGenerator::generatePrice(Price basePrice, double variation) {
    std::uniform_real_distribution<double> variationDist(-variation, variation);
    double factor = 1.0 + variationDist(rng_);
    return static_cast<Price>(basePrice * factor);
}

Quantity MarketDataGenerator::generateQuantity() {
    return doubleToQuantity(quantityDistribution_(rng_));
}

// ThroughputBenchmark implementation
ThroughputBenchmark::ThroughputBenchmark(const StressTestConfig& config)
    : config_(config), generator_(config), harness_("Throughput Benchmark") {}

ThroughputStats ThroughputBenchmark::runUpdateThroughputTest(OrderBookManager& manager) {
    ThroughputStats stats;
    
    // Initialize with snapshots first
    for (const auto& symbol : generator_.getSymbols()) {
        auto snapshot = generator_.generateSnapshot(symbol);
        manager.processSnapshot(symbol, snapshot.first, snapshot.second);
    }
    
    // Measure update throughput
    auto startTime = std::chrono::high_resolution_clock::now();
    
    for (size_t i = 0; i < config_.updateCount; ++i) {
        Symbol symbol = generator_.generateSymbol();
        auto update = generator_.generateUpdate(symbol);
        
        Timer timer;
        timer.start();
        manager.processUpdate(symbol, update.first, update.second);
        int64_t latency = timer.stop();
        
        latencyMeasurement_.addMeasurement(latency);
    }
    
    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime);
    
    stats.durationSeconds = duration.count() / 1000000.0;
    stats.totalOperations = config_.updateCount;
    stats.operationsPerSecond = stats.totalOperations / stats.durationSeconds;
    stats.updatesPerSecond = stats.operationsPerSecond;
    stats.latencyStats = latencyMeasurement_.calculateStats();
    
    return stats;
}

ThroughputStats ThroughputBenchmark::runSnapshotThroughputTest(OrderBookManager& manager) {
    ThroughputStats stats;
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    for (size_t i = 0; i < config_.snapshotCount; ++i) {
        Symbol symbol = generator_.generateSymbol();
        auto snapshot = generator_.generateSnapshot(symbol);
        
        Timer timer;
        timer.start();
        manager.processSnapshot(symbol, snapshot.first, snapshot.second);
        int64_t latency = timer.stop();
        
        latencyMeasurement_.addMeasurement(latency);
    }
    
    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime);
    
    stats.durationSeconds = duration.count() / 1000000.0;
    stats.totalOperations = config_.snapshotCount;
    stats.operationsPerSecond = stats.totalOperations / stats.durationSeconds;
    stats.snapshotsPerSecond = stats.operationsPerSecond;
    stats.latencyStats = latencyMeasurement_.calculateStats();
    
    return stats;
}

ThroughputStats ThroughputBenchmark::runMixedWorkloadTest(OrderBookManager& manager) {
    ThroughputStats stats;
    
    size_t totalOps = config_.updateCount + config_.snapshotCount;
    size_t updateOps = static_cast<size_t>(totalOps * config_.updateRatio);
    size_t snapshotOps = totalOps - updateOps;
    
    // Initialize with some snapshots
    for (size_t i = 0; i < std::min(snapshotOps / 2, generator_.getSymbols().size()); ++i) {
        auto snapshot = generator_.generateSnapshot(generator_.getSymbols()[i]);
        manager.processSnapshot(generator_.getSymbols()[i], snapshot.first, snapshot.second);
    }
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    std::mt19937 localRng(config_.randomSeed);
    std::uniform_real_distribution<double> operationChoice(0.0, 1.0);
    
    for (size_t i = 0; i < totalOps; ++i) {
        Symbol symbol = generator_.generateSymbol();
        Timer timer;
        timer.start();
        
        if (operationChoice(localRng) < config_.updateRatio && updateOps > 0) {
            auto update = generator_.generateUpdate(symbol);
            manager.processUpdate(symbol, update.first, update.second);
            updateOps--;
        } else if (snapshotOps > 0) {
            auto snapshot = generator_.generateSnapshot(symbol);
            manager.processSnapshot(symbol, snapshot.first, snapshot.second);
            snapshotOps--;
        }
        
        int64_t latency = timer.stop();
        latencyMeasurement_.addMeasurement(latency);
    }
    
    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime);
    
    stats.durationSeconds = duration.count() / 1000000.0;
    stats.totalOperations = totalOps;
    stats.operationsPerSecond = stats.totalOperations / stats.durationSeconds;
    stats.latencyStats = latencyMeasurement_.calculateStats();
    
    return stats;
}

ThroughputStats ThroughputBenchmark::runConcurrentAccessTest(OrderBookManager& manager) {
    ThroughputStats stats;
    
    // Initialize with snapshots
    for (const auto& symbol : generator_.getSymbols()) {
        auto snapshot = generator_.generateSnapshot(symbol);
        manager.processSnapshot(symbol, snapshot.first, snapshot.second);
    }
    
    std::atomic<size_t> totalOperations(0);
    std::vector<std::future<void>> futures;
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    // Launch worker threads
    for (size_t t = 0; t < config_.threadCount; ++t) {
        futures.push_back(std::async(std::launch::async, [&, t]() {
            MarketDataGenerator threadGenerator(config_);
            size_t opsPerThread = config_.updateCount / config_.threadCount;
            
            for (size_t i = 0; i < opsPerThread; ++i) {
                Symbol symbol = threadGenerator.generateSymbol();
                auto update = threadGenerator.generateUpdate(symbol);
                manager.processUpdate(symbol, update.first, update.second);
                totalOperations++;
            }
        }));
    }
    
    // Wait for all threads to complete
    for (auto& future : futures) {
        future.wait();
    }
    
    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime);
    
    stats.durationSeconds = duration.count() / 1000000.0;
    stats.totalOperations = totalOperations.load();
    stats.operationsPerSecond = stats.totalOperations / stats.durationSeconds;
    
    return stats;
}

// MultiSymbolStressTester implementation
MultiSymbolStressTester::MultiSymbolStressTester(const StressTestConfig& config)
    : config_(config), generator_(config) {
    initializeManager();
}

void MultiSymbolStressTester::initializeManager() {
    manager_ = std::make_unique<OrderBookManager>();
}

ThroughputStats MultiSymbolStressTester::runStressTest() {
    ThroughputBenchmark benchmark(config_);
    return benchmark.runMixedWorkloadTest(*manager_);
}

MemoryStats MultiSymbolStressTester::runMemoryPressureTest() {
    if (config_.enableMemoryTracking) {
        MemoryProfiler::getInstance().setEnabled(true);
        MemoryProfiler::getInstance().reset();
    }
    
    // Initialize all symbols with snapshots
    for (const auto& symbol : generator_.getSymbols()) {
        auto snapshot = generator_.generateSnapshot(symbol);
        manager_->processSnapshot(symbol, snapshot.first, snapshot.second);
    }
    
    // Run updates to stress memory
    for (size_t i = 0; i < config_.updateCount; ++i) {
        Symbol symbol = generator_.generateSymbol();
        auto update = generator_.generateUpdate(symbol);
        manager_->processUpdate(symbol, update.first, update.second);
    }
    
    if (config_.enableMemoryTracking) {
        return MemoryProfiler::getInstance().getStats();
    }
    
    return MemoryStats();
}

bool MultiSymbolStressTester::runRegressionTest(const ThroughputStats& baselineStats) {
    ThroughputStats currentStats = runStressTest();
    
    bool throughputOk = RegressionDetector::checkThroughputRegression(baselineStats, currentStats);
    bool latencyOk = RegressionDetector::checkLatencyRegression(baselineStats.latencyStats, currentStats.latencyStats);
    
    return throughputOk && latencyOk;
}

ThroughputStats MultiSymbolStressTester::runEnduranceTest(size_t durationMinutes) {
    ThroughputStats stats;
    
    double durationSeconds = durationMinutes * 60.0;
    auto startTime = std::chrono::high_resolution_clock::now();
    
    size_t operations = runOperationsForDuration(durationSeconds);
    
    auto endTime = std::chrono::high_resolution_clock::now();
    auto actualDuration = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime);
    
    stats.durationSeconds = actualDuration.count() / 1000000.0;
    stats.totalOperations = operations;
    stats.operationsPerSecond = operations / stats.durationSeconds;
    
    return stats;
}

size_t MultiSymbolStressTester::runOperationsForDuration(double durationSeconds) {
    auto startTime = std::chrono::high_resolution_clock::now();
    size_t operations = 0;
    
    while (true) {
        auto currentTime = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(currentTime - startTime);
        
        if (elapsed.count() / 1000000.0 >= durationSeconds) {
            break;
        }
        
        Symbol symbol = generator_.generateSymbol();
        auto update = generator_.generateUpdate(symbol);
        manager_->processUpdate(symbol, update.first, update.second);
        operations++;
    }
    
    return operations;
}

// RegressionDetector implementation
bool RegressionDetector::checkThroughputRegression(const ThroughputStats& baseline,
                                                  const ThroughputStats& current,
                                                  double tolerancePercent) {
    if (baseline.operationsPerSecond == 0) {
        return true;  // No baseline to compare against
    }
    
    double degradation = (baseline.operationsPerSecond - current.operationsPerSecond) / 
                        baseline.operationsPerSecond * 100.0;
    
    return degradation <= tolerancePercent;
}

bool RegressionDetector::checkLatencyRegression(const LatencyStats& baseline,
                                               const LatencyStats& current,
                                               double tolerancePercent) {
    if (baseline.mean == 0) {
        return true;  // No baseline to compare against
    }
    
    double increase = (current.mean - baseline.mean) / baseline.mean * 100.0;
    
    return increase <= tolerancePercent;
}

bool RegressionDetector::checkMemoryRegression(const MemoryStats& baseline,
                                              const MemoryStats& current,
                                              double tolerancePercent) {
    if (baseline.peakUsage == 0) {
        return true;  // No baseline to compare against
    }
    
    double increase = static_cast<double>(current.peakUsage - baseline.peakUsage) / 
                     baseline.peakUsage * 100.0;
    
    return increase <= tolerancePercent;
}

std::string RegressionDetector::generateRegressionReport(const ThroughputStats& baseline,
                                                        const ThroughputStats& current) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    
    oss << "Performance Regression Analysis\n";
    oss << "===============================\n";
    
    // Throughput comparison
    double throughputChange = (current.operationsPerSecond - baseline.operationsPerSecond) / 
                             baseline.operationsPerSecond * 100.0;
    oss << "Throughput Change: " << throughputChange << "%\n";
    oss << "Baseline: " << baseline.operationsPerSecond << " ops/sec\n";
    oss << "Current:  " << current.operationsPerSecond << " ops/sec\n\n";
    
    // Latency comparison
    double latencyChange = (current.latencyStats.mean - baseline.latencyStats.mean) / 
                          baseline.latencyStats.mean * 100.0;
    oss << "Latency Change: " << latencyChange << "%\n";
    oss << "Baseline Mean: " << ResultFormatter::formatLatency(baseline.latencyStats.mean) << "\n";
    oss << "Current Mean:  " << ResultFormatter::formatLatency(current.latencyStats.mean) << "\n";
    
    return oss.str();
}

// StressTestReporter implementation
std::string StressTestReporter::formatThroughputReport(const ThroughputStats& stats,
                                                      const std::string& testName) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    
    oss << "Stress Test Report: " << testName << "\n";
    oss << "==========================================\n";
    oss << "Duration:           " << stats.durationSeconds << " seconds\n";
    oss << "Total Operations:   " << stats.totalOperations << "\n";
    oss << "Operations/Second:  " << stats.operationsPerSecond << "\n";
    oss << "Updates/Second:     " << stats.updatesPerSecond << "\n";
    oss << "Snapshots/Second:   " << stats.snapshotsPerSecond << "\n\n";
    
    if (stats.latencyStats.count > 0) {
        oss << "Latency Statistics:\n";
        oss << "Mean:     " << ResultFormatter::formatLatency(stats.latencyStats.mean) << "\n";
        oss << "Median:   " << ResultFormatter::formatLatency(stats.latencyStats.median) << "\n";
        oss << "95th %:   " << ResultFormatter::formatLatency(stats.latencyStats.p95) << "\n";
        oss << "99th %:   " << ResultFormatter::formatLatency(stats.latencyStats.p99) << "\n";
    }
    
    return oss.str();
}

std::string StressTestReporter::formatConfig(const StressTestConfig& config) {
    std::ostringstream oss;
    
    oss << "Stress Test Configuration\n";
    oss << "=========================\n";
    oss << "Symbol Count:        " << config.symbolCount << "\n";
    oss << "Price Levels/Side:   " << config.priceLevelsPerSide << "\n";
    oss << "Update Count:        " << config.updateCount << "\n";
    oss << "Snapshot Count:      " << config.snapshotCount << "\n";
    oss << "Update Ratio:        " << (config.updateRatio * 100) << "%\n";
    oss << "Thread Count:        " << config.threadCount << "\n";
    oss << "Memory Tracking:     " << (config.enableMemoryTracking ? "Enabled" : "Disabled") << "\n";
    oss << "Random Seed:         " << config.randomSeed << "\n";
    
    return oss.str();
}

std::string StressTestReporter::generateComprehensiveReport(
    const StressTestConfig& config,
    const std::vector<std::pair<std::string, ThroughputStats>>& results) {
    
    std::ostringstream oss;
    
    oss << formatConfig(config) << "\n\n";
    
    for (const auto& result : results) {
        oss << formatThroughputReport(result.second, result.first) << "\n\n";
    }
    
    return oss.str();
}

} // namespace Benchmark
} // namespace OrderBook