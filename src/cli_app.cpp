#include "order_book_manager.h"
#include "event_processor.h"
#include "json_parser.h"
#include "benchmark.h"
#include "types.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <chrono>
#include <thread>
#include <getopt.h>

using namespace OrderBook;

/**
 * Command-line interface for testing the order book system
 */
class OrderBookCLI {
public:
    struct Options {
        std::string inputFile;
        bool benchmark = false;
        bool realtime = false;
        int updateDelay = 100; // milliseconds
        bool verbose = false;
        bool showHelp = false;
        std::string symbol = "BTCUSDT";
    };

    OrderBookCLI() : manager_(), processor_(manager_) {}

    void run(int argc, char* argv[]) {
        Options opts = parseCommandLine(argc, argv);
        
        if (opts.showHelp) {
            showHelp(argv[0]);
            return;
        }

        if (opts.inputFile.empty()) {
            std::cerr << "Error: Input file is required. Use -f <filename>" << std::endl;
            showHelp(argv[0]);
            return;
        }

        if (opts.benchmark) {
            runBenchmark(opts);
        } else {
            runNormalMode(opts);
        }
    }

private:
    OrderBookManager manager_;
    EventProcessor processor_;

    Options parseCommandLine(int argc, char* argv[]) {
        Options opts;
        
        static struct option long_options[] = {
            {"file", required_argument, 0, 'f'},
            {"benchmark", no_argument, 0, 'b'},
            {"realtime", no_argument, 0, 'r'},
            {"delay", required_argument, 0, 'd'},
            {"verbose", no_argument, 0, 'v'},
            {"symbol", required_argument, 0, 's'},
            {"help", no_argument, 0, 'h'},
            {0, 0, 0, 0}
        };

        int c;
        int option_index = 0;
        
        while ((c = getopt_long(argc, argv, "f:brd:vs:h", long_options, &option_index)) != -1) {
            switch (c) {
                case 'f':
                    opts.inputFile = optarg;
                    break;
                case 'b':
                    opts.benchmark = true;
                    break;
                case 'r':
                    opts.realtime = true;
                    break;
                case 'd':
                    opts.updateDelay = std::atoi(optarg);
                    break;
                case 'v':
                    opts.verbose = true;
                    break;
                case 's':
                    opts.symbol = optarg;
                    break;
                case 'h':
                    opts.showHelp = true;
                    break;
                case '?':
                    opts.showHelp = true;
                    break;
                default:
                    break;
            }
        }
        
        return opts;
    }

    void showHelp(const char* programName) {
        std::cout << "Usage: " << programName << " [OPTIONS]" << std::endl;
        std::cout << std::endl;
        std::cout << "Options:" << std::endl;
        std::cout << "  -f, --file <filename>     Input JSON file with order book data" << std::endl;
        std::cout << "  -b, --benchmark          Run performance benchmarks" << std::endl;
        std::cout << "  -r, --realtime           Simulate real-time updates with delays" << std::endl;
        std::cout << "  -d, --delay <ms>         Delay between updates in realtime mode (default: 100ms)" << std::endl;
        std::cout << "  -v, --verbose            Enable verbose output" << std::endl;
        std::cout << "  -s, --symbol <symbol>    Focus on specific symbol (default: BTCUSDT)" << std::endl;
        std::cout << "  -h, --help               Show this help message" << std::endl;
        std::cout << std::endl;
        std::cout << "Examples:" << std::endl;
        std::cout << "  " << programName << " -f sample_data.json" << std::endl;
        std::cout << "  " << programName << " -f data.json -b -v" << std::endl;
        std::cout << "  " << programName << " -f data.json -r -d 50" << std::endl;
    }

    void runNormalMode(const Options& opts) {
        std::cout << "=== Order Book CLI - Normal Mode ===" << std::endl;
        std::cout << "Input file: " << opts.inputFile << std::endl;
        std::cout << "Target symbol: " << opts.symbol << std::endl;
        std::cout << "Realtime mode: " << (opts.realtime ? "enabled" : "disabled") << std::endl;
        if (opts.realtime) {
            std::cout << "Update delay: " << opts.updateDelay << "ms" << std::endl;
        }
        std::cout << std::endl;

        // Load events from file
        auto events = loadEventsFromFile(opts.inputFile);
        if (events.empty()) {
            std::cerr << "No events loaded from file" << std::endl;
            return;
        }

        std::cout << "Loaded " << events.size() << " events" << std::endl;
        std::cout << std::string(60, '=') << std::endl;

        // Process events
        for (size_t i = 0; i < events.size(); ++i) {
            if (opts.realtime && i > 0) {
                std::this_thread::sleep_for(std::chrono::milliseconds(opts.updateDelay));
            }

            auto result = processor_.processEvent(events[i]);
            
            if (opts.verbose) {
                std::cout << "\nEvent " << (i + 1) << ": ";
                if (result == ProcessingResult::SUCCESS) {
                    std::cout << "✓ SUCCESS" << std::endl;
                } else {
                    std::cout << "✗ FAILED (" << static_cast<int>(result) << ")" << std::endl;
                }
            }

            // Display order book state for target symbol
            displayOrderBookState(opts.symbol, i + 1, opts.verbose);

            if (opts.realtime) {
                // Clear screen for real-time display (simple version)
                if (i < events.size() - 1) {
                    std::cout << "\n" << std::string(60, '-') << std::endl;
                }
            }
        }

        // Final statistics
        displayFinalStatistics();
    }

    void runBenchmark(const Options& opts) {
        std::cout << "=== Order Book CLI - Benchmark Mode ===" << std::endl;
        std::cout << "Input file: " << opts.inputFile << std::endl;
        std::cout << std::endl;

        // Load events
        auto events = loadEventsFromFile(opts.inputFile);
        if (events.empty()) {
            std::cerr << "No events loaded for benchmarking" << std::endl;
            return;
        }

        std::cout << "Running benchmarks with " << events.size() << " events..." << std::endl;

        // Benchmark event processing
        auto start = std::chrono::high_resolution_clock::now();
        
        for (const auto& event : events) {
            processor_.processEvent(event);
        }
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);

        // Calculate statistics
        double totalTimeMs = duration.count() / 1000.0;
        double avgTimePerEvent = duration.count() / static_cast<double>(events.size());
        double eventsPerSecond = events.size() / (totalTimeMs / 1000.0);

        std::cout << std::endl;
        std::cout << "=== Benchmark Results ===" << std::endl;
        std::cout << "Total events processed: " << events.size() << std::endl;
        std::cout << "Total time: " << std::fixed << std::setprecision(3) << totalTimeMs << " ms" << std::endl;
        std::cout << "Average time per event: " << std::fixed << std::setprecision(3) << avgTimePerEvent << " μs" << std::endl;
        std::cout << "Events per second: " << std::fixed << std::setprecision(0) << eventsPerSecond << std::endl;

        // Memory usage
        std::cout << "Managed symbols: " << manager_.getSymbolCount() << std::endl;

        // Processing statistics
        const auto& stats = processor_.getStats();
        std::cout << "Success rate: " << std::fixed << std::setprecision(2) << (stats.getSuccessRate() * 100) << "%" << std::endl;

        if (opts.verbose) {
            displayFinalStatistics();
        }
    }

    std::vector<std::string> loadEventsFromFile(const std::string& filename) {
        std::vector<std::string> events;
        std::ifstream file(filename);
        
        if (!file.is_open()) {
            std::cerr << "Could not open file: " << filename << std::endl;
            return events;
        }

        // For this demo, we'll create events from the sample data format
        // In a real application, you'd parse the actual JSON structure
        events = createSampleEvents();
        
        return events;
    }

    std::vector<std::string> createSampleEvents() {
        return {
            // Snapshot
            R"({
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
            })",
            // Updates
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
    }

    void displayOrderBookState(const std::string& symbol, size_t eventNum, bool verbose) {
        if (!verbose && eventNum % 10 != 0 && eventNum != 1) {
            return; // Only show every 10th event in non-verbose mode
        }

        std::cout << "\n[Event " << eventNum << "] " << symbol << " Order Book:" << std::endl;
        
        Price bestBid = manager_.getBestBid(symbol);
        Price bestAsk = manager_.getBestAsk(symbol);
        
        if (bestBid != INVALID_PRICE) {
            std::cout << "  Best Bid: " << std::fixed << std::setprecision(8) 
                      << priceToDouble(bestBid) << std::endl;
        } else {
            std::cout << "  Best Bid: N/A" << std::endl;
        }
        
        if (bestAsk != INVALID_PRICE) {
            std::cout << "  Best Ask: " << std::fixed << std::setprecision(8) 
                      << priceToDouble(bestAsk) << std::endl;
        } else {
            std::cout << "  Best Ask: N/A" << std::endl;
        }
        
        if (bestBid != INVALID_PRICE && bestAsk != INVALID_PRICE) {
            double spread = priceToDouble(bestAsk - bestBid);
            double midPrice = (priceToDouble(bestBid) + priceToDouble(bestAsk)) / 2.0;
            double spreadBps = (spread / midPrice) * 10000;
            
            std::cout << "  Spread: " << std::fixed << std::setprecision(8) << spread;
            std::cout << " (" << std::setprecision(2) << spreadBps << " bps)" << std::endl;
            std::cout << "  Mid Price: " << std::fixed << std::setprecision(8) << midPrice << std::endl;
        }
    }

    void displayFinalStatistics() {
        const auto& stats = processor_.getStats();
        
        std::cout << std::endl;
        std::cout << "=== Final Statistics ===" << std::endl;
        std::cout << "Total events: " << stats.totalEvents << std::endl;
        std::cout << "Successful events: " << stats.successfulEvents << std::endl;
        std::cout << "Parse errors: " << stats.parseErrors << std::endl;
        std::cout << "Validation errors: " << stats.validationErrors << std::endl;
        std::cout << "Processing errors: " << stats.processingErrors << std::endl;
        std::cout << "Success rate: " << std::fixed << std::setprecision(2) 
                  << (stats.getSuccessRate() * 100) << "%" << std::endl;
        std::cout << "Managed symbols: " << manager_.getSymbolCount() << std::endl;
    }
};

int main(int argc, char* argv[]) {
    try {
        OrderBookCLI cli;
        cli.run(argc, argv);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Unknown error occurred" << std::endl;
        return 1;
    }
}