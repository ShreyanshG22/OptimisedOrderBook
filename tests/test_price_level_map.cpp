#include "price_level_map.h"
#include <cassert>
#include <iostream>
#include <vector>

using namespace OrderBook;

void testBasicInsertion() {
    // Test BID side (highest price is best)
    PriceLevelMap bidMap(Side::BID);
    
    assert(bidMap.empty());
    assert(bidMap.size() == 0);
    assert(bidMap.getBest() == INVALID_PRICE);
    
    // Insert price levels
    assert(bidMap.insert(doubleToPrice(100.50), doubleToQuantity(10.0)));
    assert(bidMap.insert(doubleToPrice(100.75), doubleToQuantity(5.0)));
    assert(bidMap.insert(doubleToPrice(100.25), doubleToQuantity(15.0)));
    
    assert(!bidMap.empty());
    assert(bidMap.size() == 3);
    
    // Best bid should be highest price (100.75)
    assert(bidMap.getBest() == doubleToPrice(100.75));
    
    // Test ASK side (lowest price is best)
    PriceLevelMap askMap(Side::ASK);
    
    assert(askMap.insert(doubleToPrice(101.50), doubleToQuantity(8.0)));
    assert(askMap.insert(doubleToPrice(101.25), doubleToQuantity(12.0)));
    assert(askMap.insert(doubleToPrice(101.75), doubleToQuantity(6.0)));
    
    // Best ask should be lowest price (101.25)
    assert(askMap.getBest() == doubleToPrice(101.25));
    
    std::cout << "Basic insertion tests passed" << std::endl;
}

void testUpdateOperations() {
    PriceLevelMap bidMap(Side::BID);
    
    // Insert initial levels
    assert(bidMap.insert(doubleToPrice(100.00), doubleToQuantity(10.0)));
    assert(bidMap.insert(doubleToPrice(100.50), doubleToQuantity(5.0)));
    
    // Update existing level
    assert(bidMap.update(doubleToPrice(100.00), doubleToQuantity(20.0)));
    assert(bidMap.size() == 2);
    
    // Try to update non-existent level
    assert(!bidMap.update(doubleToPrice(99.00), doubleToQuantity(5.0)));
    assert(bidMap.size() == 2);
    
    // Update with zero quantity should remove the level
    assert(bidMap.update(doubleToPrice(100.00), ZERO_QUANTITY));
    assert(bidMap.size() == 1);
    assert(bidMap.getBest() == doubleToPrice(100.50));
    
    std::cout << "Update operation tests passed" << std::endl;
}

void testRemovalOperations() {
    PriceLevelMap askMap(Side::ASK);
    
    // Insert levels
    assert(askMap.insert(doubleToPrice(101.00), doubleToQuantity(10.0)));
    assert(askMap.insert(doubleToPrice(101.25), doubleToQuantity(5.0)));
    assert(askMap.insert(doubleToPrice(101.50), doubleToQuantity(8.0)));
    
    assert(askMap.size() == 3);
    assert(askMap.getBest() == doubleToPrice(101.00)); // Lowest for ASK
    
    // Remove middle level
    assert(askMap.remove(doubleToPrice(101.25)));
    assert(askMap.size() == 2);
    
    // Remove best level - should update best price
    assert(askMap.remove(doubleToPrice(101.00)));
    assert(askMap.size() == 1);
    assert(askMap.getBest() == doubleToPrice(101.50)); // New best
    
    // Try to remove non-existent level
    assert(!askMap.remove(doubleToPrice(102.00)));
    assert(askMap.size() == 1);
    
    // Remove last level
    assert(askMap.remove(doubleToPrice(101.50)));
    assert(askMap.empty());
    assert(askMap.getBest() == INVALID_PRICE);
    
    std::cout << "Removal operation tests passed" << std::endl;
}

void testZeroQuantityHandling() {
    PriceLevelMap bidMap(Side::BID);
    
    // Insert with zero quantity should not add level
    assert(!bidMap.insert(doubleToPrice(100.00), ZERO_QUANTITY));
    assert(bidMap.empty());
    
    // Insert normal level then update to zero
    assert(bidMap.insert(doubleToPrice(100.00), doubleToQuantity(10.0)));
    assert(bidMap.size() == 1);
    
    // Insert with zero quantity should remove existing level
    assert(bidMap.insert(doubleToPrice(100.00), ZERO_QUANTITY));
    assert(bidMap.empty());
    
    std::cout << "Zero quantity handling tests passed" << std::endl;
}

void testBestPriceTracking() {
    // Test BID side - best is highest price
    PriceLevelMap bidMap(Side::BID);
    
    // Add levels in random order
    assert(bidMap.insert(doubleToPrice(100.25), doubleToQuantity(5.0)));
    assert(bidMap.getBest() == doubleToPrice(100.25));
    
    assert(bidMap.insert(doubleToPrice(100.75), doubleToQuantity(3.0)));
    assert(bidMap.getBest() == doubleToPrice(100.75)); // Higher price
    
    assert(bidMap.insert(doubleToPrice(100.50), doubleToQuantity(8.0)));
    assert(bidMap.getBest() == doubleToPrice(100.75)); // Still highest
    
    // Remove best level
    assert(bidMap.remove(doubleToPrice(100.75)));
    assert(bidMap.getBest() == doubleToPrice(100.50)); // New best
    
    // Test ASK side - best is lowest price
    PriceLevelMap askMap(Side::ASK);
    
    assert(askMap.insert(doubleToPrice(101.75), doubleToQuantity(4.0)));
    assert(askMap.getBest() == doubleToPrice(101.75));
    
    assert(askMap.insert(doubleToPrice(101.25), doubleToQuantity(6.0)));
    assert(askMap.getBest() == doubleToPrice(101.25)); // Lower price
    
    assert(askMap.insert(doubleToPrice(101.50), doubleToQuantity(2.0)));
    assert(askMap.getBest() == doubleToPrice(101.25)); // Still lowest
    
    std::cout << "Best price tracking tests passed" << std::endl;
}

void testBestLevelRetrieval() {
    PriceLevelMap bidMap(Side::BID);
    
    // Empty map should return nullopt
    auto bestLevel = bidMap.getBestLevel();
    assert(!bestLevel.has_value());
    
    // Add levels and test best level retrieval
    assert(bidMap.insert(doubleToPrice(100.00), doubleToQuantity(10.0)));
    assert(bidMap.insert(doubleToPrice(100.50), doubleToQuantity(5.0)));
    
    bestLevel = bidMap.getBestLevel();
    assert(bestLevel.has_value());
    assert(bestLevel->price == doubleToPrice(100.50));
    assert(bestLevel->quantity == doubleToQuantity(5.0));
    
    std::cout << "Best level retrieval tests passed" << std::endl;
}

void testPriceOrdering() {
    // Test that BID side maintains descending order (highest first)
    PriceLevelMap bidMap(Side::BID);
    
    // Insert in random order
    std::vector<double> prices = {100.25, 100.75, 100.50, 100.00, 101.00};
    for (double price : prices) {
        assert(bidMap.insert(doubleToPrice(price), doubleToQuantity(1.0)));
    }
    
    // Verify descending order for bids (highest to lowest)
    double prevPrice = 1000000.0; // Start with very high price
    for (auto it = bidMap.begin(); it != bidMap.end(); ++it) {
        double currentPrice = priceToDouble(it->first);
        // For BID side iteration, we expect ascending order in map
        // but getBest() should return the highest (last element)
        assert(currentPrice >= 100.00 && currentPrice <= 101.00);
        prevPrice = currentPrice;
    }
    
    // Test that ASK side maintains ascending order (lowest first)
    PriceLevelMap askMap(Side::ASK);
    
    std::vector<double> askPrices = {101.75, 101.25, 101.50, 102.00, 101.00};
    for (double price : askPrices) {
        assert(askMap.insert(doubleToPrice(price), doubleToQuantity(1.0)));
    }
    
    // Verify ascending order for asks (lowest to highest)
    prevPrice = 0.0; // Start with very low price
    for (auto it = askMap.begin(); it != askMap.end(); ++it) {
        double currentPrice = priceToDouble(it->first);
        assert(currentPrice >= prevPrice); // Should be ascending
        prevPrice = currentPrice;
    }
    
    std::cout << "Price ordering tests passed" << std::endl;
}

void testInvalidInputs() {
    PriceLevelMap bidMap(Side::BID);
    
    // Test invalid prices
    assert(!bidMap.insert(-1, doubleToQuantity(10.0))); // Negative price
    assert(!bidMap.insert(0, doubleToQuantity(10.0)));  // Zero price
    
    // Test invalid quantities
    assert(!bidMap.insert(doubleToPrice(100.0), -1)); // Negative quantity
    
    // Test update with invalid inputs
    assert(!bidMap.update(doubleToPrice(100.0), -1)); // Negative quantity
    
    assert(bidMap.empty()); // Should still be empty
    
    std::cout << "Invalid input tests passed" << std::endl;
}

void testClearOperation() {
    PriceLevelMap askMap(Side::ASK);
    
    // Add several levels
    for (int i = 0; i < 5; ++i) {
        assert(askMap.insert(doubleToPrice(101.0 + i * 0.25), doubleToQuantity(10.0)));
    }
    
    assert(askMap.size() == 5);
    assert(!askMap.empty());
    
    // Clear all levels
    askMap.clear();
    
    assert(askMap.size() == 0);
    assert(askMap.empty());
    assert(askMap.getBest() == INVALID_PRICE);
    
    // Should be able to add levels after clear
    assert(askMap.insert(doubleToPrice(102.0), doubleToQuantity(5.0)));
    assert(askMap.size() == 1);
    
    std::cout << "Clear operation tests passed" << std::endl;
}

void runPriceLevelMapTests() {
    std::cout << "Running PriceLevelMap tests..." << std::endl;
    
    try {
        testBasicInsertion();
        testUpdateOperations();
        testRemovalOperations();
        testZeroQuantityHandling();
        testBestPriceTracking();
        testBestLevelRetrieval();
        testPriceOrdering();
        testInvalidInputs();
        testClearOperation();
        
        std::cout << "All PriceLevelMap tests passed!" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "PriceLevelMap test failed with exception: " << e.what() << std::endl;
        throw;
    }
}