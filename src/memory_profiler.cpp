#include "memory_profiler.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <algorithm>

namespace OrderBook {
namespace Benchmark {

// MemoryProfiler implementation
MemoryProfiler& MemoryProfiler::getInstance() {
    static MemoryProfiler instance;
    return instance;
}

void MemoryProfiler::recordAllocation(void* ptr, size_t size, const std::string& tag) {
    if (!enabled_ || ptr == nullptr) {
        return;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    
    allocations_[ptr] = AllocationInfo(size, tag);
    
    stats_.totalAllocated += size;
    stats_.currentUsage += size;
    stats_.allocationCount++;
    stats_.activeAllocations++;
    
    if (stats_.currentUsage > stats_.peakUsage) {
        stats_.peakUsage = stats_.currentUsage;
    }
}

size_t MemoryProfiler::recordDeallocation(void* ptr) {
    if (!enabled_ || ptr == nullptr) {
        return 0;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = allocations_.find(ptr);
    if (it == allocations_.end()) {
        return 0;  // Allocation not tracked
    }

    size_t size = it->second.size;
    allocations_.erase(it);
    
    stats_.totalDeallocated += size;
    stats_.currentUsage -= size;
    stats_.deallocationCount++;
    stats_.activeAllocations--;
    
    return size;
}

MemoryStats MemoryProfiler::getStats() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return stats_;
}

MemoryStats MemoryProfiler::getStatsForTag(const std::string& tag) const {
    std::lock_guard<std::mutex> lock(mutex_);
    
    MemoryStats tagStats;
    
    for (const auto& allocation : allocations_) {
        if (allocation.second.tag == tag) {
            tagStats.currentUsage += allocation.second.size;
            tagStats.activeAllocations++;
        }
    }
    
    return tagStats;
}

void MemoryProfiler::reset() {
    std::lock_guard<std::mutex> lock(mutex_);
    allocations_.clear();
    stats_ = MemoryStats();
}

void MemoryProfiler::setEnabled(bool enabled) {
    std::lock_guard<std::mutex> lock(mutex_);
    enabled_ = enabled;
}

bool MemoryProfiler::isEnabled() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return enabled_;
}

std::unordered_map<void*, AllocationInfo> MemoryProfiler::getActiveAllocations() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return allocations_;
}

// ScopedMemoryTracker implementation
ScopedMemoryTracker::ScopedMemoryTracker(const std::string& tag) 
    : tag_(tag), profiler_(MemoryProfiler::getInstance()) {
    initialStats_ = profiler_.getStats();
}

ScopedMemoryTracker::~ScopedMemoryTracker() {
    // Destructor - could log final delta if needed
}

int64_t ScopedMemoryTracker::getMemoryDelta() const {
    MemoryStats currentStats = profiler_.getStats();
    return static_cast<int64_t>(currentStats.currentUsage) - 
           static_cast<int64_t>(initialStats_.currentUsage);
}

// MemoryReporter implementation
std::string MemoryReporter::generateReport(const MemoryStats& stats, 
                                          const std::string& title) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    
    oss << title << "\n";
    oss << "==========================================\n";
    oss << "Total Allocated:     " << formatMemorySize(stats.totalAllocated) << "\n";
    oss << "Total Deallocated:   " << formatMemorySize(stats.totalDeallocated) << "\n";
    oss << "Current Usage:       " << formatMemorySize(stats.currentUsage) << "\n";
    oss << "Peak Usage:          " << formatMemorySize(stats.peakUsage) << "\n";
    oss << "Allocation Count:    " << stats.allocationCount << "\n";
    oss << "Deallocation Count:  " << stats.deallocationCount << "\n";
    oss << "Active Allocations:  " << stats.activeAllocations << "\n";
    
    if (stats.allocationCount > 0) {
        double avgAllocationSize = static_cast<double>(stats.totalAllocated) / stats.allocationCount;
        oss << "Avg Allocation Size: " << formatMemorySize(static_cast<size_t>(avgAllocationSize)) << "\n";
    }
    
    return oss.str();
}

std::string MemoryReporter::generateAllocationReport(
    const std::unordered_map<void*, AllocationInfo>& allocations,
    const std::string& title) {
    
    std::ostringstream oss;
    oss << title << "\n";
    oss << "==========================================\n";
    
    if (allocations.empty()) {
        oss << "No active allocations\n";
        return oss.str();
    }
    
    // Group by tag
    std::unordered_map<std::string, std::vector<std::pair<void*, AllocationInfo>>> taggedAllocations;
    
    for (const auto& allocation : allocations) {
        std::string tag = allocation.second.tag.empty() ? "untagged" : allocation.second.tag;
        taggedAllocations[tag].push_back(allocation);
    }
    
    for (const auto& tagGroup : taggedAllocations) {
        oss << "\nTag: " << tagGroup.first << "\n";
        oss << "Count: " << tagGroup.second.size() << "\n";
        
        size_t totalSize = 0;
        for (const auto& allocation : tagGroup.second) {
            totalSize += allocation.second.size;
        }
        oss << "Total Size: " << formatMemorySize(totalSize) << "\n";
        
        if (!tagGroup.second.empty()) {
            double avgSize = static_cast<double>(totalSize) / tagGroup.second.size();
            oss << "Avg Size: " << formatMemorySize(static_cast<size_t>(avgSize)) << "\n";
        }
    }
    
    return oss.str();
}

std::string MemoryReporter::formatMemorySize(size_t bytes) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    
    if (bytes < 1024) {
        oss << bytes << " B";
    } else if (bytes < 1024 * 1024) {
        oss << static_cast<double>(bytes) / 1024.0 << " KB";
    } else if (bytes < 1024 * 1024 * 1024) {
        oss << static_cast<double>(bytes) / (1024.0 * 1024.0) << " MB";
    } else {
        oss << static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0) << " GB";
    }
    
    return oss.str();
}

std::string MemoryReporter::generateEfficiencyAnalysis(const MemoryStats& stats) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    
    oss << "Memory Efficiency Analysis\n";
    oss << "==========================\n";
    
    if (stats.allocationCount == 0) {
        oss << "No allocations to analyze\n";
        return oss.str();
    }
    
    // Calculate efficiency metrics
    double allocationEfficiency = static_cast<double>(stats.deallocationCount) / stats.allocationCount * 100.0;
    double memoryUtilization = static_cast<double>(stats.currentUsage) / stats.peakUsage * 100.0;
    
    oss << "Allocation Efficiency: " << allocationEfficiency << "% (deallocations/allocations)\n";
    oss << "Memory Utilization:    " << memoryUtilization << "% (current/peak)\n";
    
    if (stats.activeAllocations > 0) {
        double avgActiveSize = static_cast<double>(stats.currentUsage) / stats.activeAllocations;
        oss << "Avg Active Alloc Size: " << formatMemorySize(static_cast<size_t>(avgActiveSize)) << "\n";
    }
    
    // Memory leak detection
    if (stats.currentUsage > 0 && stats.deallocationCount < stats.allocationCount) {
        size_t leakedAllocations = stats.allocationCount - stats.deallocationCount;
        oss << "\nPotential Memory Leaks:\n";
        oss << "Leaked Allocations: " << leakedAllocations << "\n";
        oss << "Leaked Memory:      " << formatMemorySize(stats.currentUsage) << "\n";
    }
    
    return oss.str();
}

// OrderBookMemoryTracker implementation
MemoryStats OrderBookMemoryTracker::trackOrderBookUsage(size_t symbolCount, 
                                                       size_t avgPriceLevelsPerSide) {
    MemoryStats stats;
    
    // Estimate memory usage based on data structures
    size_t estimatedUsage = estimateMemoryUsage(symbolCount, avgPriceLevelsPerSide);
    
    stats.currentUsage = estimatedUsage;
    stats.peakUsage = estimatedUsage;
    stats.totalAllocated = estimatedUsage;
    
    return stats;
}

size_t OrderBookMemoryTracker::estimateMemoryUsage(size_t symbolCount, 
                                                  size_t avgPriceLevelsPerSide) {
    // Estimate based on typical data structure sizes
    const size_t PRICE_POINT_BOOK_OVERHEAD = 64;  // Base object size
    const size_t PRICE_LEVEL_MAP_OVERHEAD = 48;   // Map overhead per side
    const size_t PRICE_LEVEL_SIZE = 24;            // Price + Quantity + map node overhead
    const size_t SYMBOL_MAP_OVERHEAD = 32;         // Unordered map overhead per symbol
    const size_t STRING_OVERHEAD = 32;             // Symbol string overhead
    
    size_t memoryPerSymbol = PRICE_POINT_BOOK_OVERHEAD +
                            (2 * PRICE_LEVEL_MAP_OVERHEAD) +  // Bid and ask sides
                            (2 * avgPriceLevelsPerSide * PRICE_LEVEL_SIZE) +  // Price levels
                            SYMBOL_MAP_OVERHEAD +
                            STRING_OVERHEAD;
    
    return symbolCount * memoryPerSymbol;
}

bool OrderBookMemoryTracker::validateMemoryEfficiency(size_t actualUsage, 
                                                     size_t symbolCount,
                                                     size_t maxMemoryPerSymbol) {
    if (symbolCount == 0) {
        return true;
    }
    
    size_t memoryPerSymbol = actualUsage / symbolCount;
    return memoryPerSymbol <= maxMemoryPerSymbol;
}

} // namespace Benchmark
} // namespace OrderBook