#pragma once

#include "order_book.h"
#include "memory_pool.h"
#include "types.h"
#include <unordered_map>
#include <memory>
#include <shared_mutex>
#include <vector>

namespace OrderBook {

/**
 * OrderBookManager coordinates multiple PricePointBook instances for different symbols.
 * Provides thread-safe access and efficient memory management using custom memory pools.
 */
class OrderBookManager {
public:
    /**
     * Constructor with configurable memory pool settings
     * @param poolChunkSize Size of memory pool chunks
     * @param poolAlignment Memory alignment for allocations
     */
    explicit OrderBookManager(size_t poolChunkSize = MEMORY_POOL_CHUNK_SIZE,
                             size_t poolAlignment = MEMORY_POOL_ALIGNMENT);

    /**
     * Destructor - cleans up all order books and memory
     */
    ~OrderBookManager();

    // Non-copyable and non-movable for safety
    OrderBookManager(const OrderBookManager&) = delete;
    OrderBookManager& operator=(const OrderBookManager&) = delete;
    OrderBookManager(OrderBookManager&&) = delete;
    OrderBookManager& operator=(OrderBookManager&&) = delete;

    /**
     * Process a snapshot event to initialize an order book
     * @param symbol The trading symbol
     * @param bids Array of bid price levels
     * @param asks Array of ask price levels
     * @return true if snapshot was processed successfully
     * @throws std::invalid_argument if input validation fails
     * @throws std::runtime_error if processing fails
     */
    bool processSnapshot(const Symbol& symbol, 
                        const std::vector<PriceLevel>& bids,
                        const std::vector<PriceLevel>& asks);

    /**
     * Process a differential update event
     * @param symbol The trading symbol
     * @param bids Array of bid price level updates
     * @param asks Array of ask price level updates
     * @return true if update was processed successfully
     * @throws std::invalid_argument if input validation fails
     * @throws std::runtime_error if processing fails
     */
    bool processUpdate(const Symbol& symbol,
                      const std::vector<PriceLevel>& bids,
                      const std::vector<PriceLevel>& asks);

    /**
     * Get the best bid price for a symbol
     * @param symbol The trading symbol
     * @return The best bid price, or INVALID_PRICE if symbol not found or no bids
     */
    Price getBestBid(const Symbol& symbol) const;

    /**
     * Get the best ask price for a symbol
     * @param symbol The trading symbol
     * @return The best ask price, or INVALID_PRICE if symbol not found or no asks
     */
    Price getBestAsk(const Symbol& symbol) const;

    /**
     * Get the best bid price level for a symbol
     * @param symbol The trading symbol
     * @return Optional price level, empty if symbol not found or no bids
     */
    std::optional<PriceLevel> getBestBidLevel(const Symbol& symbol) const;

    /**
     * Get the best ask price level for a symbol
     * @param symbol The trading symbol
     * @return Optional price level, empty if symbol not found or no asks
     */
    std::optional<PriceLevel> getBestAskLevel(const Symbol& symbol) const;

    /**
     * Check if a symbol exists in the manager
     * @param symbol The trading symbol to check
     * @return true if symbol has an associated order book
     */
    bool hasSymbol(const Symbol& symbol) const;

    /**
     * Get the number of managed symbols
     * @return Number of symbols with active order books
     */
    size_t getSymbolCount() const;

    /**
     * Remove an order book for a symbol
     * @param symbol The trading symbol to remove
     * @return true if symbol existed and was removed
     */
    bool removeSymbol(const Symbol& symbol);

    /**
     * Clear all order books and reset memory pool
     */
    void clear();

private:
    using OrderBookPtr = std::unique_ptr<PricePointBook>;
    using OrderBookMap = std::unordered_map<Symbol, OrderBookPtr>;

    // Thread-safe symbol to order book mapping
    OrderBookMap orderBooks_;
    mutable std::shared_mutex mutex_;  // Reader-writer lock for concurrent access

    // Memory management
    MemoryPool memoryPool_;

    /**
     * Get or create an order book for a symbol (thread-safe)
     * @param symbol The trading symbol
     * @return Pointer to order book, or nullptr if creation failed
     */
    PricePointBook* getOrCreateOrderBook(const Symbol& symbol);

    /**
     * Get an existing order book for a symbol (thread-safe, read-only)
     * @param symbol The trading symbol
     * @return Pointer to order book, or nullptr if not found
     */
    const PricePointBook* getOrderBook(const Symbol& symbol) const;

    /**
     * Validate symbol format
     * @param symbol The symbol to validate
     * @return true if symbol is valid
     */
    bool isValidSymbol(const Symbol& symbol) const;

    /**
     * Handle memory pressure by removing least recently used symbols
     * @param requiredSpace Minimum space needed
     * @return true if sufficient space was freed
     */
    bool handleMemoryPressure(size_t requiredSpace);

    /**
     * Check if system is under memory pressure
     * @return true if memory usage is high
     */
    bool isMemoryPressureHigh() const;
};

} // namespace OrderBook