#pragma once

#include <cstdint>
#include <limits>
#include <string>
#include <vector>
#include <cctype>

namespace OrderBook {

// Fixed-point precision constants
constexpr int64_t PRICE_SCALE = 100000000LL;  // 10^8 for 8 decimal places
constexpr int64_t QUANTITY_SCALE = 100000000LL;  // 10^8 for 8 decimal places

// Core type definitions using fixed-point arithmetic
using Price = int64_t;      // Fixed-point price with 8 decimal places
using Quantity = int64_t;   // Fixed-point quantity with 8 decimal places
using Symbol = std::string; // Trading symbol identifier

// Special values
constexpr Price INVALID_PRICE = std::numeric_limits<Price>::min();
constexpr Quantity ZERO_QUANTITY = 0LL;

// Validation constants
constexpr size_t MIN_SYMBOL_LENGTH = 1;
constexpr size_t MAX_SYMBOL_LENGTH = 20;
constexpr uint64_t MIN_SEQUENCE_NUMBER = 0;
constexpr uint64_t MAX_SEQUENCE_NUMBER = std::numeric_limits<uint64_t>::max();
constexpr size_t MAX_PRICE_LEVEL_UPDATES = 1000;

// Price and quantity validation constants
constexpr int64_t MIN_PRICE = 1LL;               // Minimum valid price (0.00000001)
constexpr int64_t MAX_PRICE = 1000000000000000LL; // Maximum valid price (10,000,000)
constexpr int64_t MIN_QUANTITY = 0LL;            // Minimum valid quantity (0)
constexpr int64_t MAX_QUANTITY = 1000000000000000LL; // Maximum valid quantity

// Price conversion utilities
inline Price doubleToPrice(double value) {
    return static_cast<Price>(value * PRICE_SCALE);
}

inline double priceToDouble(Price price) {
    return static_cast<double>(price) / PRICE_SCALE;
}

// Quantity conversion utilities
inline Quantity doubleToQuantity(double value) {
    return static_cast<Quantity>(value * QUANTITY_SCALE);
}

inline double quantityToDouble(Quantity quantity) {
    return static_cast<double>(quantity) / QUANTITY_SCALE;
}

// Price level structure
struct PriceLevel {
    Price price;
    Quantity quantity;
    
    PriceLevel() : price(INVALID_PRICE), quantity(ZERO_QUANTITY) {}
    PriceLevel(Price p, Quantity q) : price(p), quantity(q) {}
    
    bool isValid() const {
        return price != INVALID_PRICE && quantity >= ZERO_QUANTITY;
    }
    
    bool isEmpty() const {
        return quantity == ZERO_QUANTITY;
    }
};

// Order book side enumeration
enum class Side {
    BID,
    ASK
};

} // namespace OrderBook

// Input validation functions in separate namespace to avoid conflicts
namespace OrderBookValidation {

/**
 * Validate a price value
 * @param price The price to validate
 * @return true if price is within valid range
 */
inline bool isValidPrice(OrderBook::Price price) {
    return price >= OrderBook::MIN_PRICE && price <= OrderBook::MAX_PRICE;
}

/**
 * Validate a quantity value
 * @param quantity The quantity to validate
 * @return true if quantity is within valid range
 */
inline bool isValidQuantity(OrderBook::Quantity quantity) {
    return quantity >= OrderBook::MIN_QUANTITY && quantity <= OrderBook::MAX_QUANTITY;
}

/**
 * Validate a symbol string
 * @param symbol The symbol to validate
 * @return true if symbol format and length are valid
 */
inline bool isValidSymbol(const OrderBook::Symbol& symbol) {
    if (symbol.empty() || symbol.length() < OrderBook::MIN_SYMBOL_LENGTH || symbol.length() > OrderBook::MAX_SYMBOL_LENGTH) {
        return false;
    }
    
    // Check for valid characters (alphanumeric, underscore, dash)
    for (char c : symbol) {
        if (!std::isalnum(c) && c != '_' && c != '-') {
            return false;
        }
    }
    
    return true;
}

/**
 * Validate a sequence number
 * @param sequenceNumber The sequence number to validate
 * @return true if sequence number is within valid range
 */
inline bool isValidSequenceNumber(uint64_t sequenceNumber) {
    return sequenceNumber >= OrderBook::MIN_SEQUENCE_NUMBER && sequenceNumber <= OrderBook::MAX_SEQUENCE_NUMBER;
}

/**
 * Validate a price level
 * @param priceLevel The price level to validate
 * @return true if both price and quantity are valid
 */
inline bool isValidPriceLevel(const OrderBook::PriceLevel& priceLevel) {
    return isValidPrice(priceLevel.price) && isValidQuantity(priceLevel.quantity);
}

/**
 * Validate an array of price levels
 * @param priceLevels The array of price levels to validate
 * @return true if all price levels are valid and array size is within limits
 */
inline bool isValidPriceLevelArray(const std::vector<OrderBook::PriceLevel>& priceLevels) {
    if (priceLevels.size() > OrderBook::MAX_PRICE_LEVEL_UPDATES) {
        return false;
    }
    
    for (const auto& level : priceLevels) {
        if (!isValidPriceLevel(level)) {
            return false;
        }
    }
    
    return true;
}

} // namespace OrderBookValidation