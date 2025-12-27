#include "benchmark.h"
#include <cassert>
#include <iostream>
#include <thread>
#include <chrono>

using namespace OrderBook::Benchmark;

void testTimer() {
    std::cout << "Testing Timer..." << std::endl;
    
    Timer timer;
    timer.start();
    
    // Sleep for a known duration
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    
    int64_t elapsed = timer.stop();
    
    // Should be approximately 10 million nanoseconds (10ms)
    // Allow for some variance due to system scheduling
    assert(elapsed > 8000000);  // At least 8ms
    assert(elapsed < 20000000); // Less than 20ms
    
    std::cout << "Timer test passed. Elapsed: " << elapsed << " ns" << std::endl;
}

void testLatencyMeasurement() {
    std::cout << "Testing LatencyMeasurement..." << std::endl;
    
    LatencyMeasurement measurement;
    
    // Add some test measurements
    std::vector<int64_t> testData = {100, 200, 150, 300, 250, 180, 220, 170, 190, 210};
    for (int64_t value : testData) {
        measurement.addMeasurement(value);
    }
    
    LatencyStats stats = measurement.calculateStats();
    
    // Verify basic statistics
    assert(stats.count == 10);
    assert(stats.min == 100.0);
    assert(stats.max == 300.0);
    assert(stats.mean == 197.0); // Sum is 1970, mean is 197
    
    // Verify median (sorted: 100, 150, 170, 180, 190, 200, 210, 220, 250, 300)
    // Median should be average of 5th and 6th elements: (190 + 200) / 2 = 195
    assert(std::abs(stats.median - 195.0) < 0.1);
    
    std::cout << "LatencyMeasurement test passed." << std::endl;
    std::cout << "Mean: " << stats.mean << ", Median: " << stats.median << std::endl;
}

void testBenchmarkHarness() {
    std::cout << "Testing BenchmarkHarness..." << std::endl;
    
    BenchmarkHarness harness("Test Benchmark");
    
    // Simple function that does some work
    auto testFunction = []() {
        volatile int sum = 0;
        for (int i = 0; i < 1000; ++i) {
            sum += i;
        }
    };
    
    LatencyStats stats = harness.runBenchmark(testFunction, 100, 10);
    
    // Verify we got measurements
    assert(stats.count == 100);
    assert(stats.mean > 0);
    assert(stats.min > 0);
    assert(stats.max >= stats.min);
    assert(stats.p95 >= stats.median);
    assert(stats.p99 >= stats.p95);
    
    std::cout << "BenchmarkHarness test passed." << std::endl;
    std::cout << ResultFormatter::formatStats(stats, harness.getName()) << std::endl;
}

void testBenchmarkWithSetup() {
    std::cout << "Testing BenchmarkHarness with setup/teardown..." << std::endl;
    
    BenchmarkHarness harness("Setup/Teardown Test");
    
    int counter = 0;
    
    auto setup = [&counter]() {
        counter = 0;
    };
    
    auto benchmark = [&counter]() {
        for (int i = 0; i < 100; ++i) {
            counter += i;
        }
    };
    
    auto teardown = [&counter]() {
        counter = 0;
    };
    
    LatencyStats stats = harness.runBenchmarkWithSetup(setup, benchmark, teardown, 50, 5);
    
    // Verify we got measurements
    assert(stats.count == 50);
    assert(stats.mean > 0);
    assert(counter == 0); // Should be reset by teardown
    
    std::cout << "Setup/Teardown test passed." << std::endl;
}

void testResultFormatter() {
    std::cout << "Testing ResultFormatter..." << std::endl;
    
    LatencyStats stats;
    stats.count = 1000;
    stats.mean = 1500.0;    // 1.5 μs
    stats.median = 1400.0;  // 1.4 μs
    stats.min = 800.0;      // 800 ns
    stats.max = 5000.0;     // 5 μs
    stats.stddev = 500.0;   // 500 ns
    stats.p95 = 2500.0;     // 2.5 μs
    stats.p99 = 3500.0;     // 3.5 μs
    stats.p999 = 4500.0;    // 4.5 μs
    
    std::string formatted = ResultFormatter::formatStats(stats, "Test Formatter");
    
    // Check that the output contains expected elements
    assert(formatted.find("Test Formatter") != std::string::npos);
    assert(formatted.find("1000") != std::string::npos);
    assert(formatted.find("μs") != std::string::npos);
    assert(formatted.find("ns") != std::string::npos);
    
    std::cout << "ResultFormatter test passed." << std::endl;
    std::cout << formatted << std::endl;
}

int main() {
    try {
        testTimer();
        testLatencyMeasurement();
        testBenchmarkHarness();
        testBenchmarkWithSetup();
        testResultFormatter();
        
        std::cout << "\nAll benchmark framework tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Test failed with unknown exception" << std::endl;
        return 1;
    }
}