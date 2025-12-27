#pragma once

#include "types.h"
#include <string>
#include <vector>
#include <optional>
#include <cstdint>

namespace OrderBook {

/**
 * Event types for Binance depth stream
 */
enum class EventType {
    SNAPSHOT,
    DIFF_UPDATE,
    UNKNOWN
};

/**
 * Parsed Binance event structure
 */
struct BinanceEvent {
    EventType type;
    Symbol symbol;
    uint64_t sequence;
    std::vector<PriceLevel> bids;
    std::vector<PriceLevel> asks;
    
    BinanceEvent() : type(EventType::UNKNOWN), sequence(0) {}
    
    bool isValid() const {
        return type != EventType::UNKNOWN && !symbol.empty();
    }
};

/**
 * JSON parser for Binance depth stream events
 */
class JsonParser {
public:
    /**
     * Parse a JSON string into a Binance event
     * @param jsonStr The JSON string to parse
     * @return Optional BinanceEvent, empty if parsing failed
     */
    static std::optional<BinanceEvent> parseEvent(const std::string& jsonStr);

    /**
     * Parse a snapshot event from JSON
     * @param jsonStr The JSON string containing snapshot data
     * @return Optional BinanceEvent with snapshot data
     */
    static std::optional<BinanceEvent> parseSnapshot(const std::string& jsonStr);

    /**
     * Parse a differential update event from JSON
     * @param jsonStr The JSON string containing update data
     * @return Optional BinanceEvent with update data
     */
    static std::optional<BinanceEvent> parseUpdate(const std::string& jsonStr);

private:
    /**
     * Parse price/quantity array from JSON array string
     * @param arrayStr JSON array string like [["price", "quantity"], ...]
     * @return Vector of price levels
     */
    static std::vector<PriceLevel> parsePriceLevels(const std::string& arrayStr);

    /**
     * Parse a single price level from JSON array
     * @param levelStr JSON array string like ["price", "quantity"]
     * @return Optional price level
     */
    static std::optional<PriceLevel> parsePriceLevel(const std::string& levelStr);

    /**
     * Extract string value from JSON field
     * @param json The JSON string
     * @param field The field name to extract
     * @return Optional string value
     */
    static std::optional<std::string> extractString(const std::string& json, const std::string& field);

    /**
     * Extract numeric value from JSON field
     * @param json The JSON string
     * @param field The field name to extract
     * @return Optional numeric value
     */
    static std::optional<uint64_t> extractNumber(const std::string& json, const std::string& field);

    /**
     * Extract array from JSON field
     * @param json The JSON string
     * @param field The field name to extract
     * @return Optional array string
     */
    static std::optional<std::string> extractArray(const std::string& json, const std::string& field);

    /**
     * Convert string to Price with validation
     * @param str The string to convert
     * @return Optional Price value
     */
    static std::optional<Price> stringToPrice(const std::string& str);

    /**
     * Convert string to Quantity with validation
     * @param str The string to convert
     * @return Optional Quantity value
     */
    static std::optional<Quantity> stringToQuantity(const std::string& str);

    /**
     * Trim whitespace from string
     * @param str The string to trim
     * @return Trimmed string
     */
    static std::string trim(const std::string& str);

    /**
     * Check if string starts with given prefix
     * @param str The string to check
     * @param prefix The prefix to look for
     * @return true if string starts with prefix
     */
    static bool startsWith(const std::string& str, const std::string& prefix);
};

} // namespace OrderBook