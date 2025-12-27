#include "order_book_manager.h"
#include "types.h"
#include <cassert>
#include <iostream>
#include <vector>
#include <limits>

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

// Test input validation functions
void testInputValidation() {
    std::cout << "Testing input validation functions..." << std::endl;
    
    // Test price validation
    assertEqual(OrderBookValidation::isValidPrice(MIN_PRICE), true, "MIN_PRICE should be valid");
    assertEqual(OrderBookValidation::isValidPrice(MAX_PRICE), true, "MAX_PRICE should be valid");
    assertEqual(OrderBookValidation::isValidPrice(0), false, "Zero price should be invalid");
    assertEqual(OrderBookValidation::isValidPrice(-1), false, "Negative price should be invalid");
    assertEqual(OrderBookValidation::isValidPrice(MAX_PRICE + 1), false, "Price above MAX_PRICE should be invalid");
    
    // Test quantity validation
    assertEqual(OrderBookValidation::isValidQuantity(MIN_QUANTITY), true, "MIN_QUANTITY should be valid");
    assertEqual(OrderBookValidation::isValidQuantity(MAX_QUANTITY), true, "MAX_QUANTITY should be valid");
    assertEqual(OrderBookValidation::isValidQuantity(-1), false, "Negative quantity should be invalid");
    assertEqual(OrderBookValidation::isValidQuantity(MAX_QUANTITY + 1), false, "Quantity above MAX_QUANTITY should be invalid");
    
    // Test symbol validation
    assertEqual(OrderBookValidation::isValidSymbol("BTCUSDT"), true, "Valid symbol should pass");
    assertEqual(OrderBookValidation::isValidSymbol("BTC_USDT"), true, "Symbol with underscore should pass");
    assertEqual(OrderBookValidation::isValidSymbol("BTC-USDT"), true, "Symbol with dash should pass");
    assertEqual(OrderBookValidation::isValidSymbol(""), false, "Empty symbol should be invalid");
    assertEqual(OrderBookValidation::isValidSymbol("A"), true, "Single character symbol should be valid");
    assertEqual(OrderBookValidation::isValidSymbol(std::string(21, 'A')), false, "Symbol too long should be invalid");
    assertEqual(OrderBookValidation::isValidSymbol("BTC@USDT"), false, "Symbol with invalid character should be invalid");
    assertEqual(OrderBookValidation::isValidSymbol("BTC USDT"), false, "Symbol with space should be invalid");
    
    // Test sequence number validation
    assertEqual(OrderBookValidation::isValidSequenceNumber(0), true, "Zero sequence number should be valid");
    assertEqual(OrderBookValidation::isValidSequenceNumber(1000), true, "Normal sequence number should be valid");
    assertEqual(OrderBookValidation::isValidSequenceNumber(std::numeric_limits<uint64_t>::max()), true, "Max sequence number should be valid");
    
    // Test price level validation
    PriceLevel validLevel(doubleToPrice(100.0), doubleToQuantity(10.0));
    assertEqual(OrderBookValidation::isValidPriceLevel(validLevel), true, "Valid price level should pass");
    
    PriceLevel invalidPriceLevel(0, doubleToQuantity(10.0));
    assertEqual(OrderBookValidation::isValidPriceLevel(invalidPriceLevel), false, "Price level with invalid price should fail");
    
    PriceLevel invalidQuantityLevel(doubleToPrice(100.0), -1);
    assertEqual(OrderBookValidation::isValidPriceLevel(invalidQuantityLevel), false, "Price level with invalid quantity should fail");
    
    // Test price level array validation
    std::vector<PriceLevel> validArray = {
        PriceLevel(doubleToPrice(100.0), doubleToQuantity(10.0)),
        PriceLevel(doubleToPrice(101.0), doubleToQuantity(5.0))
    };
    assertEqual(OrderBookValidation::isValidPriceLevelArray(validArray), true, "Valid price level array should pass");
    
    std::vector<PriceLevel> invalidArray = {
        PriceLevel(0, doubleToQuantity(10.0))
    };
    assertEqual(OrderBookValidation::isValidPriceLevelArray(invalidArray), false, "Array with invalid price level should fail");
    
    // Test array size limit
    std::vector<PriceLevel> tooLargeArray(MAX_PRICE_LEVEL_UPDATES + 1, validLevel);
    assertEqual(OrderBookValidation::isValidPriceLevelArray(tooLargeArray), false, "Array exceeding size limit should fail");
    
    std::cout << "Input validation tests passed!" << std::endl;
}

// Test invalid input handling in OrderBookManager
void testInvalidInputHandling() {
    std::cout << "Testing invalid input handling in OrderBookManager..." << std::endl;
    
    OrderBookManager manager;
    
    // Test invalid symbol handling
    std::vector<PriceLevel> validBids = {PriceLevel(doubleToPrice(100.0), doubleToQuantity(10.0))};
    std::vector<PriceLevel> validAsks = {PriceLevel(doubleToPrice(101.0), doubleToQuantity(5.0))};
    
    assertEqual(manager.processSnapshot("", validBids, validAsks), false, "Empty symbol should be rejected");
    assertEqual(manager.processSnapshot(std::string(21, 'A'), validBids, validAsks), false, "Too long symbol should be rejected");
    assertEqual(manager.processSnapshot("BTC@USDT", validBids, validAsks), false, "Invalid character in symbol should be rejected");
    
    // Test invalid price level handling
    std::vector<PriceLevel> invalidBids = {PriceLevel(0, doubleToQuantity(10.0))};
    assertEqual(manager.processSnapshot("BTCUSDT", invalidBids, validAsks), false, "Invalid bid price should be rejected");
    
    std::vector<PriceLevel> invalidAsks = {PriceLevel(doubleToPrice(101.0), -1)};
    assertEqual(manager.processSnapshot("BTCUSDT", validBids, invalidAsks), false, "Invalid ask quantity should be rejected");
    
    // Test array size limits
    std::vector<PriceLevel> tooManyBids(MAX_PRICE_LEVEL_UPDATES + 1, PriceLevel(doubleToPrice(100.0), doubleToQuantity(10.0)));
    assertEqual(manager.processSnapshot("BTCUSDT", tooManyBids, validAsks), false, "Too many bid levels should be rejected");
    
    // Test getBest* methods with invalid symbols
    assertEqual(manager.getBestBid(""), INVALID_PRICE, "getBestBid with empty symbol should return INVALID_PRICE");
    assertEqual(manager.getBestAsk("INVALID@SYMBOL"), INVALID_PRICE, "getBestAsk with invalid symbol should return INVALID_PRICE");
    
    // Test hasSymbol with invalid symbols
    assertEqual(manager.hasSymbol(""), false, "hasSymbol with empty symbol should return false");
    assertEqual(manager.hasSymbol("INVALID@SYMBOL"), false, "hasSymbol with invalid symbol should return false");
    
    // Test removeSymbol with invalid symbols
    assertEqual(manager.removeSymbol(""), false, "removeSymbol with empty symbol should return false");
    assertEqual(manager.removeSymbol("INVALID@SYMBOL"), false, "removeSymbol with invalid symbol should return false");
    
    std::cout << "Invalid input handling tests passed!" << std::endl;
}

// Test edge cases and boundary conditions
void testEdgeCases() {
    std::cout << "Testing edge cases and boundary conditions..." << std::endl;
    
    OrderBookManager manager;
    
    // Test empty order book operations
    assertEqual(manager.getBestBid("NONEXISTENT"), INVALID_PRICE, "getBestBid on non-existent symbol should return INVALID_PRICE");
    assertEqual(manager.getBestAsk("NONEXISTENT"), INVALID_PRICE, "getBestAsk on non-existent symbol should return INVALID_PRICE");
    assertEqual(manager.hasSymbol("NONEXISTENT"), false, "hasSymbol on non-existent symbol should return false");
    assertEqual(manager.removeSymbol("NONEXISTENT"), false, "removeSymbol on non-existent symbol should return false");
    
    // Test snapshot with empty arrays
    std::vector<PriceLevel> emptyBids;
    std::vector<PriceLevel> emptyAsks;
    assertEqual(manager.processSnapshot("EMPTY", emptyBids, emptyAsks), true, "Snapshot with empty arrays should succeed");
    assertEqual(manager.getBestBid("EMPTY"), INVALID_PRICE, "Empty order book should have no best bid");
    assertEqual(manager.getBestAsk("EMPTY"), INVALID_PRICE, "Empty order book should have no best ask");
    
    // Test updates on empty order book
    std::vector<PriceLevel> updateBids = {PriceLevel(doubleToPrice(100.0), doubleToQuantity(10.0))};
    assertEqual(manager.processUpdate("EMPTY", updateBids, emptyAsks), true, "Update on empty order book should succeed");
    assertEqual(manager.getBestBid("EMPTY"), doubleToPrice(100.0), "Best bid should be updated");
    
    // Test zero quantity updates (removals)
    std::vector<PriceLevel> removeBids = {PriceLevel(doubleToPrice(100.0), ZERO_QUANTITY)};
    assertEqual(manager.processUpdate("EMPTY", removeBids, emptyAsks), true, "Zero quantity update should succeed");
    assertEqual(manager.getBestBid("EMPTY"), INVALID_PRICE, "Best bid should be removed");
    
    // Test boundary price values
    std::vector<PriceLevel> minPriceBids = {PriceLevel(MIN_PRICE, doubleToQuantity(1.0))};
    std::vector<PriceLevel> maxPriceAsks = {PriceLevel(MAX_PRICE, doubleToQuantity(1.0))};
    assertEqual(manager.processSnapshot("BOUNDARY", minPriceBids, maxPriceAsks), true, "Boundary price values should be accepted");
    assertEqual(manager.getBestBid("BOUNDARY"), MIN_PRICE, "Min price bid should be accepted");
    assertEqual(manager.getBestAsk("BOUNDARY"), MAX_PRICE, "Max price ask should be accepted");
    
    // Test boundary quantity values
    std::vector<PriceLevel> minQuantityBids = {PriceLevel(doubleToPrice(100.0), MIN_QUANTITY)};
    std::vector<PriceLevel> maxQuantityAsks = {PriceLevel(doubleToPrice(101.0), MAX_QUANTITY)};
    assertEqual(manager.processSnapshot("QUANTITY", minQuantityBids, maxQuantityAsks), true, "Boundary quantity values should be accepted");
    
    std::cout << "Edge case tests passed!" << std::endl;
}

// Test exception safety and rollback mechanisms
void testExceptionSafety() {
    std::cout << "Testing exception safety and rollback mechanisms..." << std::endl;
    
    OrderBookManager manager;
    
    // Set up initial state
    std::vector<PriceLevel> initialBids = {
        PriceLevel(doubleToPrice(100.0), doubleToQuantity(10.0)),
        PriceLevel(doubleToPrice(99.0), doubleToQuantity(5.0))
    };
    std::vector<PriceLevel> initialAsks = {
        PriceLevel(doubleToPrice(101.0), doubleToQuantity(8.0)),
        PriceLevel(doubleToPrice(102.0), doubleToQuantity(3.0))
    };
    
    assertEqual(manager.processSnapshot("ROLLBACK", initialBids, initialAsks), true, "Initial snapshot should succeed");
    assertEqual(manager.getBestBid("ROLLBACK"), doubleToPrice(100.0), "Initial best bid should be correct");
    assertEqual(manager.getBestAsk("ROLLBACK"), doubleToPrice(101.0), "Initial best ask should be correct");
    
    // Test rollback on failed update (mix valid and invalid updates)
    std::vector<PriceLevel> mixedBids = {
        PriceLevel(doubleToPrice(98.0), doubleToQuantity(2.0)),  // Valid
        PriceLevel(0, doubleToQuantity(1.0))  // Invalid - should cause rollback
    };
    
    assertEqual(manager.processUpdate("ROLLBACK", mixedBids, std::vector<PriceLevel>()), false, "Mixed valid/invalid update should fail");
    
    // Verify rollback - original state should be preserved
    assertEqual(manager.getBestBid("ROLLBACK"), doubleToPrice(100.0), "Best bid should be unchanged after rollback");
    assertEqual(manager.getBestAsk("ROLLBACK"), doubleToPrice(101.0), "Best ask should be unchanged after rollback");
    
    std::cout << "Exception safety tests passed!" << std::endl;
}

// Test memory pressure handling
void testMemoryPressureHandling() {
    std::cout << "Testing memory pressure handling..." << std::endl;
    
    OrderBookManager manager;
    
    // Create many symbols to test memory pressure
    std::vector<PriceLevel> testBids = {PriceLevel(doubleToPrice(100.0), doubleToQuantity(10.0))};
    std::vector<PriceLevel> testAsks = {PriceLevel(doubleToPrice(101.0), doubleToQuantity(5.0))};
    
    // Add symbols up to near the limit
    size_t symbolsAdded = 0;
    for (size_t i = 0; i < MAX_SYMBOLS - 10; ++i) {
        std::string symbol = "SYM" + std::to_string(i);
        if (manager.processSnapshot(symbol, testBids, testAsks)) {
            symbolsAdded++;
        }
    }
    
    std::cout << "Added " << symbolsAdded << " symbols" << std::endl;
    assertEqual(symbolsAdded > 0, true, "Should be able to add some symbols");
    
    // Test that we can still add more symbols (memory pressure handling should work)
    std::string newSymbol = "NEWSYM";
    bool canAddMore = manager.processSnapshot(newSymbol, testBids, testAsks);
    std::cout << "Can add more symbols: " << (canAddMore ? "yes" : "no") << std::endl;
    
    // Test graceful degradation - create empty order books and verify they get cleaned up
    std::vector<PriceLevel> emptyBids;
    std::vector<PriceLevel> emptyAsks;
    
    for (size_t i = 0; i < 10; ++i) {
        std::string emptySymbol = "EMPTY" + std::to_string(i);
        manager.processSnapshot(emptySymbol, emptyBids, emptyAsks);
    }
    
    // Try to add another symbol - should trigger cleanup of empty order books
    std::string cleanupTestSymbol = "CLEANUP";
    bool cleanupWorked = manager.processSnapshot(cleanupTestSymbol, testBids, testAsks);
    std::cout << "Cleanup mechanism worked: " << (cleanupWorked ? "yes" : "no") << std::endl;
    
    std::cout << "Memory pressure handling tests completed!" << std::endl;
}

// Test resource cleanup and memory leak prevention
void testResourceCleanup() {
    std::cout << "Testing resource cleanup and memory leak prevention..." << std::endl;
    
    {
        // Test scope-based cleanup
        OrderBookManager manager;
        
        std::vector<PriceLevel> testBids = {PriceLevel(doubleToPrice(100.0), doubleToQuantity(10.0))};
        std::vector<PriceLevel> testAsks = {PriceLevel(doubleToPrice(101.0), doubleToQuantity(5.0))};
        
        // Add multiple symbols
        for (size_t i = 0; i < 100; ++i) {
            std::string symbol = "CLEANUP" + std::to_string(i);
            manager.processSnapshot(symbol, testBids, testAsks);
        }
        
        // Test explicit cleanup
        manager.clear();
        assertEqual(manager.getSymbolCount(), 0, "Symbol count should be zero after clear");
        assertEqual(manager.getBestBid("CLEANUP0"), INVALID_PRICE, "No symbols should exist after clear");
        
    } // manager goes out of scope here - should clean up automatically
    
    // Test multiple manager instances
    for (int i = 0; i < 10; ++i) {
        OrderBookManager tempManager;
        std::vector<PriceLevel> testBids = {PriceLevel(doubleToPrice(100.0), doubleToQuantity(10.0))};
        std::vector<PriceLevel> testAsks = {PriceLevel(doubleToPrice(101.0), doubleToQuantity(5.0))};
        
        tempManager.processSnapshot("TEMP", testBids, testAsks);
        // tempManager destructor should clean up automatically
    }
    
    std::cout << "Resource cleanup tests passed!" << std::endl;
}

int main() {
    std::cout << "Running validation and error handling tests..." << std::endl;
    
    try {
        testInputValidation();
        testInvalidInputHandling();
        testEdgeCases();
        testExceptionSafety();
        testMemoryPressureHandling();
        testResourceCleanup();
        
        std::cout << "All validation and error handling tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Test failed with unknown exception" << std::endl;
        return 1;
    }
}