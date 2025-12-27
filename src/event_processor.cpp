#include "event_processor.h"
#include "constants.h"
#include <algorithm>

namespace OrderBook {

EventProcessor::EventProcessor(OrderBookManager& manager)
    : manager_(manager) {
}

ProcessingResult EventProcessor::processEvent(const std::string& jsonStr) {
    stats_.totalEvents++;
    
    // Parse the JSON event
    auto event = JsonParser::parseEvent(jsonStr);
    if (!event) {
        updateStats(ProcessingResult::PARSE_ERROR);
        handleError(ProcessingResult::PARSE_ERROR, "Failed to parse JSON event");
        return ProcessingResult::PARSE_ERROR;
    }
    
    return processEvent(*event);
}

ProcessingResult EventProcessor::processEvent(const BinanceEvent& event) {
    // Validate the event
    if (!validateEvent(event)) {
        updateStats(ProcessingResult::VALIDATION_ERROR);
        handleError(ProcessingResult::VALIDATION_ERROR, "Event validation failed for symbol: " + event.symbol);
        return ProcessingResult::VALIDATION_ERROR;
    }
    
    // Route event based on type
    bool success = false;
    
    switch (event.type) {
        case EventType::SNAPSHOT:
            success = manager_.processSnapshot(event.symbol, event.bids, event.asks);
            break;
            
        case EventType::DIFF_UPDATE:
            success = manager_.processUpdate(event.symbol, event.bids, event.asks);
            break;
            
        case EventType::UNKNOWN:
        default:
            updateStats(ProcessingResult::UNKNOWN_EVENT_TYPE);
            handleError(ProcessingResult::UNKNOWN_EVENT_TYPE, "Unknown event type for symbol: " + event.symbol);
            return ProcessingResult::UNKNOWN_EVENT_TYPE;
    }
    
    if (success) {
        updateStats(ProcessingResult::SUCCESS);
        return ProcessingResult::SUCCESS;
    } else {
        updateStats(ProcessingResult::PROCESSING_ERROR);
        handleError(ProcessingResult::PROCESSING_ERROR, "Failed to process event for symbol: " + event.symbol);
        return ProcessingResult::PROCESSING_ERROR;
    }
}

size_t EventProcessor::processBatch(const std::vector<std::string>& events) {
    size_t successCount = 0;
    
    for (const auto& eventStr : events) {
        if (processEvent(eventStr) == ProcessingResult::SUCCESS) {
            successCount++;
        }
    }
    
    return successCount;
}

void EventProcessor::setErrorCallback(std::function<void(ProcessingResult, const std::string&)> callback) {
    errorCallback_ = std::move(callback);
}

bool EventProcessor::validateEvent(const BinanceEvent& event) const {
    // Basic validation
    if (!event.isValid()) {
        return false;
    }
    
    // Validate symbol using centralized validation
    if (!OrderBookValidation::isValidSymbol(event.symbol)) {
        return false;
    }
    
    // Validate sequence number
    if (!OrderBookValidation::isValidSequenceNumber(event.sequence)) {
        return false;
    }
    
    // Validate price level arrays
    if (!OrderBookValidation::isValidPriceLevelArray(event.bids) || 
        !OrderBookValidation::isValidPriceLevelArray(event.asks)) {
        return false;
    }
    
    if (strictValidation_) {
        // Validate individual price levels
        if (!validatePriceLevels(event.bids, Side::BID)) {
            return false;
        }
        
        if (!validatePriceLevels(event.asks, Side::ASK)) {
            return false;
        }
        
        // For snapshots, ensure we have some data
        if (event.type == EventType::SNAPSHOT) {
            if (event.bids.empty() && event.asks.empty()) {
                return false;
            }
        }
        
        // For updates, sequence number should be greater than 0
        if (event.type == EventType::DIFF_UPDATE && event.sequence == 0) {
            return false;
        }
    }
    
    return true;
}

bool EventProcessor::validatePriceLevels(const std::vector<PriceLevel>& levels, Side side) const {
    for (const auto& level : levels) {
        // Use centralized validation
        if (!OrderBookValidation::isValidPriceLevel(level)) {
            return false;
        }
        
        if (strictValidation_) {
            // Additional strict validation for reasonable ranges
            const Price MAX_REASONABLE_PRICE = doubleToPrice(1000000.0); // $1M max
            const Price MIN_REASONABLE_PRICE = doubleToPrice(0.00000001); // Very small but positive
            
            if (level.price > MAX_REASONABLE_PRICE || level.price < MIN_REASONABLE_PRICE) {
                return false;
            }
            
            // Check for reasonable quantity ranges
            const Quantity MAX_REASONABLE_QUANTITY = doubleToQuantity(1000000000.0); // 1B max
            
            if (level.quantity > MAX_REASONABLE_QUANTITY) {
                return false;
            }
        }
    }
    
    if (strictValidation_ && levels.size() > 1) {
        // Validate ordering for snapshots
        for (size_t i = 1; i < levels.size(); ++i) {
            if (side == Side::BID) {
                // Bids should be in descending order
                if (levels[i-1].price < levels[i].price) {
                    return false;
                }
            } else {
                // Asks should be in ascending order
                if (levels[i-1].price > levels[i].price) {
                    return false;
                }
            }
        }
    }
    
    return true;
}

void EventProcessor::updateStats(ProcessingResult result) {
    switch (result) {
        case ProcessingResult::SUCCESS:
            stats_.successfulEvents++;
            break;
        case ProcessingResult::PARSE_ERROR:
            stats_.parseErrors++;
            break;
        case ProcessingResult::VALIDATION_ERROR:
            stats_.validationErrors++;
            break;
        case ProcessingResult::PROCESSING_ERROR:
            stats_.processingErrors++;
            break;
        case ProcessingResult::UNKNOWN_EVENT_TYPE:
            stats_.unknownEventTypes++;
            break;
    }
}

void EventProcessor::handleError(ProcessingResult result, const std::string& message) {
    if (errorCallback_) {
        errorCallback_(result, message);
    }
}

} // namespace OrderBook