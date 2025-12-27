#pragma once

#include "constants.h"
#include <vector>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace OrderBook {

/**
 * High-performance memory pool allocator with chunk-based allocation
 * and free-list management for efficient memory reuse.
 */
class MemoryPool {
public:
    /**
     * Constructor with configurable chunk size and alignment
     * @param chunkSize Size of each memory chunk in bytes
     * @param alignment Memory alignment requirement (must be power of 2)
     */
    explicit MemoryPool(size_t chunkSize = MEMORY_POOL_CHUNK_SIZE, 
                       size_t alignment = MEMORY_POOL_ALIGNMENT);
    
    /**
     * Destructor - releases all allocated chunks
     */
    ~MemoryPool();
    
    // Non-copyable and non-movable for safety
    MemoryPool(const MemoryPool&) = delete;
    MemoryPool& operator=(const MemoryPool&) = delete;
    MemoryPool(MemoryPool&&) = delete;
    MemoryPool& operator=(MemoryPool&&) = delete;
    
    /**
     * Allocate memory from the pool
     * @param size Number of bytes to allocate
     * @return Pointer to allocated memory, or nullptr if allocation fails
     */
    void* allocate(size_t size);
    
    /**
     * Return memory to the pool for reuse
     * @param ptr Pointer to memory previously allocated from this pool
     */
    void deallocate(void* ptr);
    
    /**
     * Reset the pool, making all memory available for reuse
     * This invalidates all previously allocated pointers
     */
    void reset();

private:
    // Forward declaration for implementation details
    struct FreeBlock;
    struct MemoryChunk;
    
    // Configuration
    const size_t chunkSize_;
    const size_t alignment_;
    
    // Memory management
    std::vector<std::unique_ptr<MemoryChunk>> chunks_;
    FreeBlock* freeList_;
    size_t currentChunkIndex_;
    size_t currentOffset_;
    
    // Statistics
    size_t totalAllocated_;
    size_t totalRequested_;
    
    // Internal methods
    void* allocateFromNewChunk(size_t size);
    void* allocateFromFreeList(size_t size);
    bool createNewChunk();
    size_t alignSize(size_t size) const;
    bool isAligned(void* ptr) const;
    
    friend class MemoryPoolTest; // For unit testing access
};

} // namespace OrderBook