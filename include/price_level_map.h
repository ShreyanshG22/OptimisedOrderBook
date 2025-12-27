#pragma once

#include <map>
#include <optional>
#include "types.h"

namespace OrderBook {

/**
 * PriceLevelMap manages ordered price levels for one side of an order book.
 * Uses std::map for automatic price ordering with efficient insertion, update, and removal.
 * Maintains cached iterator to best price for O(1) access.
 */
class PriceLevelMap {
public:
    using PriceLevels = std::map<Price, Quantity>;
    using Iterator = PriceLevels::iterator;
    using ConstIterator = PriceLevels::const_iterator;

    /**
     * Constructor
     * @param side The order book side (BID or ASK) for proper ordering
     */
    explicit PriceLevelMap(Side side);

    /**
     * Copy constructor
     */
    PriceLevelMap(const PriceLevelMap& other);

    /**
     * Assignment operator
     */
    PriceLevelMap& operator=(const PriceLevelMap& other);

    /**
     * Destructor
     */
    ~PriceLevelMap() = default;

    /**
     * Insert or update a price level
     * @param price The price level to insert/update
     * @param quantity The quantity at this price level
     * @return true if operation was successful
     */
    bool insert(Price price, Quantity quantity);

    /**
     * Update an existing price level
     * @param price The price level to update
     * @param quantity The new quantity at this price level
     * @return true if price level existed and was updated
     */
    bool update(Price price, Quantity quantity);

    /**
     * Remove a price level (typically when quantity becomes zero)
     * @param price The price level to remove
     * @return true if price level existed and was removed
     */
    bool remove(Price price);

    /**
     * Get the best price (highest for bids, lowest for asks)
     * @return The best price, or INVALID_PRICE if no levels exist
     */
    Price getBest() const;

    /**
     * Get the best price level (price and quantity)
     * @return Optional price level, empty if no levels exist
     */
    std::optional<PriceLevel> getBestLevel() const;

    /**
     * Check if the map is empty
     * @return true if no price levels exist
     */
    bool empty() const;

    /**
     * Get the number of price levels
     * @return Number of active price levels
     */
    size_t size() const;

    /**
     * Clear all price levels
     */
    void clear();

    /**
     * Get iterator to beginning (best price for the side)
     */
    ConstIterator begin() const;

    /**
     * Get iterator to end
     */
    ConstIterator end() const;

private:
    PriceLevels levels_;        // Map storing price -> quantity
    Side side_;                 // Order book side for proper ordering
    mutable bool bestCacheValid_;  // Cache validity flag
    mutable Price bestPrice_;   // Cached best price for O(1) access
    mutable ConstIterator bestIterator_;  // Cached iterator to best price level

    /**
     * Update the best price cache and iterator
     */
    void updateBestCache() const;

    /**
     * Invalidate the best price cache
     */
    void invalidateBestCache();

    /**
     * Get the best iterator based on side (begin for ASK, rbegin for BID)
     */
    ConstIterator getBestIterator() const;

    /**
     * Check if the cached iterator is still valid
     */
    bool isBestIteratorValid() const;
};

} // namespace OrderBook