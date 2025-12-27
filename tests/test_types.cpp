#include "order_book.h"
#include <cassert>
#include <iostream>

// Forward declaration for memory pool tests
void runMemoryPoolTests();

// Basic test for type definitions and conversions
void testTypeConversions() {
    // Test price conversions
    double originalPrice = 123.45678901;
    OrderBook::Price fixedPrice = OrderBook::doubleToPrice(originalPrice);
    double convertedPrice = OrderBook::priceToDouble(fixedPrice);
    
    // Allow for small precision differences due to fixed-point representation
    double priceDiff = std::abs(originalPrice - convertedPrice);
    assert(priceDiff < 1e-7); // Within acceptable precision
    
    // Test quantity conversions
    double originalQuantity = 456.78901234;
    OrderBook::Quantity fixedQuantity = OrderBook::doubleToQuantity(originalQuantity);
    double convertedQuantity = OrderBook::quantityToDouble(fixedQuantity);
    
    double quantityDiff = std::abs(originalQuantity - convertedQuantity);
    assert(quantityDiff < 1e-7); // Within acceptable precision
    
    std::cout << "Type conversion tests passed" << std::endl;
}

void testPriceLevel() {
    // Test default constructor
    OrderBook::PriceLevel defaultLevel;
    assert(!defaultLevel.isValid());
    assert(defaultLevel.isEmpty());
    
    // Test parameterized constructor
    OrderBook::Price price = OrderBook::doubleToPrice(100.50);
    OrderBook::Quantity quantity = OrderBook::doubleToQuantity(25.75);
    OrderBook::PriceLevel level(price, quantity);
    
    assert(level.isValid());
    assert(!level.isEmpty());
    assert(level.price == price);
    assert(level.quantity == quantity);
    
    // Test zero quantity
    OrderBook::PriceLevel zeroLevel(price, OrderBook::ZERO_QUANTITY);
    assert(zeroLevel.isValid());
    assert(zeroLevel.isEmpty());
    
    std::cout << "PriceLevel tests passed" << std::endl;
}

int main() {
    testTypeConversions();
    testPriceLevel();
    std::cout << "All basic type tests passed!" << std::endl;
    
    // Run memory pool tests
    runMemoryPoolTests();
    
    std::cout << "All tests completed successfully!" << std::endl;
    return 0;
}