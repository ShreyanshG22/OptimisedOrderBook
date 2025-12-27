#pragma once

#include "price_level_map.h"
#include "types.h"
#include <optional>

namespace OrderBook {

/**
 * PricePointBook manages bid and ask sides for a single trading symbol.
 * Provides efficient price level updates and constant-time best price access.
 */
class PricePointBook {
public:
    /**
     * Constructor - initializes empty bid and ask sides
     */
    PricePointBook();

    /**
     * Copy constructor for rollback support
     */
    PricePointBook(const PricePointBook& other);

    /**
     * Assignment operator for rollback support
     */
    PricePointBook& operator=(const PricePointBook& other);

    /**
     * Destructor
     */
    ~PricePointBook() = default;

    /**
     * Update a bid price level
     * @param price The bid price to update
     * @param quantity The quantity at this price level (0 to remove)
     * @return true if operation was successful
     */
    bool updateBid(Price price, Quantity quantity);

    /**
     * Update an ask price level
     * @param price The ask price to update
     * @param quantity The quantity at this price level (0 to remove)
     * @return true if operation was successful
     */
    bool updateAsk(Price price, Quantity quantity);

    /**
     * Get the best bid price (highest bid)
     * @return The best bid price, or INVALID_PRICE if no bids exist
     */
    Price getBestBid() const;

    /**
     * Get the best ask price (lowest ask)
     * @return The best ask price, or INVALID_PRICE if no asks exist
     */
    Price getBestAsk() const;

    /**
     * Get the best bid price level (price and quantity)
     * @return Optional price level, empty if no bids exist
     */
    std::optional<PriceLevel> getBestBidLevel() const;

    /**
     * Get the best ask price level (price and quantity)
     * @return Optional price level, empty if no asks exist
     */
    std::optional<PriceLevel> getBestAskLevel() const;

    /**
     * Check if bid side is empty
     * @return true if no bid levels exist
     */
    bool bidEmpty() const;

    /**
     * Check if ask side is empty
     * @return true if no ask levels exist
     */
    bool askEmpty() const;

    /**
     * Get number of bid levels
     * @return Number of active bid levels
     */
    size_t bidSize() const;

    /**
     * Get number of ask levels
     * @return Number of active ask levels
     */
    size_t askSize() const;

    /**
     * Clear all bid and ask levels
     */
    void clear();

private:
    PriceLevelMap bidSide_;    // Bid side price levels (descending order)
    PriceLevelMap askSide_;    // Ask side price levels (ascending order)
};

} // namespace OrderBook