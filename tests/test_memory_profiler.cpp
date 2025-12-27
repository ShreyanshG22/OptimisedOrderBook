#include "memory_profiler.h"
#include <cassert>
#include <iostream>
#include <vector>
#include <memory>

using namespace OrderBook::Benchmark;

void testMemoryProfiler() {
    std::cout << "Testing MemoryProfiler..." << std::endl;
    
    MemoryProfiler& profiler = MemoryProfiler::getInstance();
    profiler.reset();
    profiler.setEnabled(true);
    
    // Test initial state
    MemoryStats initialStats = profiler.getStats();
    assert(initialStats.totalAllocated == 0);
    assert(initialStats.currentUsage == 0);
    assert(initialStats.activeAllocations == 0);
    
    // Simulate some allocations
    void* ptr1 = malloc(1024);
    profiler.recordAllocation(ptr1, 1024, "test1");
    
    void* ptr2 = malloc(2048);
    profiler.recordAllocation(ptr2, 2048, "test2");
    
    MemoryStats afterAlloc = profiler.getStats();
    assert(afterAlloc.totalAllocated == 3072);
    assert(afterAlloc.currentUsage == 3072);
    assert(afterAlloc.activeAllocations == 2);
    assert(afterAlloc.peakUsage == 3072);
    
    // Test deallocation
    size_t deallocSize = profiler.recordDeallocation(ptr1);
    assert(deallocSize == 1024);
    
    MemoryStats afterDealloc = profiler.getStats();
    assert(afterDealloc.totalAllocated == 3072);
    assert(afterDealloc.totalDeallocated == 1024);
    assert(afterDealloc.currentUsage == 2048);
    assert(afterDealloc.activeAllocations == 1);
    assert(afterDealloc.peakUsage == 3072);  // Peak should remain
    
    // Clean up
    profiler.recordDeallocation(ptr2);
    free(ptr1);
    free(ptr2);
    
    std::cout << "MemoryProfiler test passed." << std::endl;
}

void testScopedMemoryTracker() {
    std::cout << "Testing ScopedMemoryTracker..." << std::endl;
    
    MemoryProfiler& profiler = MemoryProfiler::getInstance();
    profiler.reset();
    profiler.setEnabled(true);
    
    {
        ScopedMemoryTracker tracker("scoped_test");
        
        // Simulate allocation within scope
        void* ptr = malloc(512);
        profiler.recordAllocation(ptr, 512, "scoped");
        
        int64_t delta = tracker.getMemoryDelta();
        assert(delta == 512);
        
        profiler.recordDeallocation(ptr);
        free(ptr);
    }
    
    std::cout << "ScopedMemoryTracker test passed." << std::endl;
}

void testMemoryReporter() {
    std::cout << "Testing MemoryReporter..." << std::endl;
    
    MemoryStats testStats;
    testStats.totalAllocated = 1024 * 1024;  // 1 MB
    testStats.totalDeallocated = 512 * 1024; // 512 KB
    testStats.currentUsage = 512 * 1024;     // 512 KB
    testStats.peakUsage = 1024 * 1024;       // 1 MB
    testStats.allocationCount = 100;
    testStats.deallocationCount = 50;
    testStats.activeAllocations = 50;
    
    std::string report = MemoryReporter::generateReport(testStats, "Test Report");
    
    // Check that report contains expected information
    assert(report.find("Test Report") != std::string::npos);
    assert(report.find("1.00 MB") != std::string::npos);  // Total allocated
    assert(report.find("512.00 KB") != std::string::npos); // Current usage
    assert(report.find("100") != std::string::npos);       // Allocation count
    
    std::cout << "MemoryReporter test passed." << std::endl;
    std::cout << report << std::endl;
}

void testMemoryFormatting() {
    std::cout << "Testing memory formatting..." << std::endl;
    
    assert(MemoryReporter::formatMemorySize(512) == "512 B");
    assert(MemoryReporter::formatMemorySize(1024) == "1.00 KB");
    assert(MemoryReporter::formatMemorySize(1024 * 1024) == "1.00 MB");
    assert(MemoryReporter::formatMemorySize(1024 * 1024 * 1024) == "1.00 GB");
    
    std::cout << "Memory formatting test passed." << std::endl;
}

void testOrderBookMemoryTracker() {
    std::cout << "Testing OrderBookMemoryTracker..." << std::endl;
    
    // Test memory estimation
    size_t estimated = OrderBookMemoryTracker::estimateMemoryUsage(1000, 50);
    assert(estimated > 0);
    
    // Test efficiency validation
    bool efficient = OrderBookMemoryTracker::validateMemoryEfficiency(
        estimated, 1000, estimated / 1000 + 100);  // Allow some overhead
    assert(efficient);
    
    bool inefficient = OrderBookMemoryTracker::validateMemoryEfficiency(
        estimated, 1000, 100);  // Very low limit
    assert(!inefficient);
    
    std::cout << "OrderBookMemoryTracker test passed." << std::endl;
    std::cout << "Estimated memory for 1000 symbols with 50 levels each: " 
              << MemoryReporter::formatMemorySize(estimated) << std::endl;
}

void testEfficiencyAnalysis() {
    std::cout << "Testing efficiency analysis..." << std::endl;
    
    MemoryStats stats;
    stats.totalAllocated = 2048;
    stats.totalDeallocated = 1024;
    stats.currentUsage = 1024;
    stats.peakUsage = 2048;
    stats.allocationCount = 10;
    stats.deallocationCount = 5;
    stats.activeAllocations = 5;
    
    std::string analysis = MemoryReporter::generateEfficiencyAnalysis(stats);
    
    // Check for key metrics
    assert(analysis.find("50.00%") != std::string::npos);  // 5/10 * 100% efficiency
    assert(analysis.find("Potential Memory Leaks") != std::string::npos);
    
    std::cout << "Efficiency analysis test passed." << std::endl;
    std::cout << analysis << std::endl;
}

int main() {
    try {
        testMemoryProfiler();
        testScopedMemoryTracker();
        testMemoryReporter();
        testMemoryFormatting();
        testOrderBookMemoryTracker();
        testEfficiencyAnalysis();
        
        std::cout << "\nAll memory profiler tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Test failed with unknown exception" << std::endl;
        return 1;
    }
}