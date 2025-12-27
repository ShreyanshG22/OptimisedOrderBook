#include "memory_pool.h"
#include <cassert>
#include <iostream>
#include <vector>
#include <cstring>

using namespace OrderBook;

void testBasicAllocation() {
    MemoryPool pool(1024, 8); // 1KB chunks, 8-byte alignment
    
    // Test basic allocation
    void* ptr1 = pool.allocate(64);
    assert(ptr1 != nullptr);
    
    void* ptr2 = pool.allocate(128);
    assert(ptr2 != nullptr);
    assert(ptr2 != ptr1);
    
    // Test zero allocation
    void* ptr3 = pool.allocate(0);
    assert(ptr3 == nullptr);
    
    std::cout << "Basic allocation tests passed" << std::endl;
}

void testAllocationDeallocation() {
    MemoryPool pool(1024, 16); // 1KB chunks, 16-byte alignment
    
    // Allocate several blocks
    std::vector<void*> ptrs;
    for (int i = 0; i < 10; ++i) {
        void* ptr = pool.allocate(32);
        assert(ptr != nullptr);
        ptrs.push_back(ptr);
    }
    
    // Deallocate some blocks
    for (int i = 0; i < 5; ++i) {
        pool.deallocate(ptrs[i]);
    }
    
    // Allocate again - should reuse deallocated memory
    void* newPtr = pool.allocate(32);
    assert(newPtr != nullptr);
    
    // Test deallocating nullptr (should not crash)
    pool.deallocate(nullptr);
    
    std::cout << "Allocation/deallocation cycle tests passed" << std::endl;
}

void testMemoryAlignment() {
    MemoryPool pool(1024, 64); // 1KB chunks, 64-byte alignment
    
    // Test that allocated memory is properly aligned
    for (int i = 0; i < 10; ++i) {
        void* ptr = pool.allocate(32);
        assert(ptr != nullptr);
        
        // Check alignment
        uintptr_t addr = reinterpret_cast<uintptr_t>(ptr);
        assert((addr & (64 - 1)) == 0); // Should be 64-byte aligned
    }
    
    std::cout << "Memory alignment tests passed" << std::endl;
}

void testMemoryReuse() {
    MemoryPool pool(512, 8); // Small chunks to force reuse
    
    // Fill up memory with allocations
    std::vector<void*> ptrs;
    for (int i = 0; i < 20; ++i) {
        void* ptr = pool.allocate(16);
        if (ptr) {
            ptrs.push_back(ptr);
            // Write some data to verify memory integrity
            memset(ptr, i & 0xFF, 16);
        }
    }
    
    // Deallocate all
    for (void* ptr : ptrs) {
        pool.deallocate(ptr);
    }
    
    // Allocate again - should reuse memory
    void* reusedPtr = pool.allocate(16);
    assert(reusedPtr != nullptr);
    
    // Verify we can write to reused memory
    memset(reusedPtr, 0xAA, 16);
    
    std::cout << "Memory reuse tests passed" << std::endl;
}

void testReset() {
    MemoryPool pool(1024, 8);
    
    // Allocate some memory
    std::vector<void*> ptrs;
    for (int i = 0; i < 10; ++i) {
        void* ptr = pool.allocate(64);
        assert(ptr != nullptr);
        ptrs.push_back(ptr);
        
        // Write data to verify memory is accessible
        memset(ptr, i, 64);
    }
    
    // Reset the pool
    pool.reset();
    
    // After reset, should be able to allocate fresh memory
    void* newPtr = pool.allocate(128);
    assert(newPtr != nullptr);
    
    // Write to new memory to verify it's usable
    memset(newPtr, 0xFF, 128);
    
    std::cout << "Reset functionality tests passed" << std::endl;
}

void testLargeAllocations() {
    MemoryPool pool(1024, 8); // 1KB chunks
    
    // Test allocation larger than chunk size
    void* largePtr = pool.allocate(2048); // 2KB allocation
    assert(largePtr != nullptr);
    
    // Verify we can write to large allocation
    memset(largePtr, 0x55, 2048);
    
    // Test multiple large allocations
    void* largePtr2 = pool.allocate(1500);
    assert(largePtr2 != nullptr);
    
    std::cout << "Large allocation tests passed" << std::endl;
}

void testEdgeCases() {
    MemoryPool pool(256, 16); // Small pool for edge case testing
    
    // Test deallocating pointer not from pool (should not crash)
    int localVar = 42;
    pool.deallocate(&localVar);
    
    // Test very small allocations
    void* tiny = pool.allocate(1);
    assert(tiny != nullptr);
    
    // Test allocation at alignment boundary
    void* aligned = pool.allocate(16);
    assert(aligned != nullptr);
    
    std::cout << "Edge case tests passed" << std::endl;
}

void runMemoryPoolTests() {
    std::cout << "Running memory pool tests..." << std::endl;
    
    try {
        testBasicAllocation();
        testAllocationDeallocation();
        testMemoryAlignment();
        testMemoryReuse();
        testReset();
        testLargeAllocations();
        testEdgeCases();
        
        std::cout << "All memory pool tests passed!" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Memory pool test failed with exception: " << e.what() << std::endl;
        throw;
    }
}