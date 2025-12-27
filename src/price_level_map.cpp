#include "price_level_map.h"
#include "constants.h"
#include <algorithm>

namespace OrderBook {

PriceLevelMap::PriceLevelMap(Side side) 
    : side_(side), bestCacheValid_(false), bestPrice_(INVALID_PRICE), bestIterator_(levels_.end()) {
}

PriceLevelMap::PriceLevelMap(const PriceLevelMap& other)
    : levels_(other.levels_), side_(other.side_), bestCacheValid_(false), 
      bestPrice_(INVALID_PRICE), bestIterator_(levels_.end()) {
    // Invalidate cache after copy to ensure consistency
}

PriceLevelMap& PriceLevelMap::operator=(const PriceLevelMap& other) {
    if (this != &other) {
        levels_ = other.levels_;
        side_ = other.side_;
        invalidateBestCache(); // Invalidate cache after assignment
    }
    return *this;
}

bool PriceLevelMap::insert(Price price, Quantity quantity) {
    // Validate price and quantity
    if (!OrderBookValidation::isValidPrice(price) || !OrderBookValidation::isValidQuantity(quantity)) {
        return false;
    }

    // Check size limit
    if (quantity > ZERO_QUANTITY && levels_.size() >= MAX_PRICE_LEVELS) {
        // Only allow if price level already exists
        if (levels_.find(price) == levels_.end()) {
            return false;
        }
    }

    // If quantity is zero, remove the price level
    if (quantity == ZERO_QUANTITY) {
        return remove(price);
    }

    // Insert or update the price level
    levels_[price] = quantity;
    invalidateBestCache();
    return true;
}

bool PriceLevelMap::update(Price price, Quantity quantity) {
    // Validate price and quantity
    if (!OrderBookValidation::isValidPrice(price) || !OrderBookValidation::isValidQuantity(quantity)) {
        return false;
    }

    auto it = levels_.find(price);
    if (it == levels_.end()) {
        return false; // Price level doesn't exist
    }

    // If quantity is zero, remove the price level
    if (quantity == ZERO_QUANTITY) {
        return remove(price);
    }

    // Update the existing price level
    it->second = quantity;
    invalidateBestCache();
    return true;
}

bool PriceLevelMap::remove(Price price) {
    // Validate price
    if (!OrderBookValidation::isValidPrice(price)) {
        return false;
    }

    auto it = levels_.find(price);
    if (it == levels_.end()) {
        return false; // Price level doesn't exist
    }

    levels_.erase(it);
    invalidateBestCache();
    return true;
}

Price PriceLevelMap::getBest() const {
    if (!bestCacheValid_) {
        updateBestCache();
    }
    return bestPrice_;
}

std::optional<PriceLevel> PriceLevelMap::getBestLevel() const {
    if (levels_.empty()) {
        return std::nullopt;
    }

    // Use cached iterator if valid, otherwise update cache
    if (!bestCacheValid_) {
        updateBestCache();
    }

    if (isBestIteratorValid()) {
        return PriceLevel(bestIterator_->first, bestIterator_->second);
    }
    
    return std::nullopt;
}

bool PriceLevelMap::empty() const {
    return levels_.empty();
}

size_t PriceLevelMap::size() const {
    return levels_.size();
}

void PriceLevelMap::clear() {
    levels_.clear();
    invalidateBestCache();
}

PriceLevelMap::ConstIterator PriceLevelMap::begin() const {
    return levels_.begin();
}

PriceLevelMap::ConstIterator PriceLevelMap::end() const {
    return levels_.end();
}

void PriceLevelMap::updateBestCache() const {
    if (levels_.empty()) {
        bestPrice_ = INVALID_PRICE;
        bestIterator_ = levels_.end();
    } else {
        bestIterator_ = getBestIterator();
        if (bestIterator_ != levels_.end()) {
            bestPrice_ = bestIterator_->first;
        } else {
            bestPrice_ = INVALID_PRICE;
        }
    }
    bestCacheValid_ = true;
}

void PriceLevelMap::invalidateBestCache() {
    bestCacheValid_ = false;
    bestIterator_ = levels_.end();
}

PriceLevelMap::ConstIterator PriceLevelMap::getBestIterator() const {
    if (levels_.empty()) {
        return levels_.end();
    }

    // For ASK side: lowest price (begin)
    // For BID side: highest price (rbegin, but we need to convert to regular iterator)
    if (side_ == Side::ASK) {
        return levels_.begin();
    } else {
        // For BID side, we want the highest price (last element)
        return std::prev(levels_.end());
    }
}

} // namespace OrderBook

bool OrderBook::PriceLevelMap::isBestIteratorValid() const {
    return bestIterator_ != levels_.end() && 
           levels_.find(bestIterator_->first) != levels_.end();
}