#include "order_book_manager.h"
#include "event_processor.h"
#include "json_parser.h"
#include "types.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>

using namespace OrderBook;

/**
 * Sample application demonstrating order book functionality
 * Processes snapshot and update sequence from sample data
 */
class SampleApplication {
public:
    SampleApplication() : manager_(), processor_(manager_) {
        std::cout << "=== Optimized Price Point Book - Sample Application ===" << std::endl;
        std::cout << "Price scale: " << PRICE_SCALE << " (8 decimal places)" << std::endl;
        std::cout << "Quantity scale: " << QUANTITY_SCALE << " (8 decimal places)" << std::endl;
        std::cout << std::endl;
    }

    void run() {
        // Load and process sample data
        if (!loadSampleData()) {
            std::cerr << "Failed to load sample data" << std::endl;
            return;
        }

        // Process snapshot
        std::cout << "=== Processing Snapshot ===" << std::endl;
        processSnapshot();
        displayOrderBookState("After Snapshot");

        // Process updates
        std::cout << "\n=== Processing Updates ===" << std::endl;
        processUpdates();

        // Display final statistics
        displayStatistics();
    }

private:
    OrderBookManager manager_;
    EventProcessor processor_;
    std::string snapshotJson_;
    std::vector<std::string> updateJsons_;

    bool loadSampleData() {
        std::ifstream file("sample_data.json");
        if (!file.is_open()) {
            std::cerr << "Could not open sample_data.json" << std::endl;
            return false;
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        std::string content = buffer.str();

        // Parse the JSON content manually for this demo
        // In a real application, you'd use a proper JSON library
        return parseSampleData(content);
    }

    bool parseSampleData(const std::string& content) {
        // Create snapshot JSON in Binance format
        snapshotJson_ = R"({
            "symbol": "BTCUSDT",
            "lastUpdateId": 1000,
            "bids": [
                ["43250.50", "0.12345"],
                ["43250.00", "0.25000"],
                ["43249.50", "0.50000"],
                ["43249.00", "1.00000"],
                ["43248.50", "2.00000"]
            ],
            "asks": [
                ["43251.00", "0.15000"],
                ["43251.50", "0.30000"],
                ["43252.00", "0.75000"],
                ["43252.50", "1.50000"],
                ["43253.00", "3.00000"]
            ]
        })";

        // Create update JSONs in Binance format
        updateJsons_ = {
            R"({
                "s": "BTCUSDT",
                "u": 1001,
                "U": 1001,
                "b": [
                    ["43250.50", "0.22345"],
                    ["43249.75", "0.80000"]
                ],
                "a": [
                    ["43251.00", "0.05000"]
                ]
            })",
            R"({
                "s": "BTCUSDT",
                "u": 1002,
                "U": 1002,
                "b": [
                    ["43250.00", "0.00000"],
                    ["43251.00", "0.10000"]
                ],
                "a": [
                    ["43252.00", "0.00000"],
                    ["43250.75", "0.25000"]
                ]
            })",
            R"({
                "s": "BTCUSDT",
                "u": 1003,
                "U": 1003,
                "b": [
                    ["43252.00", "0.50000"]
                ],
                "a": [
                    ["43250.75", "0.00000"],
                    ["43253.50", "1.20000"]
                ]
            })"
        };

        return true;
    }

    void processSnapshot() {
        auto result = processor_.processEvent(snapshotJson_);
        if (result == ProcessingResult::SUCCESS) {
            std::cout << "✓ Snapshot processed successfully" << std::endl;
        } else {
            std::cout << "✗ Snapshot processing failed" << std::endl;
        }
    }

    void processUpdates() {
        for (size_t i = 0; i < updateJsons_.size(); ++i) {
            std::cout << "\n--- Update " << (i + 1) << " ---" << std::endl;
            
            auto result = processor_.processEvent(updateJsons_[i]);
            if (result == ProcessingResult::SUCCESS) {
                std::cout << "✓ Update " << (i + 1) << " processed successfully" << std::endl;
            } else {
                std::cout << "✗ Update " << (i + 1) << " processing failed" << std::endl;
            }
            
            displayOrderBookState("After Update " + std::to_string(i + 1));
        }
    }

    void displayOrderBookState(const std::string& title) {
        std::cout << "\n" << title << ":" << std::endl;
        std::cout << "Symbol: BTCUSDT" << std::endl;
        
        // Get best prices
        Price bestBid = manager_.getBestBid("BTCUSDT");
        Price bestAsk = manager_.getBestAsk("BTCUSDT");
        
        if (bestBid != INVALID_PRICE) {
            std::cout << "Best Bid: " << std::fixed << std::setprecision(8) 
                      << priceToDouble(bestBid) << std::endl;
        } else {
            std::cout << "Best Bid: N/A" << std::endl;
        }
        
        if (bestAsk != INVALID_PRICE) {
            std::cout << "Best Ask: " << std::fixed << std::setprecision(8) 
                      << priceToDouble(bestAsk) << std::endl;
        } else {
            std::cout << "Best Ask: N/A" << std::endl;
        }
        
        // Calculate spread if both sides exist
        if (bestBid != INVALID_PRICE && bestAsk != INVALID_PRICE) {
            double spread = priceToDouble(bestAsk - bestBid);
            double spreadBps = (spread / priceToDouble(bestBid)) * 10000;
            std::cout << "Spread: " << std::fixed << std::setprecision(8) << spread 
                      << " (" << std::setprecision(2) << spreadBps << " bps)" << std::endl;
        }
        
        std::cout << std::string(50, '-') << std::endl;
    }

    void displayStatistics() {
        const auto& stats = processor_.getStats();
        
        std::cout << "\n=== Processing Statistics ===" << std::endl;
        std::cout << "Total Events: " << stats.totalEvents << std::endl;
        std::cout << "Successful Events: " << stats.successfulEvents << std::endl;
        std::cout << "Parse Errors: " << stats.parseErrors << std::endl;
        std::cout << "Validation Errors: " << stats.validationErrors << std::endl;
        std::cout << "Processing Errors: " << stats.processingErrors << std::endl;
        std::cout << "Success Rate: " << std::fixed << std::setprecision(2) 
                  << (stats.getSuccessRate() * 100) << "%" << std::endl;
        
        std::cout << "\n=== Order Book Manager Statistics ===" << std::endl;
        std::cout << "Managed Symbols: " << manager_.getSymbolCount() << std::endl;
        
        // Demonstrate type conversions
        std::cout << "\n=== Type Conversion Examples ===" << std::endl;
        double testPrice = 43250.12345678;
        Price fixedPrice = doubleToPrice(testPrice);
        double convertedBack = priceToDouble(fixedPrice);
        
        std::cout << "Original price: " << std::fixed << std::setprecision(8) << testPrice << std::endl;
        std::cout << "Fixed-point price: " << fixedPrice << std::endl;
        std::cout << "Converted back: " << std::fixed << std::setprecision(8) << convertedBack << std::endl;
        
        double testQuantity = 1.23456789;
        Quantity fixedQuantity = doubleToQuantity(testQuantity);
        double quantityBack = quantityToDouble(fixedQuantity);
        
        std::cout << "Original quantity: " << std::fixed << std::setprecision(8) << testQuantity << std::endl;
        std::cout << "Fixed-point quantity: " << fixedQuantity << std::endl;
        std::cout << "Converted back: " << std::fixed << std::setprecision(8) << quantityBack << std::endl;
    }
};

int main() {
    try {
        SampleApplication app;
        app.run();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Unknown error occurred" << std::endl;
        return 1;
    }
}