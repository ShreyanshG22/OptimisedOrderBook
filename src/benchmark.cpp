#include "benchmark.h"
#include <iostream>
#include <iomanip>
#include <sstream>

namespace OrderBook {
namespace Benchmark {

// LatencyMeasurement implementation
LatencyMeasurement::LatencyMeasurement(size_t reserveCapacity) {
    measurements_.reserve(reserveCapacity);
}

void LatencyMeasurement::addMeasurement(int64_t latencyNs) {
    measurements_.push_back(latencyNs);
}

void LatencyMeasurement::clear() {
    measurements_.clear();
}

LatencyStats LatencyMeasurement::calculateStats() const {
    LatencyStats stats;
    
    if (measurements_.empty()) {
        return stats;
    }

    // Create sorted copy for percentile calculations
    std::vector<int64_t> sorted = measurements_;
    std::sort(sorted.begin(), sorted.end());

    stats.count = measurements_.size();
    stats.min = static_cast<double>(sorted.front());
    stats.max = static_cast<double>(sorted.back());

    // Calculate mean
    int64_t sum = std::accumulate(measurements_.begin(), measurements_.end(), 0LL);
    stats.mean = static_cast<double>(sum) / measurements_.size();

    // Calculate median
    stats.median = calculatePercentile(sorted, 0.5);

    // Calculate standard deviation
    double variance = 0.0;
    for (int64_t measurement : measurements_) {
        double diff = static_cast<double>(measurement) - stats.mean;
        variance += diff * diff;
    }
    variance /= measurements_.size();
    stats.stddev = std::sqrt(variance);

    // Calculate percentiles
    stats.p95 = calculatePercentile(sorted, 0.95);
    stats.p99 = calculatePercentile(sorted, 0.99);
    stats.p999 = calculatePercentile(sorted, 0.999);

    return stats;
}

double LatencyMeasurement::calculatePercentile(const std::vector<int64_t>& sortedMeasurements, 
                                              double percentile) const {
    if (sortedMeasurements.empty()) {
        return 0.0;
    }

    if (percentile <= 0.0) {
        return static_cast<double>(sortedMeasurements.front());
    }
    if (percentile >= 1.0) {
        return static_cast<double>(sortedMeasurements.back());
    }

    double index = percentile * (sortedMeasurements.size() - 1);
    size_t lowerIndex = static_cast<size_t>(std::floor(index));
    size_t upperIndex = static_cast<size_t>(std::ceil(index));

    if (lowerIndex == upperIndex) {
        return static_cast<double>(sortedMeasurements[lowerIndex]);
    }

    double weight = index - lowerIndex;
    double lowerValue = static_cast<double>(sortedMeasurements[lowerIndex]);
    double upperValue = static_cast<double>(sortedMeasurements[upperIndex]);

    return lowerValue + weight * (upperValue - lowerValue);
}

// BenchmarkHarness implementation
BenchmarkHarness::BenchmarkHarness(const std::string& name) : name_(name) {}

LatencyStats BenchmarkHarness::runBenchmark(BenchmarkFunction func, 
                                           size_t iterations,
                                           size_t warmupIterations) {
    measurement_.clear();
    measurement_ = LatencyMeasurement(iterations);

    // Warmup phase
    for (size_t i = 0; i < warmupIterations; ++i) {
        func();
    }

    // Measurement phase
    for (size_t i = 0; i < iterations; ++i) {
        timer_.start();
        func();
        int64_t latency = timer_.stop();
        measurement_.addMeasurement(latency);
    }

    return measurement_.calculateStats();
}

LatencyStats BenchmarkHarness::runBenchmarkWithSetup(BenchmarkFunction setupFunc,
                                                    BenchmarkFunction benchmarkFunc,
                                                    BenchmarkFunction teardownFunc,
                                                    size_t iterations,
                                                    size_t warmupIterations) {
    measurement_.clear();
    measurement_ = LatencyMeasurement(iterations);

    // Warmup phase
    for (size_t i = 0; i < warmupIterations; ++i) {
        setupFunc();
        benchmarkFunc();
        teardownFunc();
    }

    // Measurement phase
    for (size_t i = 0; i < iterations; ++i) {
        setupFunc();
        
        timer_.start();
        benchmarkFunc();
        int64_t latency = timer_.stop();
        
        teardownFunc();
        
        measurement_.addMeasurement(latency);
    }

    return measurement_.calculateStats();
}

// ResultFormatter implementation
std::string ResultFormatter::formatStats(const LatencyStats& stats, 
                                        const std::string& benchmarkName) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    
    oss << "Benchmark: " << benchmarkName << "\n";
    oss << "Iterations: " << stats.count << "\n";
    oss << "Mean:       " << formatLatency(stats.mean) << "\n";
    oss << "Median:     " << formatLatency(stats.median) << "\n";
    oss << "Min:        " << formatLatency(stats.min) << "\n";
    oss << "Max:        " << formatLatency(stats.max) << "\n";
    oss << "Std Dev:    " << formatLatency(stats.stddev) << "\n";
    oss << "95th %ile:  " << formatLatency(stats.p95) << "\n";
    oss << "99th %ile:  " << formatLatency(stats.p99) << "\n";
    oss << "99.9th %ile:" << formatLatency(stats.p999) << "\n";
    
    return oss.str();
}

std::string ResultFormatter::formatLatency(double latencyNs) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    
    if (latencyNs < 1000.0) {
        oss << latencyNs << " ns";
    } else if (latencyNs < 1000000.0) {
        oss << nsToUs(latencyNs) << " μs";
    } else {
        oss << nsToMs(latencyNs) << " ms";
    }
    
    return oss.str();
}

} // namespace Benchmark
} // namespace OrderBook