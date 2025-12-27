#include "event_processor.h"
#include "order_book_manager.h"
#include <cassert>
#include <iostream>
#include <string>

using namespace OrderBook;

void testBasicEventProcessing() {
    std::cout << "Testing basic event processing..." << std::endl;
    
    OrderBookManager manager;
    EventProcessor processor(manager);
    
    // Process a snapshot event
    std::string snapshotJson = R"({
        "lastUpdateId": 1027024,
        "symbol": "BTCUSDT",
        "bids": [
            ["4.00000000", "431.00000000"],
            ["3.99000000", "9.00000000"]
        ],
        "asks": [
            ["4.00000200", "12.00000000"],
            ["4.01000000", "18.00000000"]
        ]
    })";
    
    auto result = processor.processEvent(snapshotJson);
    assert(result == ProcessingResult::SUCCESS);
    
    // Verify the order book was created and populated
    assert(manager.hasSymbol("BTCUSDT"));
    assert(manager.getBestBid("BTCUSDT") == doubleToPrice(4.0));
    assert(manager.getBestAsk("BTCUSDT") == doubleToPrice(4.000002));
    
    std::cout << "Basic event processing tests passed" << std::endl;
}

void testUpdateEventProcessing() {
    std::cout << "Testing update event processing..." << std::endl;
    
    OrderBookManager manager;
    EventProcessor processor(manager);
    
    // First process a snapshot
    std::string snapshotJson = R"({
        "lastUpdateId": 1027024,
        "symbol": "ETHUSDT",
        "bids": [
            ["100.00000000", "10.00000000"]
        ],
        "asks": [
            ["101.00000000", "5.00000000"]
        ]
    })";
    
    auto result = processor.processEvent(snapshotJson);
    assert(result == ProcessingResult::SUCCESS);
    
    // Now process an update
    std::string updateJson = R"({
        "s": "ETHUSDT",
        "U": 157,
        "u": 160,
        "b": [
            ["100.50000000", "15.00000000"]
        ],
        "a": [
            ["100.75000000", "8.00000000"]
        ]
    })";
    
    result = processor.processEvent(updateJson);
    assert(result == ProcessingResult::SUCCESS);
    
    // Verify the update was applied
    assert(manager.getBestBid("ETHUSDT") == doubleToPrice(100.5));
    assert(manager.getBestAsk("ETHUSDT") == doubleToPrice(100.75));
    
    std::cout << "Update event processing tests passed" << std::endl;
}

void testBatchProcessing() {
    std::cout << "Testing batch processing..." << std::endl;
    
    OrderBookManager manager;
    EventProcessor processor(manager);
    
    std::vector<std::string> events = {
        R"({
            "lastUpdateId": 1027024,
            "symbol": "BTCUSDT",
            "bids": [["50000.0", "1.0"]],
            "asks": [["50001.0", "1.0"]]
        })",
        R"({
            "lastUpdateId": 1027025,
            "symbol": "ETHUSDT",
            "bids": [["3000.0", "2.0"]],
            "asks": [["3001.0", "2.0"]]
        })",
        R"({
            "s": "BTCUSDT",
            "U": 157,
            "u": 160,
            "b": [["50010.0", "1.5"]],
            "a": []
        })"
    };
    
    size_t successCount = processor.processBatch(events);
    assert(successCount == 3);
    
    // Verify both symbols were processed
    assert(manager.hasSymbol("BTCUSDT"));
    assert(manager.hasSymbol("ETHUSDT"));
    assert(manager.getBestBid("BTCUSDT") == doubleToPrice(50010.0));
    
    std::cout << "Batch processing tests passed" << std::endl;
}

void testErrorHandling() {
    std::cout << "Testing error handling..." << std::endl;
    
    OrderBookManager manager;
    EventProcessor processor(manager);
    
    // Test parse error
    std::string invalidJson = "{ invalid json }";
    auto result = processor.processEvent(invalidJson);
    assert(result == ProcessingResult::PARSE_ERROR);
    
    // Test unknown event type
    std::string unknownEventJson = R"({
        "someField": "someValue"
    })";
    result = processor.processEvent(unknownEventJson);
    assert(result == ProcessingResult::PARSE_ERROR); // Will fail to parse as known event type
    
    // Check statistics
    const auto& stats = processor.getStats();
    assert(stats.totalEvents == 2);
    assert(stats.parseErrors == 2);
    assert(stats.successfulEvents == 0);
    
    std::cout << "Error handling tests passed" << std::endl;
}

void testStrictValidation() {
    std::cout << "Testing strict validation..." << std::endl;
    
    OrderBookManager manager;
    EventProcessor processor(manager);
    
    // Enable strict validation
    processor.setStrictValidation(true);
    assert(processor.isStrictValidationEnabled());
    
    // Test with invalid symbol characters
    std::string invalidSymbolJson = R"({
        "lastUpdateId": 1027024,
        "symbol": "BTC@USDT",
        "bids": [["50000.0", "1.0"]],
        "asks": [["50001.0", "1.0"]]
    })";
    
    auto result = processor.processEvent(invalidSymbolJson);
    assert(result == ProcessingResult::VALIDATION_ERROR);
    
    // Test with negative price
    std::string negativePriceJson = R"({
        "lastUpdateId": 1027024,
        "symbol": "BTCUSDT",
        "bids": [["-1.0", "1.0"]],
        "asks": [["50001.0", "1.0"]]
    })";
    
    result = processor.processEvent(negativePriceJson);
    assert(result == ProcessingResult::SUCCESS); // Should succeed but ignore invalid price level
    
    // Disable strict validation
    processor.setStrictValidation(false);
    assert(!processor.isStrictValidationEnabled());
    
    std::cout << "Strict validation tests passed" << std::endl;
}

void testErrorCallback() {
    std::cout << "Testing error callback..." << std::endl;
    
    OrderBookManager manager;
    EventProcessor processor(manager);
    
    bool callbackCalled = false;
    ProcessingResult callbackResult = ProcessingResult::SUCCESS;
    std::string callbackMessage;
    
    processor.setErrorCallback([&](ProcessingResult result, const std::string& message) {
        callbackCalled = true;
        callbackResult = result;
        callbackMessage = message;
    });
    
    // Trigger an error
    std::string invalidJson = "{ invalid }";
    auto result = processor.processEvent(invalidJson);
    
    assert(result == ProcessingResult::PARSE_ERROR);
    assert(callbackCalled);
    assert(callbackResult == ProcessingResult::PARSE_ERROR);
    assert(!callbackMessage.empty());
    
    std::cout << "Error callback tests passed" << std::endl;
}

void testStatisticsTracking() {
    std::cout << "Testing statistics tracking..." << std::endl;
    
    OrderBookManager manager;
    EventProcessor processor(manager);
    
    // Process various events to generate statistics
    std::vector<std::string> events = {
        R"({"lastUpdateId": 1, "symbol": "BTC", "bids": [], "asks": []})", // Success
        "{ invalid json }", // Parse error
        R"({"lastUpdateId": 2, "symbol": "ETH", "bids": [], "asks": []})", // Success
        R"({"unknown": "event"})" // Parse error
    };
    
    for (const auto& event : events) {
        processor.processEvent(event);
    }
    
    const auto& stats = processor.getStats();
    assert(stats.totalEvents == 4);
    assert(stats.successfulEvents == 2);
    assert(stats.parseErrors == 2);
    assert(stats.getSuccessRate() == 0.5);
    
    // Test reset
    processor.resetStats();
    const auto& resetStats = processor.getStats();
    assert(resetStats.totalEvents == 0);
    assert(resetStats.successfulEvents == 0);
    
    std::cout << "Statistics tracking tests passed" << std::endl;
}

void testEventRouting() {
    std::cout << "Testing event routing..." << std::endl;
    
    OrderBookManager manager;
    EventProcessor processor(manager);
    
    // Test that snapshots and updates are routed correctly
    std::string snapshotJson = R"({
        "lastUpdateId": 1027024,
        "symbol": "TESTCOIN",
        "bids": [["1.0", "100.0"]],
        "asks": [["1.1", "100.0"]]
    })";
    
    std::string updateJson = R"({
        "s": "TESTCOIN",
        "U": 157,
        "u": 160,
        "b": [["1.05", "150.0"]],
        "a": []
    })";
    
    // Process snapshot first
    auto result = processor.processEvent(snapshotJson);
    assert(result == ProcessingResult::SUCCESS);
    assert(manager.getBestBid("TESTCOIN") == doubleToPrice(1.0));
    
    // Process update
    result = processor.processEvent(updateJson);
    assert(result == ProcessingResult::SUCCESS);
    assert(manager.getBestBid("TESTCOIN") == doubleToPrice(1.05));
    
    std::cout << "Event routing tests passed" << std::endl;
}

void runEventProcessorTests() {
    std::cout << "=== Event Processor Tests ===" << std::endl;
    
    testBasicEventProcessing();
    testUpdateEventProcessing();
    testBatchProcessing();
    testErrorHandling();
    testStrictValidation();
    testErrorCallback();
    testStatisticsTracking();
    testEventRouting();
    
    std::cout << "All event processor tests passed!" << std::endl;
}