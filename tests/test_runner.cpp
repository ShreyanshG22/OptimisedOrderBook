#include <iostream>
#include <exception>

// Test function declarations
void runMemoryPoolTests();
void runPriceLevelMapTests();
void runOrderBookTests();
int runOrderBookManagerTests();
void runJsonParserTests();
void runEventProcessorTests();

int main() {
    std::cout << "=== Optimized Price Point Book Test Suite ===" << std::endl;
    
    int testsPassed = 0;
    int totalTests = 6;
    
    try {
        std::cout << "\n1. Memory Pool Tests:" << std::endl;
        runMemoryPoolTests();
        testsPassed++;
    } catch (const std::exception& e) {
        std::cerr << "Memory Pool tests failed: " << e.what() << std::endl;
    }
    
    try {
        std::cout << "\n2. PriceLevelMap Tests:" << std::endl;
        runPriceLevelMapTests();
        testsPassed++;
    } catch (const std::exception& e) {
        std::cerr << "PriceLevelMap tests failed: " << e.what() << std::endl;
    }
    
    try {
        std::cout << "\n3. PricePointBook Tests:" << std::endl;
        runOrderBookTests();
        testsPassed++;
    } catch (const std::exception& e) {
        std::cerr << "PricePointBook tests failed: " << e.what() << std::endl;
    }
    
    try {
        std::cout << "\n4. OrderBookManager Tests:" << std::endl;
        int result = runOrderBookManagerTests();
        if (result == 0) {
            testsPassed++;
        }
    } catch (const std::exception& e) {
        std::cerr << "OrderBookManager tests failed: " << e.what() << std::endl;
    }
    
    try {
        std::cout << "\n5. JSON Parser Tests:" << std::endl;
        runJsonParserTests();
        testsPassed++;
    } catch (const std::exception& e) {
        std::cerr << "JSON Parser tests failed: " << e.what() << std::endl;
    }
    
    try {
        std::cout << "\n6. Event Processor Tests:" << std::endl;
        runEventProcessorTests();
        testsPassed++;
    } catch (const std::exception& e) {
        std::cerr << "Event Processor tests failed: " << e.what() << std::endl;
    }
    
    std::cout << "\n=== Test Results ===" << std::endl;
    std::cout << "Tests passed: " << testsPassed << "/" << totalTests << std::endl;
    
    if (testsPassed == totalTests) {
        std::cout << "All tests passed!" << std::endl;
        return 0;
    } else {
        std::cout << "Some tests failed!" << std::endl;
        return 1;
    }
}