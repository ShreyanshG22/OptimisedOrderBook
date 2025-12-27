#include "json_parser.h"
#include <cassert>
#include <iostream>
#include <string>

using namespace OrderBook;

void testSnapshotParsing() {
    std::cout << "Testing snapshot parsing..." << std::endl;
    
    // Valid snapshot JSON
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
    
    auto event = JsonParser::parseSnapshot(snapshotJson);
    assert(event.has_value());
    assert(event->type == EventType::SNAPSHOT);
    assert(event->symbol == "BTCUSDT");
    assert(event->sequence == 1027024);
    assert(event->bids.size() == 2);
    assert(event->asks.size() == 2);
    
    // Check first bid
    assert(event->bids[0].price == doubleToPrice(4.0));
    assert(event->bids[0].quantity == doubleToQuantity(431.0));
    
    // Check first ask
    assert(event->asks[0].price == doubleToPrice(4.000002));
    assert(event->asks[0].quantity == doubleToQuantity(12.0));
    
    std::cout << "Snapshot parsing tests passed" << std::endl;
}

void testUpdateParsing() {
    std::cout << "Testing update parsing..." << std::endl;
    
    // Valid update JSON
    std::string updateJson = R"({
        "e": "depthUpdate",
        "E": 123456789,
        "s": "BNBBTC",
        "U": 157,
        "u": 160,
        "b": [
            ["0.0024", "10"],
            ["0.0025", "0"]
        ],
        "a": [
            ["0.0026", "100"]
        ]
    })";
    
    auto event = JsonParser::parseUpdate(updateJson);
    assert(event.has_value());
    assert(event->type == EventType::DIFF_UPDATE);
    assert(event->symbol == "BNBBTC");
    assert(event->sequence == 160);
    assert(event->bids.size() == 2);
    assert(event->asks.size() == 1);
    
    // Check bid with zero quantity (removal)
    assert(event->bids[1].price == doubleToPrice(0.0025));
    assert(event->bids[1].quantity == doubleToQuantity(0.0));
    
    std::cout << "Update parsing tests passed" << std::endl;
}

void testAutoEventTypeParsing() {
    std::cout << "Testing automatic event type detection..." << std::endl;
    
    // Snapshot should be detected automatically
    std::string snapshotJson = R"({
        "lastUpdateId": 1027024,
        "symbol": "BTCUSDT",
        "bids": [],
        "asks": []
    })";
    
    auto event = JsonParser::parseEvent(snapshotJson);
    assert(event.has_value());
    assert(event->type == EventType::SNAPSHOT);
    
    // Update should be detected automatically
    std::string updateJson = R"({
        "s": "BNBBTC",
        "U": 157,
        "u": 160,
        "b": [],
        "a": []
    })";
    
    event = JsonParser::parseEvent(updateJson);
    assert(event.has_value());
    assert(event->type == EventType::DIFF_UPDATE);
    
    std::cout << "Automatic event type detection tests passed" << std::endl;
}

void testMalformedJsonHandling() {
    std::cout << "Testing malformed JSON handling..." << std::endl;
    
    // Invalid JSON syntax
    std::string invalidJson = R"({
        "symbol": "BTCUSDT"
        "bids": [
    })";
    
    auto event = JsonParser::parseEvent(invalidJson);
    assert(!event.has_value());
    
    // Missing required fields
    std::string incompleteJson = R"({
        "symbol": "BTCUSDT"
    })";
    
    event = JsonParser::parseEvent(incompleteJson);
    assert(!event.has_value());
    
    // Invalid price format
    std::string invalidPriceJson = R"({
        "lastUpdateId": 1027024,
        "symbol": "BTCUSDT",
        "bids": [
            ["invalid_price", "431.00000000"]
        ],
        "asks": []
    })";
    
    event = JsonParser::parseSnapshot(invalidPriceJson);
    assert(event.has_value()); // Should parse but with empty bids due to invalid price
    assert(event->bids.empty());
    
    std::cout << "Malformed JSON handling tests passed" << std::endl;
}

void testEmptyArrays() {
    std::cout << "Testing empty arrays..." << std::endl;
    
    std::string emptyArraysJson = R"({
        "lastUpdateId": 1027024,
        "symbol": "BTCUSDT",
        "bids": [],
        "asks": []
    })";
    
    auto event = JsonParser::parseSnapshot(emptyArraysJson);
    assert(event.has_value());
    assert(event->bids.empty());
    assert(event->asks.empty());
    
    std::cout << "Empty arrays tests passed" << std::endl;
}

void testPriceLevelParsing() {
    std::cout << "Testing individual price level parsing..." << std::endl;
    
    // Test price level parsing through a complete event
    std::string testJson = R"({
        "lastUpdateId": 1027024,
        "symbol": "TESTCOIN",
        "bids": [
            ["1.23456789", "100.00000000"],
            ["0.00000001", "999999.99999999"],
            ["50000.0", "0.1"]
        ],
        "asks": []
    })";
    
    auto event = JsonParser::parseSnapshot(testJson);
    assert(event.has_value());
    assert(event->bids.size() == 3);
    
    // Check precision handling
    assert(event->bids[0].price == doubleToPrice(1.23456789));
    assert(event->bids[0].quantity == doubleToQuantity(100.0));
    
    assert(event->bids[1].price == doubleToPrice(0.00000001));
    assert(event->bids[1].quantity == doubleToQuantity(999999.99999999));
    
    std::cout << "Price level parsing tests passed" << std::endl;
}

void testJsonEdgeCases() {
    std::cout << "Testing edge cases..." << std::endl;
    
    // Very long symbol name
    std::string longSymbolJson = R"({
        "lastUpdateId": 1027024,
        "symbol": "VERYLONGSYMBOLNAMETHATEXCEEDSLIMITS",
        "bids": [],
        "asks": []
    })";
    
    auto event = JsonParser::parseSnapshot(longSymbolJson);
    assert(event.has_value()); // Should still parse, validation happens later
    
    // Zero sequence number
    std::string zeroSequenceJson = R"({
        "s": "BTCUSDT",
        "U": 0,
        "u": 0,
        "b": [],
        "a": []
    })";
    
    event = JsonParser::parseUpdate(zeroSequenceJson);
    assert(event.has_value());
    assert(event->sequence == 0);
    
    std::cout << "Edge cases tests passed" << std::endl;
}

void runJsonParserTests() {
    std::cout << "=== JSON Parser Tests ===" << std::endl;
    
    testSnapshotParsing();
    testUpdateParsing();
    testAutoEventTypeParsing();
    testMalformedJsonHandling();
    testEmptyArrays();
    testPriceLevelParsing();
    testJsonEdgeCases();
    
    std::cout << "All JSON parser tests passed!" << std::endl;
}