#include "memory_pool.h"
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <new>

namespace OrderBook {

// Internal structures for memory management
struct MemoryPool::FreeBlock {
    size_t size;
    FreeBlock* next;
};

struct MemoryPool::MemoryChunk {
    void* data;
    size_t size;
    
    MemoryChunk(size_t chunkSize) : size(chunkSize) {
        // Allocate aligned memory
        data = std::aligned_alloc(MEMORY_POOL_ALIGNMENT, chunkSize);
        if (!data) {
            throw std::bad_alloc();
        }
    }
    
    ~MemoryChunk() {
        if (data) {
            std::free(data);
        }
    }
};

MemoryPool::MemoryPool(size_t chunkSize, size_t alignment)
    : chunkSize_(chunkSize)
    , alignment_(alignment)
    , freeList_(nullptr)
    , currentChunkIndex_(0)
    , currentOffset_(0)
    , totalAllocated_(0)
    , totalRequested_(0) {
    
    // Validate alignment is power of 2
    if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
        throw std::invalid_argument("Alignment must be a power of 2");
    }
    
    // Reserve space for initial chunks
    chunks_.reserve(MEMORY_POOL_MAX_CHUNKS);
    
    // Create initial chunk
    if (!createNewChunk()) {
        throw std::bad_alloc();
    }
}

MemoryPool::~MemoryPool() {
    // Chunks are automatically cleaned up by unique_ptr destructors
}

void* MemoryPool::allocate(size_t size) {
    if (size == 0) {
        return nullptr;
    }
    
    // Align the requested size
    size_t alignedSize = alignSize(size);
    totalRequested_ += alignedSize;
    
    // Try to allocate from free list first
    void* ptr = allocateFromFreeList(alignedSize);
    if (ptr) {
        return ptr;
    }
    
    // Try to allocate from current chunk
    if (currentChunkIndex_ < chunks_.size()) {
        auto& currentChunk = chunks_[currentChunkIndex_];
        size_t remainingSpace = currentChunk->size - currentOffset_;
        
        if (remainingSpace >= alignedSize) {
            ptr = static_cast<char*>(currentChunk->data) + currentOffset_;
            currentOffset_ += alignedSize;
            totalAllocated_ += alignedSize;
            return ptr;
        }
    }
    
    // Need to allocate from a new chunk
    return allocateFromNewChunk(alignedSize);
}

void MemoryPool::deallocate(void* ptr) {
    if (!ptr) {
        return;
    }
    
    // Find which chunk this pointer belongs to
    bool found = false;
    size_t blockSize = 0;
    
    for (const auto& chunk : chunks_) {
        char* chunkStart = static_cast<char*>(chunk->data);
        char* chunkEnd = chunkStart + chunk->size;
        
        if (ptr >= chunkStart && ptr < chunkEnd) {
            found = true;
            // For simplicity, we'll estimate block size based on alignment
            // In a production system, you'd want to track actual allocation sizes
            blockSize = alignment_;
            break;
        }
    }
    
    if (!found) {
        // Pointer not from this pool - ignore silently for robustness
        return;
    }
    
    // Add to free list
    FreeBlock* block = static_cast<FreeBlock*>(ptr);
    block->size = blockSize;
    block->next = freeList_;
    freeList_ = block;
}

void MemoryPool::reset() {
    // Clear free list
    freeList_ = nullptr;
    
    // Reset current chunk tracking
    currentChunkIndex_ = 0;
    currentOffset_ = 0;
    
    // Keep first chunk, remove others
    if (chunks_.size() > 1) {
        chunks_.erase(chunks_.begin() + 1, chunks_.end());
    }
    
    // Reset statistics
    totalAllocated_ = 0;
    totalRequested_ = 0;
}

void* MemoryPool::allocateFromNewChunk(size_t size) {
    // Create new chunk if we haven't hit the limit
    if (chunks_.size() >= MEMORY_POOL_MAX_CHUNKS) {
        throw std::bad_alloc();
    }
    
    if (!createNewChunk()) {
        throw std::bad_alloc();
    }
    
    // Allocate from the new chunk
    currentChunkIndex_ = chunks_.size() - 1;
    currentOffset_ = size;
    totalAllocated_ += size;
    
    return chunks_[currentChunkIndex_]->data;
}

void* MemoryPool::allocateFromFreeList(size_t size) {
    FreeBlock** current = &freeList_;
    
    while (*current) {
        if ((*current)->size >= size) {
            FreeBlock* block = *current;
            *current = block->next;
            
            // If block is significantly larger, split it
            if (block->size >= size + sizeof(FreeBlock) + alignment_) {
                char* splitPtr = static_cast<char*>(static_cast<void*>(block)) + size;
                FreeBlock* remainingBlock = reinterpret_cast<FreeBlock*>(splitPtr);
                remainingBlock->size = block->size - size;
                remainingBlock->next = freeList_;
                freeList_ = remainingBlock;
            }
            
            return static_cast<void*>(block);
        }
        current = &((*current)->next);
    }
    
    return nullptr;
}

bool MemoryPool::createNewChunk() {
    try {
        auto chunk = std::make_unique<MemoryChunk>(chunkSize_);
        chunks_.push_back(std::move(chunk));
        return true;
    } catch (const std::bad_alloc&) {
        return false;
    }
}

size_t MemoryPool::alignSize(size_t size) const {
    return (size + alignment_ - 1) & ~(alignment_ - 1);
}

bool MemoryPool::isAligned(void* ptr) const {
    return (reinterpret_cast<uintptr_t>(ptr) & (alignment_ - 1)) == 0;
}

} // namespace OrderBook