#pragma once

#include "json_parser.h"
#include "order_book_manager.h"
#include <string>
#include <functional>
#include <memory>

namespace OrderBook {

/**
 * Event processing result
 */
enum class ProcessingResult {
    SUCCESS,
    PARSE_ERROR,
    VALIDATION_ERROR,
    PROCESSING_ERROR,
    UNKNOWN_EVENT_TYPE
};

/**
 * Event processing statistics
 */
struct ProcessingStats {
    uint64_t totalEvents = 0;
    uint64_t successfulEvents = 0;
    uint64_t parseErrors = 0;
    uint64_t validationErrors = 0;
    uint64_t processingErrors = 0;
    uint64_t unknownEventTypes = 0;
    
    void reset() {
        totalEvents = 0;
        successfulEvents = 0;
        parseErrors = 0;
        validationErrors = 0;
        processingErrors = 0;
        unknownEventTypes = 0;
    }
    
    double getSuccessRate() const {
        return totalEvents > 0 ? static_cast<double>(successfulEvents) / totalEvents : 0.0;
    }
};

/**
 * Event processor that handles JSON parsing and routing to OrderBookManager
 */
class EventProcessor {
public:
    /**
     * Constructor
     * @param manager Reference to OrderBookManager for processing events
     */
    explicit EventProcessor(OrderBookManager& manager);

    /**
     * Process a JSON event string
     * @param jsonStr The JSON string containing the event
     * @return Processing result indicating success or failure type
     */
    ProcessingResult processEvent(const std::string& jsonStr);

    /**
     * Process a batch of JSON event strings
     * @param events Vector of JSON strings to process
     * @return Number of successfully processed events
     */
    size_t processBatch(const std::vector<std::string>& events);

    /**
     * Get processing statistics
     * @return Current processing statistics
     */
    const ProcessingStats& getStats() const { return stats_; }

    /**
     * Reset processing statistics
     */
    void resetStats() { stats_.reset(); }

    /**
     * Set error callback for handling processing errors
     * @param callback Function to call when errors occur
     */
    void setErrorCallback(std::function<void(ProcessingResult, const std::string&)> callback);

    /**
     * Enable or disable strict validation
     * @param enabled If true, performs additional validation checks
     */
    void setStrictValidation(bool enabled) { strictValidation_ = enabled; }

    /**
     * Check if strict validation is enabled
     * @return true if strict validation is enabled
     */
    bool isStrictValidationEnabled() const { return strictValidation_; }

private:
    OrderBookManager& manager_;
    ProcessingStats stats_;
    std::function<void(ProcessingResult, const std::string&)> errorCallback_;
    bool strictValidation_ = false;

    /**
     * Process a parsed Binance event
     * @param event The parsed event to process
     * @return Processing result
     */
    ProcessingResult processEvent(const BinanceEvent& event);

    /**
     * Validate event data
     * @param event The event to validate
     * @return true if event is valid
     */
    bool validateEvent(const BinanceEvent& event) const;

    /**
     * Validate price levels in an event
     * @param levels The price levels to validate
     * @param side The side (bid or ask) for validation context
     * @return true if all price levels are valid
     */
    bool validatePriceLevels(const std::vector<PriceLevel>& levels, Side side) const;

    /**
     * Update statistics based on processing result
     * @param result The processing result to record
     */
    void updateStats(ProcessingResult result);

    /**
     * Handle processing error
     * @param result The error type
     * @param message Error message
     */
    void handleError(ProcessingResult result, const std::string& message);
};

} // namespace OrderBook