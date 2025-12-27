#include "json_parser.h"
#include <sstream>
#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace OrderBook {

std::optional<BinanceEvent> JsonParser::parseEvent(const std::string& jsonStr) {
    // Determine event type based on JSON structure
    if (jsonStr.find("\"lastUpdateId\"") != std::string::npos) {
        return parseSnapshot(jsonStr);
    } else if (jsonStr.find("\"u\"") != std::string::npos && jsonStr.find("\"U\"") != std::string::npos) {
        return parseUpdate(jsonStr);
    }
    
    return std::nullopt;
}

std::optional<BinanceEvent> JsonParser::parseSnapshot(const std::string& jsonStr) {
    BinanceEvent event;
    event.type = EventType::SNAPSHOT;
    
    // Extract symbol
    auto symbol = extractString(jsonStr, "symbol");
    if (!symbol) {
        return std::nullopt;
    }
    event.symbol = *symbol;
    
    // Extract sequence number (lastUpdateId for snapshots)
    auto sequence = extractNumber(jsonStr, "lastUpdateId");
    if (!sequence) {
        return std::nullopt;
    }
    event.sequence = *sequence;
    
    // Extract bids array
    auto bidsArray = extractArray(jsonStr, "bids");
    if (bidsArray) {
        event.bids = parsePriceLevels(*bidsArray);
    }
    
    // Extract asks array
    auto asksArray = extractArray(jsonStr, "asks");
    if (asksArray) {
        event.asks = parsePriceLevels(*asksArray);
    }
    
    return event.isValid() ? std::make_optional(event) : std::nullopt;
}

std::optional<BinanceEvent> JsonParser::parseUpdate(const std::string& jsonStr) {
    BinanceEvent event;
    event.type = EventType::DIFF_UPDATE;
    
    // Extract symbol
    auto symbol = extractString(jsonStr, "s");
    if (!symbol) {
        return std::nullopt;
    }
    event.symbol = *symbol;
    
    // Extract sequence number (u for updates)
    auto sequence = extractNumber(jsonStr, "u");
    if (!sequence) {
        return std::nullopt;
    }
    event.sequence = *sequence;
    
    // Extract bids array
    auto bidsArray = extractArray(jsonStr, "b");
    if (bidsArray) {
        event.bids = parsePriceLevels(*bidsArray);
    }
    
    // Extract asks array
    auto asksArray = extractArray(jsonStr, "a");
    if (asksArray) {
        event.asks = parsePriceLevels(*asksArray);
    }
    
    return event.isValid() ? std::make_optional(event) : std::nullopt;
}

std::vector<PriceLevel> JsonParser::parsePriceLevels(const std::string& arrayStr) {
    std::vector<PriceLevel> levels;
    
    // Remove outer brackets and whitespace
    std::string content = trim(arrayStr);
    if (content.empty() || content.front() != '[' || content.back() != ']') {
        return levels;
    }
    
    content = content.substr(1, content.length() - 2); // Remove [ and ]
    content = trim(content);
    
    if (content.empty()) {
        return levels;
    }
    
    // Parse individual price level arrays
    int bracketCount = 0;
    size_t start = 0;
    
    for (size_t i = 0; i < content.length(); ++i) {
        char c = content[i];
        if (c == '[') {
            if (bracketCount == 0) {
                start = i;
            }
            bracketCount++;
        } else if (c == ']') {
            bracketCount--;
            if (bracketCount == 0) {
                std::string levelStr = content.substr(start, i - start + 1);
                auto level = parsePriceLevel(levelStr);
                if (level && level->isValid() && level->price > 0 && level->quantity >= 0) {
                    levels.push_back(*level);
                }
            }
        }
    }
    
    return levels;
}

std::optional<PriceLevel> JsonParser::parsePriceLevel(const std::string& levelStr) {
    std::string content = trim(levelStr);
    if (content.empty() || content.front() != '[' || content.back() != ']') {
        return std::nullopt;
    }
    
    content = content.substr(1, content.length() - 2); // Remove [ and ]
    
    // Find the comma separating price and quantity
    size_t commaPos = std::string::npos;
    int quoteCount = 0;
    
    for (size_t i = 0; i < content.length(); ++i) {
        if (content[i] == '"') {
            quoteCount++;
        } else if (content[i] == ',' && quoteCount % 2 == 0) {
            commaPos = i;
            break;
        }
    }
    
    if (commaPos == std::string::npos) {
        return std::nullopt;
    }
    
    std::string priceStr = trim(content.substr(0, commaPos));
    std::string quantityStr = trim(content.substr(commaPos + 1));
    
    // Remove quotes if present
    if (priceStr.length() >= 2 && priceStr.front() == '"' && priceStr.back() == '"') {
        priceStr = priceStr.substr(1, priceStr.length() - 2);
    }
    if (quantityStr.length() >= 2 && quantityStr.front() == '"' && quantityStr.back() == '"') {
        quantityStr = quantityStr.substr(1, quantityStr.length() - 2);
    }
    
    auto price = stringToPrice(priceStr);
    auto quantity = stringToQuantity(quantityStr);
    
    if (price && quantity) {
        return PriceLevel(*price, *quantity);
    }
    
    return std::nullopt;
}

std::optional<std::string> JsonParser::extractString(const std::string& json, const std::string& field) {
    std::string searchPattern = "\"" + field + "\"";
    size_t pos = json.find(searchPattern);
    if (pos == std::string::npos) {
        return std::nullopt;
    }
    
    // Find the colon after the field name
    size_t colonPos = json.find(':', pos);
    if (colonPos == std::string::npos) {
        return std::nullopt;
    }
    
    // Skip whitespace after colon
    size_t valueStart = colonPos + 1;
    while (valueStart < json.length() && std::isspace(json[valueStart])) {
        valueStart++;
    }
    
    if (valueStart >= json.length() || json[valueStart] != '"') {
        return std::nullopt;
    }
    
    // Find the closing quote
    size_t valueEnd = valueStart + 1;
    while (valueEnd < json.length() && json[valueEnd] != '"') {
        if (json[valueEnd] == '\\') {
            valueEnd++; // Skip escaped character
        }
        valueEnd++;
    }
    
    if (valueEnd >= json.length()) {
        return std::nullopt;
    }
    
    return json.substr(valueStart + 1, valueEnd - valueStart - 1);
}

std::optional<uint64_t> JsonParser::extractNumber(const std::string& json, const std::string& field) {
    std::string searchPattern = "\"" + field + "\"";
    size_t pos = json.find(searchPattern);
    if (pos == std::string::npos) {
        return std::nullopt;
    }
    
    // Find the colon after the field name
    size_t colonPos = json.find(':', pos);
    if (colonPos == std::string::npos) {
        return std::nullopt;
    }
    
    // Skip whitespace after colon
    size_t valueStart = colonPos + 1;
    while (valueStart < json.length() && std::isspace(json[valueStart])) {
        valueStart++;
    }
    
    if (valueStart >= json.length()) {
        return std::nullopt;
    }
    
    // Find the end of the number
    size_t valueEnd = valueStart;
    while (valueEnd < json.length() && 
           (std::isdigit(json[valueEnd]) || json[valueEnd] == '.' || json[valueEnd] == '-')) {
        valueEnd++;
    }
    
    if (valueEnd == valueStart) {
        return std::nullopt;
    }
    
    std::string numberStr = json.substr(valueStart, valueEnd - valueStart);
    try {
        return std::stoull(numberStr);
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

std::optional<std::string> JsonParser::extractArray(const std::string& json, const std::string& field) {
    std::string searchPattern = "\"" + field + "\"";
    size_t pos = json.find(searchPattern);
    if (pos == std::string::npos) {
        return std::nullopt;
    }
    
    // Find the colon after the field name
    size_t colonPos = json.find(':', pos);
    if (colonPos == std::string::npos) {
        return std::nullopt;
    }
    
    // Skip whitespace after colon
    size_t valueStart = colonPos + 1;
    while (valueStart < json.length() && std::isspace(json[valueStart])) {
        valueStart++;
    }
    
    if (valueStart >= json.length() || json[valueStart] != '[') {
        return std::nullopt;
    }
    
    // Find the matching closing bracket
    int bracketCount = 0;
    size_t valueEnd = valueStart;
    
    for (size_t i = valueStart; i < json.length(); ++i) {
        if (json[i] == '[') {
            bracketCount++;
        } else if (json[i] == ']') {
            bracketCount--;
            if (bracketCount == 0) {
                valueEnd = i;
                break;
            }
        }
    }
    
    if (bracketCount != 0) {
        return std::nullopt;
    }
    
    return json.substr(valueStart, valueEnd - valueStart + 1);
}

std::optional<Price> JsonParser::stringToPrice(const std::string& str) {
    if (str.empty()) {
        return std::nullopt;
    }
    
    try {
        double value = std::stod(str);
        return doubleToPrice(value);
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

std::optional<Quantity> JsonParser::stringToQuantity(const std::string& str) {
    if (str.empty()) {
        return std::nullopt;
    }
    
    try {
        double value = std::stod(str);
        return doubleToQuantity(value);
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

std::string JsonParser::trim(const std::string& str) {
    size_t start = 0;
    size_t end = str.length();
    
    while (start < end && std::isspace(str[start])) {
        start++;
    }
    
    while (end > start && std::isspace(str[end - 1])) {
        end--;
    }
    
    return str.substr(start, end - start);
}

bool JsonParser::startsWith(const std::string& str, const std::string& prefix) {
    return str.length() >= prefix.length() && 
           str.substr(0, prefix.length()) == prefix;
}

} // namespace OrderBook