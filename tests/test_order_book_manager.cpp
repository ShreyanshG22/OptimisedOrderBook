#include "order_book_manager.h"
#include <cassert>
#include <iostream>
#include <thread>
#include <vector>
#include <chrono>

using namespace OrderBook;

// Test helper functions
void assertEqual(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "ASSERTION FAILED: " << message << std::endl;
        std::abort();
    }
}

void assertEqual(bool actual, bool expected, const std::string& message) {
    if (actual != expected) {
        std::cerr << "ASSERTION FAILED: " << message 
                  << " (expected: " << (expected ? "true" : "false") 
                  << ", actual: " << (actual ? "true" : "false") << ")" << std::endl;
        std::abort();
    }
}

void assertEqual(Price actual, Price expected, const std::string& message) {
    if (actual != expected) {
        std::cerr << "ASSERTION FAILED: " << message 
                  << " (expected: " << expected << ", actual: " << actual << ")" << std::endl;
        std::abort();
    }
}

void assertEqual(size_t actual, size_t expected, const std::string& message) {
    if (actual != expected) {
        std::cerr << "ASSERTION FAILED: " << message 
                  << " (expected: " << expected << ", actual: " << actual << ")" << std::endl;
        std::abort();
    }
}

// Test snapshot processing for multiple symbols
void testSnapshotProcessing() {
    std::cout << "Testing snapshot processing for multiple symbols..." << std::endl;
    
    OrderBookManager manager;
    
    // Test data for BTCUSDT
    std::vector<PriceLevel> btcBids = {
        {doubleToPrice(50000.0), doubleToQuantity(1.5)},
        {doubleToPrice(49999.0), doubleToQuantity(2.0)},
        {doubleToPrice(49998.0), doubleToQuantity(0.5)}
    };
    std::vector<PriceLevel> btcAsks = {
        {doubleToPrice(50001.0), doubleToQuantity(1.0)},
        {doubleToPrice(50002.0), doubleToQuantity(1.5)},
        {doubleToPrice(50003.0), doubleToQuantity(2.0)}
    };
    
    // Test data for ETHUSDT
    std::vector<PriceLevel> ethBids = {
        {doubleToPrice(3000.0), doubleToQuantity(5.0)},
        {doubleToPrice(2999.0), doubleToQuantity(3.0)}
    };
    std::vector<PriceLevel> ethAsks = {
        {doubleToPrice(3001.0), doubleToQuantity(4.0)},
        {doubleToPrice(3002.0), doubleToQuantity(2.0)}
    };
    
    // Process snapshots
    assertEqual(manager.processSnapshot("BTCUSDT", btcBids, btcAsks), true, 
               "BTC snapshot processing should succeed");
    assertEqual(manager.processSnapshot("ETHUSDT", ethBids, ethAsks), true, 
               "ETH snapshot processing should succeed");
    
    // Verify symbol count
    assertEqual(manager.getSymbolCount(), 2u, "Should have 2 symbols");
    assertEqual(manager.hasSymbol("BTCUSDT"), true, "Should have BTCUSDT");
    assertEqual(manager.hasSymbol("ETHUSDT"), true, "Should have ETHUSDT");
    
    // Verify best prices
    assertEqual(manager.getBestBid("BTCUSDT"), doubleToPrice(50000.0), "BTC best bid");
    assertEqual(manager.getBestAsk("BTCUSDT"), doubleToPrice(50001.0), "BTC best ask");
    assertEqual(manager.getBestBid("ETHUSDT"), doubleToPrice(3000.0), "ETH best bid");
    assertEqual(manager.getBestAsk("ETHUSDT"), doubleToPrice(3001.0), "ETH best ask");
    
    std::cout << "Snapshot processing test passed!" << std::endl;
}

// Test update routing to correct order books
void testUpdateRouting() {
    std::cout << "Testing update routing to correct order books..." << std::endl;
    
    OrderBookManager manager;
    
    // Initialize with snapshots
    std::vector<PriceLevel> btcBids = {{doubleToPrice(50000.0), doubleToQuantity(1.0)}};
    std::vector<PriceLevel> btcAsks = {{doubleToPrice(50001.0), doubleToQuantity(1.0)}};
    std::vector<PriceLevel> ethBids = {{doubleToPrice(3000.0), doubleToQuantity(1.0)}};
    std::vector<PriceLevel> ethAsks = {{doubleToPrice(3001.0), doubleToQuantity(1.0)}};
    
    manager.processSnapshot("BTCUSDT", btcBids, btcAsks);
    manager.processSnapshot("ETHUSDT", ethBids, ethAsks);
    
    // Update BTC prices
    std::vector<PriceLevel> btcBidUpdates = {{doubleToPrice(50100.0), doubleToQuantity(2.0)}};
    std::vector<PriceLevel> btcAskUpdates = {{doubleToPrice(50101.0), doubleToQuantity(1.5)}};
    
    assertEqual(manager.processUpdate("BTCUSDT", btcBidUpdates, btcAskUpdates), true,
               "BTC update should succeed");
    
    // Verify BTC prices changed
    assertEqual(manager.getBestBid("BTCUSDT"), doubleToPrice(50100.0), "BTC bid should be updated");
    assertEqual(manager.getBestAsk("BTCUSDT"), doubleToPrice(50001.0), "BTC ask should remain original");
    
    // Verify ETH prices unchanged
    assertEqual(manager.getBestBid("ETHUSDT"), doubleToPrice(3000.0), "ETH bid should be unchanged");
    assertEqual(manager.getBestAsk("ETHUSDT"), doubleToPrice(3001.0), "ETH ask should be unchanged");
    
    // Update ETH prices
    std::vector<PriceLevel> ethBidUpdates = {{doubleToPrice(3100.0), doubleToQuantity(3.0)}};
    std::vector<PriceLevel> ethAskUpdates = {};
    
    assertEqual(manager.processUpdate("ETHUSDT", ethBidUpdates, ethAskUpdates), true,
               "ETH update should succeed");
    
    // Verify ETH bid changed, BTC unchanged
    assertEqual(manager.getBestBid("ETHUSDT"), doubleToPrice(3100.0), "ETH bid should be updated");
    assertEqual(manager.getBestBid("BTCUSDT"), doubleToPrice(50100.0), "BTC bid should remain updated");
    
    std::cout << "Update routing test passed!" << std::endl;
}

// Test concurrent access patterns
void testConcurrentAccess() {
    std::cout << "Testing concurrent access patterns..." << std::endl;
    
    OrderBookManager manager;
    
    // Initialize some symbols
    std::vector<PriceLevel> bids = {{doubleToPrice(100.0), doubleToQuantity(1.0)}};
    std::vector<PriceLevel> asks = {{doubleToPrice(101.0), doubleToQuantity(1.0)}};
    
    for (int i = 0; i < 10; ++i) {
        std::string symbol = "SYM" + std::to_string(i);
        manager.processSnapshot(symbol, bids, asks);
    }
    
    const int numThreads = 4;
    const int operationsPerThread = 100;
    std::vector<std::thread> threads;
    
    // Launch reader threads
    for (int t = 0; t < numThreads; ++t) {
        threads.emplace_back([&manager, operationsPerThread]() {
            for (int i = 0; i < operationsPerThread; ++i) {
                std::string symbol = "SYM" + std::to_string(i % 10);
                
                // Read operations
                Price bid = manager.getBestBid(symbol);
                Price ask = manager.getBestAsk(symbol);
                bool hasSymbol = manager.hasSymbol(symbol);
                size_t count = manager.getSymbolCount();
                
                // Verify basic consistency
                if (hasSymbol) {
                    assert(bid != INVALID_PRICE || ask != INVALID_PRICE);
                }
                assert(count >= 10);
            }
        });
    }
    
    // Launch writer threads
    for (int t = 0; t < numThreads; ++t) {
        threads.emplace_back([&manager, operationsPerThread, t]() {
            for (int i = 0; i < operationsPerThread; ++i) {
                std::string symbol = "SYM" + std::to_string(i % 10);
                
                // Update operations
                std::vector<PriceLevel> updates = {
                    {doubleToPrice(100.0 + t + i * 0.01), doubleToQuantity(1.0 + i * 0.1)}
                };
                
                manager.processUpdate(symbol, updates, {});
                
                // Occasionally add new symbols
                if (i % 20 == 0) {
                    std::string newSymbol = "NEW" + std::to_string(t) + "_" + std::to_string(i);
                    manager.processSnapshot(newSymbol, updates, updates);
                }
            }
        });
    }
    
    // Wait for all threads to complete
    for (auto& thread : threads) {
        thread.join();
    }
    
    // Verify final state
    assertEqual(manager.getSymbolCount() >= 10, true, "Should have at least 10 symbols");
    
    std::cout << "Concurrent access test passed!" << std::endl;
}

// Test invalid symbol handling
void testInvalidSymbolHandling() {
    std::cout << "Testing invalid symbol handling..." << std::endl;
    
    OrderBookManager manager;
    
    // Test invalid symbols
    std::vector<PriceLevel> levels = {{doubleToPrice(100.0), doubleToQuantity(1.0)}};
    
    assertEqual(manager.processSnapshot("", levels, levels), false, "Empty symbol should fail");
    assertEqual(manager.processSnapshot("VERY_LONG_SYMBOL_NAME_THAT_EXCEEDS_LIMIT", levels, levels), false, 
               "Too long symbol should fail");
    assertEqual(manager.processSnapshot("INVALID@SYMBOL", levels, levels), false, 
               "Invalid characters should fail");
    
    // Test access to non-existent symbols
    assertEqual(manager.getBestBid("NONEXISTENT"), INVALID_PRICE, "Non-existent symbol should return invalid price");
    assertEqual(manager.getBestAsk("NONEXISTENT"), INVALID_PRICE, "Non-existent symbol should return invalid price");
    assertEqual(manager.hasSymbol("NONEXISTENT"), false, "Non-existent symbol should not exist");
    
    std::cout << "Invalid symbol handling test passed!" << std::endl;
}

// Test memory management and cleanup
void testMemoryManagement() {
    std::cout << "Testing memory management and cleanup..." << std::endl;
    
    OrderBookManager manager;
    
    // Create many symbols
    std::vector<PriceLevel> levels = {{doubleToPrice(100.0), doubleToQuantity(1.0)}};
    
    for (int i = 0; i < 100; ++i) {
        std::string symbol = "TEST" + std::to_string(i);
        assertEqual(manager.processSnapshot(symbol, levels, levels), true, 
                   "Symbol creation should succeed");
    }
    
    assertEqual(manager.getSymbolCount(), 100u, "Should have 100 symbols");
    
    // Remove some symbols
    for (int i = 0; i < 50; ++i) {
        std::string symbol = "TEST" + std::to_string(i);
        assertEqual(manager.removeSymbol(symbol), true, "Symbol removal should succeed");
    }
    
    assertEqual(manager.getSymbolCount(), 50u, "Should have 50 symbols after removal");
    
    // Clear all
    manager.clear();
    assertEqual(manager.getSymbolCount(), 0u, "Should have 0 symbols after clear");
    
    std::cout << "Memory management test passed!" << std::endl;
}

int runOrderBookManagerTests() {
    std::cout << "Running OrderBookManager integration tests..." << std::endl;
    
    try {
        testSnapshotProcessing();
        testUpdateRouting();
        testConcurrentAccess();
        testInvalidSymbolHandling();
        testMemoryManagement();
        
        std::cout << "All OrderBookManager integration tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    }
}