#include "order_book.h"
#include "constants.h"

namespace OrderBook {

PricePointBook::PricePointBook() 
    : bidSide_(Side::BID), askSide_(Side::ASK) {
}

PricePointBook::PricePointBook(const PricePointBook& other)
    : bidSide_(other.bidSide_), askSide_(other.askSide_) {
}

PricePointBook& PricePointBook::operator=(const PricePointBook& other) {
    if (this != &other) {
        bidSide_ = other.bidSide_;
        askSide_ = other.askSide_;
    }
    return *this;
}

bool PricePointBook::updateBid(Price price, Quantity quantity) {
    // Validate price and quantity
    if (!OrderBookValidation::isValidPrice(price) || !OrderBookValidation::isValidQuantity(quantity)) {
        return false;
    }

    // Check price levels limit
    if (quantity > ZERO_QUANTITY && bidSide_.size() >= MAX_PRICE_LEVELS) {
        // Only allow if price level already exists
        if (bidSide_.getBest() == INVALID_PRICE || bidSide_.size() == 0) {
            return false;
        }
    }

    // Quantity-based logic: 0 removes, positive adds/updates
    if (quantity == ZERO_QUANTITY) {
        return bidSide_.remove(price);
    } else {
        return bidSide_.insert(price, quantity);
    }
}

bool PricePointBook::updateAsk(Price price, Quantity quantity) {
    // Validate price and quantity
    if (!OrderBookValidation::isValidPrice(price) || !OrderBookValidation::isValidQuantity(quantity)) {
        return false;
    }

    // Check price levels limit
    if (quantity > ZERO_QUANTITY && askSide_.size() >= MAX_PRICE_LEVELS) {
        // Only allow if price level already exists
        if (askSide_.getBest() == INVALID_PRICE || askSide_.size() == 0) {
            return false;
        }
    }

    // Quantity-based logic: 0 removes, positive adds/updates
    if (quantity == ZERO_QUANTITY) {
        return askSide_.remove(price);
    } else {
        return askSide_.insert(price, quantity);
    }
}

Price PricePointBook::getBestBid() const {
    return bidSide_.getBest();
}

Price PricePointBook::getBestAsk() const {
    return askSide_.getBest();
}

std::optional<PriceLevel> PricePointBook::getBestBidLevel() const {
    return bidSide_.getBestLevel();
}

std::optional<PriceLevel> PricePointBook::getBestAskLevel() const {
    return askSide_.getBestLevel();
}

bool PricePointBook::bidEmpty() const {
    return bidSide_.empty();
}

bool PricePointBook::askEmpty() const {
    return askSide_.empty();
}

size_t PricePointBook::bidSize() const {
    return bidSide_.size();
}

size_t PricePointBook::askSize() const {
    return askSide_.size();
}

void PricePointBook::clear() {
    bidSide_.clear();
    askSide_.clear();
}

} // namespace OrderBook