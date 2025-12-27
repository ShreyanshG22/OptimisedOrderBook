#pragma once

#include <cstddef>
#include <unordered_map>
#include <string>
#include <memory>
#include <mutex>
#include <chrono>

namespace OrderBook {
namespace Benchmark {

/**
 * Memory allocation tracking information
 */
struct AllocationInfo {
    size_t size;                    // Size of allocation in bytes
    std::chrono::steady_clock::time_point timestamp;  // When allocated
    std::string tag;                // Optional tag for categorization
    
    AllocationInfo() : size(0), tag("") {}
    AllocationInfo(size_t s, const std::string& t = "") 
        : size(s), timestamp(std::chrono::steady_clock::now()), tag(t) {}
};

/**
 * Memory usage statistics
 */
struct MemoryStats {
    size_t totalAllocated;          // Total bytes allocated
    size_t totalDeallocated;        // Total bytes deallocated
    size_t currentUsage;            // Current memory usage (allocated - deallocated)
    size_t peakUsage;               // Peak memory usage observed
    size_t allocationCount;         // Number of allocations
    size_t deallocationCount;       // Number of deallocations
    size_t activeAllocations;       // Current number of active allocations
    
    MemoryStats() : totalAllocated(0), totalDeallocated(0), currentUsage(0),
                    peakUsage(0), allocationCount(0), deallocationCount(0),
                    activeAllocations(0) {}
};

/**
 * Memory profiler for tracking allocations and usage patterns
 */
class MemoryProfiler {
public:
    /**
     * Get singleton instance
     * @return Reference to the global memory profiler
     */
    static MemoryProfiler& getInstance();

    /**
     * Record an allocation
     * @param ptr Pointer to allocated memory
     * @param size Size of allocation in bytes
     * @param tag Optional tag for categorization
     */
    void recordAllocation(void* ptr, size_t size, const std::string& tag = "");

    /**
     * Record a deallocation
     * @param ptr Pointer to deallocated memory
     * @return Size of the deallocated block, or 0 if not found
     */
    size_t recordDeallocation(void* ptr);

    /**
     * Get current memory statistics
     * @return Current memory usage statistics
     */
    MemoryStats getStats() const;

    /**
     * Get memory statistics for a specific tag
     * @param tag Tag to filter by
     * @return Memory statistics for the specified tag
     */
    MemoryStats getStatsForTag(const std::string& tag) const;

    /**
     * Reset all tracking data
     */
    void reset();

    /**
     * Enable or disable memory tracking
     * @param enabled Whether to track memory allocations
     */
    void setEnabled(bool enabled);

    /**
     * Check if memory tracking is enabled
     * @return true if tracking is enabled
     */
    bool isEnabled() const;

    /**
     * Get detailed allocation information
     * @return Map of active allocations with their info
     */
    std::unordered_map<void*, AllocationInfo> getActiveAllocations() const;

private:
    MemoryProfiler() = default;
    ~MemoryProfiler() = default;
    
    // Non-copyable and non-movable
    MemoryProfiler(const MemoryProfiler&) = delete;
    MemoryProfiler& operator=(const MemoryProfiler&) = delete;

    mutable std::mutex mutex_;
    std::unordered_map<void*, AllocationInfo> allocations_;
    MemoryStats stats_;
    bool enabled_ = false;
};

/**
 * RAII memory usage tracker for scoped measurements
 */
class ScopedMemoryTracker {
public:
    /**
     * Constructor - records initial memory state
     * @param tag Tag for this measurement scope
     */
    explicit ScopedMemoryTracker(const std::string& tag);

    /**
     * Destructor - calculates memory usage delta
     */
    ~ScopedMemoryTracker();

    /**
     * Get memory usage delta since construction
     * @return Memory usage change in bytes (can be negative)
     */
    int64_t getMemoryDelta() const;

    /**
     * Get the tag for this tracker
     * @return Tag string
     */
    const std::string& getTag() const { return tag_; }

private:
    std::string tag_;
    MemoryStats initialStats_;
    MemoryProfiler& profiler_;
};

/**
 * Memory usage reporter for generating reports
 */
class MemoryReporter {
public:
    /**
     * Generate a formatted memory usage report
     * @param stats Memory statistics to report
     * @param title Title for the report
     * @return Formatted report string
     */
    static std::string generateReport(const MemoryStats& stats, 
                                     const std::string& title = "Memory Usage Report");

    /**
     * Generate a detailed allocation report
     * @param allocations Map of active allocations
     * @param title Title for the report
     * @return Formatted allocation report
     */
    static std::string generateAllocationReport(
        const std::unordered_map<void*, AllocationInfo>& allocations,
        const std::string& title = "Active Allocations Report");

    /**
     * Format memory size with appropriate units
     * @param bytes Size in bytes
     * @return Formatted size string with units
     */
    static std::string formatMemorySize(size_t bytes);

    /**
     * Generate memory efficiency analysis
     * @param stats Memory statistics to analyze
     * @return Analysis report string
     */
    static std::string generateEfficiencyAnalysis(const MemoryStats& stats);
};

/**
 * Order book specific memory tracker
 */
class OrderBookMemoryTracker {
public:
    /**
     * Track memory usage for order book operations
     * @param symbolCount Number of symbols being tracked
     * @param avgPriceLevelsPerSide Average price levels per side
     * @return Memory usage statistics
     */
    static MemoryStats trackOrderBookUsage(size_t symbolCount, 
                                          size_t avgPriceLevelsPerSide);

    /**
     * Estimate memory usage for given parameters
     * @param symbolCount Number of symbols
     * @param avgPriceLevelsPerSide Average price levels per side
     * @return Estimated memory usage in bytes
     */
    static size_t estimateMemoryUsage(size_t symbolCount, 
                                     size_t avgPriceLevelsPerSide);

    /**
     * Validate memory efficiency against requirements
     * @param actualUsage Actual memory usage
     * @param symbolCount Number of symbols
     * @param maxMemoryPerSymbol Maximum allowed memory per symbol
     * @return true if within efficiency requirements
     */
    static bool validateMemoryEfficiency(size_t actualUsage, 
                                        size_t symbolCount,
                                        size_t maxMemoryPerSymbol);
};

} // namespace Benchmark
} // namespace OrderBook