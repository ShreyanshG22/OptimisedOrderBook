#pragma once

#include <chrono>
#include <vector>
#include <string>
#include <functional>
#include <algorithm>
#include <numeric>
#include <cmath>

namespace OrderBook {
namespace Benchmark {

/**
 * High-resolution timer for measuring operation latencies
 */
class Timer {
public:
    using Clock = std::chrono::high_resolution_clock;
    using TimePoint = Clock::time_point;
    using Duration = std::chrono::nanoseconds;

    /**
     * Start timing measurement
     */
    void start() {
        startTime_ = Clock::now();
    }

    /**
     * Stop timing and return elapsed nanoseconds
     * @return Elapsed time in nanoseconds
     */
    int64_t stop() {
        auto endTime = Clock::now();
        auto elapsed = std::chrono::duration_cast<Duration>(endTime - startTime_);
        return elapsed.count();
    }

    /**
     * Get current timestamp in nanoseconds since epoch
     * @return Current timestamp
     */
    static int64_t now() {
        auto now = Clock::now();
        return std::chrono::duration_cast<Duration>(now.time_since_epoch()).count();
    }

private:
    TimePoint startTime_;
};

/**
 * Statistical analysis for latency measurements
 */
struct LatencyStats {
    double mean;        // Average latency in nanoseconds
    double median;      // Median latency in nanoseconds
    double min;         // Minimum latency in nanoseconds
    double max;         // Maximum latency in nanoseconds
    double stddev;      // Standard deviation in nanoseconds
    double p95;         // 95th percentile in nanoseconds
    double p99;         // 99th percentile in nanoseconds
    double p999;        // 99.9th percentile in nanoseconds
    size_t count;       // Number of measurements

    LatencyStats() : mean(0), median(0), min(0), max(0), stddev(0), 
                     p95(0), p99(0), p999(0), count(0) {}
};

/**
 * Latency measurement collector and analyzer
 */
class LatencyMeasurement {
public:
    /**
     * Constructor with optional capacity reservation
     * @param reserveCapacity Initial capacity for measurements
     */
    explicit LatencyMeasurement(size_t reserveCapacity = 10000);

    /**
     * Add a latency measurement
     * @param latencyNs Latency in nanoseconds
     */
    void addMeasurement(int64_t latencyNs);

    /**
     * Clear all measurements
     */
    void clear();

    /**
     * Calculate statistical analysis of collected measurements
     * @return Statistical summary of latencies
     */
    LatencyStats calculateStats() const;

    /**
     * Get number of measurements collected
     * @return Number of measurements
     */
    size_t size() const { return measurements_.size(); }

    /**
     * Check if any measurements have been collected
     * @return true if measurements exist
     */
    bool empty() const { return measurements_.empty(); }

    /**
     * Get raw measurements (for advanced analysis)
     * @return Vector of latency measurements in nanoseconds
     */
    const std::vector<int64_t>& getMeasurements() const { return measurements_; }

private:
    std::vector<int64_t> measurements_;

    /**
     * Calculate percentile from sorted measurements
     * @param sortedMeasurements Sorted vector of measurements
     * @param percentile Percentile to calculate (0.0 to 1.0)
     * @return Percentile value
     */
    double calculatePercentile(const std::vector<int64_t>& sortedMeasurements, 
                              double percentile) const;
};

/**
 * Benchmark harness for timing operations
 */
class BenchmarkHarness {
public:
    using BenchmarkFunction = std::function<void()>;

    /**
     * Constructor with benchmark name
     * @param name Name of the benchmark
     */
    explicit BenchmarkHarness(const std::string& name);

    /**
     * Run a benchmark function multiple times and collect latency statistics
     * @param func Function to benchmark
     * @param iterations Number of iterations to run
     * @param warmupIterations Number of warmup iterations (not measured)
     * @return Statistical analysis of latencies
     */
    LatencyStats runBenchmark(BenchmarkFunction func, 
                             size_t iterations = 10000,
                             size_t warmupIterations = 1000);

    /**
     * Run a benchmark with custom setup and teardown
     * @param setupFunc Function to call before each iteration
     * @param benchmarkFunc Function to benchmark (timed)
     * @param teardownFunc Function to call after each iteration
     * @param iterations Number of iterations to run
     * @param warmupIterations Number of warmup iterations
     * @return Statistical analysis of latencies
     */
    LatencyStats runBenchmarkWithSetup(BenchmarkFunction setupFunc,
                                      BenchmarkFunction benchmarkFunc,
                                      BenchmarkFunction teardownFunc,
                                      size_t iterations = 10000,
                                      size_t warmupIterations = 1000);

    /**
     * Get the benchmark name
     * @return Benchmark name
     */
    const std::string& getName() const { return name_; }

private:
    std::string name_;
    Timer timer_;
    LatencyMeasurement measurement_;
};

/**
 * Benchmark result formatter
 */
class ResultFormatter {
public:
    /**
     * Format latency statistics as human-readable string
     * @param stats Latency statistics to format
     * @param benchmarkName Name of the benchmark
     * @return Formatted string representation
     */
    static std::string formatStats(const LatencyStats& stats, 
                                  const std::string& benchmarkName);

    /**
     * Format latency value with appropriate units
     * @param latencyNs Latency in nanoseconds
     * @return Formatted latency string with units
     */
    static std::string formatLatency(double latencyNs);

    /**
     * Convert nanoseconds to microseconds
     * @param nanoseconds Input in nanoseconds
     * @return Value in microseconds
     */
    static double nsToUs(double nanoseconds) { return nanoseconds / 1000.0; }

    /**
     * Convert nanoseconds to milliseconds
     * @param nanoseconds Input in nanoseconds
     * @return Value in milliseconds
     */
    static double nsToMs(double nanoseconds) { return nanoseconds / 1000000.0; }
};

} // namespace Benchmark
} // namespace OrderBook