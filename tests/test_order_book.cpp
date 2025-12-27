#include "order_book.h"
#include <cassert>
#include <iostream>

using namespace OrderBook;

void testBasicBidUpdates() {
    PricePointBook book;
    
    // Initially empty
    assert(book.bidEmpty());
    assert(book.askEmpty());
    assert(book.getBestBid() == INVALID_PRICE);
    assert(book.getBestAsk() == INVALID_PRICE);
    
    // Add bid levels
    assert(book.updateBid(doubleToPrice(100.50), doubleToQuantity(10.0)));
    assert(book.updateBid(doubleToPrice(100.75), doubleToQuantity(5.0)));
    assert(book.updateBid(doubleToPrice(100.25), doubleToQuantity(15.0)));
    
    assert(!book.bidEmpty());
    assert(book.bidSize() == 3);
    
    // Best bid should be highest price (100.75)
    assert(book.getBestBid() == doubleToPrice(100.75));
    
    std::cout << "Basic bid update tests passed" << std::endl;
}

void testBasicAskUpdates() {
    PricePointBook book;
    
    // Add ask levels
    assert(book.updateAsk(doubleToPrice(101.50), doubleToQuantity(8.0)));
    assert(book.updateAsk(doubleToPrice(101.25), doubleToQuantity(12.0)));
    assert(book.updateAsk(doubleToPrice(101.75), doubleToQuantity(6.0)));
    
    assert(!book.askEmpty());
    assert(book.askSize() == 3);
    
    // Best ask should be lowest price (101.25)
    assert(book.getBestAsk() == doubleToPrice(101.25));
    
    std::cout << "Basic ask update tests passed" << std::endl;
}

void testQuantityBasedLogic() {
    PricePointBook book;
    
    // Add bid level
    assert(book.updateBid(doubleToPrice(100.00), doubleToQuantity(10.0)));
    assert(book.bidSize() == 1);
    assert(book.getBestBid() == doubleToPrice(100.00));
    
    // Update with new quantity
    assert(book.updateBid(doubleToPrice(100.00), doubleToQuantity(20.0)));
    assert(book.bidSize() == 1); // Still one level
    
    // Remove with zero quantity
    assert(book.updateBid(doubleToPrice(100.00), ZERO_QUANTITY));
    assert(book.bidEmpty());
    assert(book.getBestBid() == INVALID_PRICE);
    
    // Same for ask side
    assert(book.updateAsk(doubleToPrice(101.00), doubleToQuantity(5.0)));
    assert(book.askSize() == 1);
    
    // Remove with zero quantity
    assert(book.updateAsk(doubleToPrice(101.00), ZERO_QUANTITY));
    assert(book.askEmpty());
    assert(book.getBestAsk() == INVALID_PRICE);
    
    std::cout << "Quantity-based logic tests passed" << std::endl;
}

void testBestPriceAccuracy() {
    PricePointBook book;
    
    // Add multiple bid levels
    assert(book.updateBid(doubleToPrice(100.25), doubleToQuantity(5.0)));
    assert(book.getBestBid() == doubleToPrice(100.25));
    
    assert(book.updateBid(doubleToPrice(100.75), doubleToQuantity(3.0)));
    assert(book.getBestBid() == doubleToPrice(100.75)); // Higher price
    
    assert(book.updateBid(doubleToPrice(100.50), doubleToQuantity(8.0)));
    assert(book.getBestBid() == doubleToPrice(100.75)); // Still highest
    
    // Remove best bid
    assert(book.updateBid(doubleToPrice(100.75), ZERO_QUANTITY));
    assert(book.getBestBid() == doubleToPrice(100.50)); // New best
    
    // Add multiple ask levels
    assert(book.updateAsk(doubleToPrice(101.75), doubleToQuantity(4.0)));
    assert(book.getBestAsk() == doubleToPrice(101.75));
    
    assert(book.updateAsk(doubleToPrice(101.25), doubleToQuantity(6.0)));
    assert(book.getBestAsk() == doubleToPrice(101.25)); // Lower price
    
    assert(book.updateAsk(doubleToPrice(101.50), doubleToQuantity(2.0)));
    assert(book.getBestAsk() == doubleToPrice(101.25)); // Still lowest
    
    // Remove best ask
    assert(book.updateAsk(doubleToPrice(101.25), ZERO_QUANTITY));
    assert(book.getBestAsk() == doubleToPrice(101.50)); // New best
    
    std::cout << "Best price accuracy tests passed" << std::endl;
}

void testEmptySideHandling() {
    PricePointBook book;
    
    // Empty sides should return INVALID_PRICE
    assert(book.getBestBid() == INVALID_PRICE);
    assert(book.getBestAsk() == INVALID_PRICE);
    assert(book.bidEmpty());
    assert(book.askEmpty());
    
    // Add and remove bid
    assert(book.updateBid(doubleToPrice(100.00), doubleToQuantity(10.0)));
    assert(!book.bidEmpty());
    assert(book.getBestBid() == doubleToPrice(100.00));
    
    assert(book.updateBid(doubleToPrice(100.00), ZERO_QUANTITY));
    assert(book.bidEmpty());
    assert(book.getBestBid() == INVALID_PRICE);
    
    // Add and remove ask
    assert(book.updateAsk(doubleToPrice(101.00), doubleToQuantity(5.0)));
    assert(!book.askEmpty());
    assert(book.getBestAsk() == doubleToPrice(101.00));
    
    assert(book.updateAsk(doubleToPrice(101.00), ZERO_QUANTITY));
    assert(book.askEmpty());
    assert(book.getBestAsk() == INVALID_PRICE);
    
    std::cout << "Empty side handling tests passed" << std::endl;
}

void testOrderBookBestLevelRetrieval() {
    PricePointBook book;
    
    // Empty book should return nullopt
    auto bestBid = book.getBestBidLevel();
    auto bestAsk = book.getBestAskLevel();
    assert(!bestBid.has_value());
    assert(!bestAsk.has_value());
    
    // Add levels and test retrieval
    assert(book.updateBid(doubleToPrice(100.50), doubleToQuantity(10.0)));
    assert(book.updateAsk(doubleToPrice(101.25), doubleToQuantity(5.0)));
    
    bestBid = book.getBestBidLevel();
    bestAsk = book.getBestAskLevel();
    
    assert(bestBid.has_value());
    assert(bestBid->price == doubleToPrice(100.50));
    assert(bestBid->quantity == doubleToQuantity(10.0));
    
    assert(bestAsk.has_value());
    assert(bestAsk->price == doubleToPrice(101.25));
    assert(bestAsk->quantity == doubleToQuantity(5.0));
    
    std::cout << "Best level retrieval tests passed" << std::endl;
}

void testOrderBookInvalidInputs() {
    PricePointBook book;
    
    // Test invalid prices
    assert(!book.updateBid(-1, doubleToQuantity(10.0))); // Negative price
    assert(!book.updateBid(0, doubleToQuantity(10.0)));  // Zero price
    assert(!book.updateAsk(-1, doubleToQuantity(10.0))); // Negative price
    assert(!book.updateAsk(0, doubleToQuantity(10.0)));  // Zero price
    
    // Test invalid quantities
    assert(!book.updateBid(doubleToPrice(100.0), -1)); // Negative quantity
    assert(!book.updateAsk(doubleToPrice(101.0), -1)); // Negative quantity
    
    // Book should still be empty
    assert(book.bidEmpty());
    assert(book.askEmpty());
    
    std::cout << "Invalid input tests passed" << std::endl;
}

void testOrderBookClearOperation() {
    PricePointBook book;
    
    // Add levels to both sides
    assert(book.updateBid(doubleToPrice(100.00), doubleToQuantity(10.0)));
    assert(book.updateBid(doubleToPrice(100.25), doubleToQuantity(5.0)));
    assert(book.updateAsk(doubleToPrice(101.00), doubleToQuantity(8.0)));
    assert(book.updateAsk(doubleToPrice(101.25), doubleToQuantity(3.0)));
    
    assert(book.bidSize() == 2);
    assert(book.askSize() == 2);
    assert(!book.bidEmpty());
    assert(!book.askEmpty());
    
    // Clear all levels
    book.clear();
    
    assert(book.bidSize() == 0);
    assert(book.askSize() == 0);
    assert(book.bidEmpty());
    assert(book.askEmpty());
    assert(book.getBestBid() == INVALID_PRICE);
    assert(book.getBestAsk() == INVALID_PRICE);
    
    // Should be able to add levels after clear
    assert(book.updateBid(doubleToPrice(99.00), doubleToQuantity(15.0)));
    assert(book.bidSize() == 1);
    
    std::cout << "Clear operation tests passed" << std::endl;
}

void testMixedOperations() {
    PricePointBook book;
    
    // Simulate realistic order book updates
    // Initial snapshot-like setup
    assert(book.updateBid(doubleToPrice(100.00), doubleToQuantity(10.0)));
    assert(book.updateBid(doubleToPrice(99.75), doubleToQuantity(15.0)));
    assert(book.updateBid(doubleToPrice(99.50), doubleToQuantity(20.0)));
    
    assert(book.updateAsk(doubleToPrice(100.25), doubleToQuantity(8.0)));
    assert(book.updateAsk(doubleToPrice(100.50), doubleToQuantity(12.0)));
    assert(book.updateAsk(doubleToPrice(100.75), doubleToQuantity(5.0)));
    
    // Verify initial state
    assert(book.getBestBid() == doubleToPrice(100.00));
    assert(book.getBestAsk() == doubleToPrice(100.25));
    assert(book.bidSize() == 3);
    assert(book.askSize() == 3);
    
    // Simulate market updates
    // New best bid
    assert(book.updateBid(doubleToPrice(100.10), doubleToQuantity(5.0)));
    assert(book.getBestBid() == doubleToPrice(100.10));
    
    // Remove best ask
    assert(book.updateAsk(doubleToPrice(100.25), ZERO_QUANTITY));
    assert(book.getBestAsk() == doubleToPrice(100.50));
    
    // Update existing level
    assert(book.updateBid(doubleToPrice(99.75), doubleToQuantity(25.0)));
    assert(book.getBestBid() == doubleToPrice(100.10)); // Still best
    
    std::cout << "Mixed operations tests passed" << std::endl;
}

void runOrderBookTests() {
    std::cout << "Running PricePointBook tests..." << std::endl;
    
    try {
        testBasicBidUpdates();
        testBasicAskUpdates();
        testQuantityBasedLogic();
        testBestPriceAccuracy();
        testEmptySideHandling();
        testOrderBookBestLevelRetrieval();
        testOrderBookInvalidInputs();
        testOrderBookClearOperation();
        testMixedOperations();
        
        std::cout << "All PricePointBook tests passed!" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "PricePointBook test failed with exception: " << e.what() << std::endl;
        throw;
    }
}