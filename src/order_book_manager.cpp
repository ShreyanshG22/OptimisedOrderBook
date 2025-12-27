#include "order_book_manager.h"
#include "constants.h"
#include <algorithm>

namespace OrderBook {

OrderBookManager::OrderBookManager(size_t poolChunkSize, size_t poolAlignment)
    : memoryPool_(poolChunkSize, poolAlignment) {
}

OrderBookManager::~OrderBookManager() {
    clear();
}

bool OrderBookManager::processSnapshot(const Symbol& symbol,
                                     const std::vector<PriceLevel>& bids,
                                     const std::vector<PriceLevel>& asks) {
    // Validate symbol
    if (!OrderBookValidation::isValidSymbol(symbol)) {
        return false;
    }

    // Validate price level arrays
    if (!OrderBookValidation::isValidPriceLevelArray(bids) || !OrderBookValidation::isValidPriceLevelArray(asks)) {
        return false;
    }

    // Check system capacity
    if (getSymbolCount() >= MAX_SYMBOLS && !hasSymbol(symbol)) {
        return false;
    }

    PricePointBook* orderBook = getOrCreateOrderBook(symbol);
    if (!orderBook) {
        return false;
    }

    // Store backup for rollback in case of failure
    PricePointBook backup = *orderBook;
    bool rollbackNeeded = false;

    try {
        // Clear existing data for fresh snapshot
        orderBook->clear();

        // Process bid levels with exception safety
        for (const auto& bid : bids) {
            if (bid.isValid() && !bid.isEmpty()) {
                if (!orderBook->updateBid(bid.price, bid.quantity)) {
                    rollbackNeeded = true;
                    break;
                }
            }
        }

        // Process ask levels if bids were successful
        if (!rollbackNeeded) {
            for (const auto& ask : asks) {
                if (ask.isValid() && !ask.isEmpty()) {
                    if (!orderBook->updateAsk(ask.price, ask.quantity)) {
                        rollbackNeeded = true;
                        break;
                    }
                }
            }
        }

        // Rollback on failure
        if (rollbackNeeded) {
            *orderBook = backup;
            return false;
        }

        return true;
    } catch (const std::exception&) {
        // Rollback on exception
        *orderBook = backup;
        return false;
    }
}

bool OrderBookManager::processUpdate(const Symbol& symbol,
                                   const std::vector<PriceLevel>& bids,
                                   const std::vector<PriceLevel>& asks) {
    // Validate symbol
    if (!OrderBookValidation::isValidSymbol(symbol)) {
        return false;
    }

    // Validate price level arrays
    if (!OrderBookValidation::isValidPriceLevelArray(bids) || !OrderBookValidation::isValidPriceLevelArray(asks)) {
        return false;
    }

    PricePointBook* orderBook = getOrCreateOrderBook(symbol);
    if (!orderBook) {
        return false;
    }

    // Store backup for rollback in case of failure
    PricePointBook backup = *orderBook;
    bool rollbackNeeded = false;

    try {
        // Process bid updates with exception safety
        for (const auto& bid : bids) {
            if (bid.isValid()) {
                if (!orderBook->updateBid(bid.price, bid.quantity)) {
                    rollbackNeeded = true;
                    break;
                }
            }
        }

        // Process ask updates if bids were successful
        if (!rollbackNeeded) {
            for (const auto& ask : asks) {
                if (ask.isValid()) {
                    if (!orderBook->updateAsk(ask.price, ask.quantity)) {
                        rollbackNeeded = true;
                        break;
                    }
                }
            }
        }

        // Rollback on failure
        if (rollbackNeeded) {
            *orderBook = backup;
            return false;
        }

        return true;
    } catch (const std::exception&) {
        // Rollback on exception
        *orderBook = backup;
        return false;
    }
}

Price OrderBookManager::getBestBid(const Symbol& symbol) const {
    // Validate symbol
    if (!OrderBookValidation::isValidSymbol(symbol)) {
        return INVALID_PRICE;
    }

    const PricePointBook* orderBook = getOrderBook(symbol);
    if (!orderBook) {
        return INVALID_PRICE;
    }
    return orderBook->getBestBid();
}

Price OrderBookManager::getBestAsk(const Symbol& symbol) const {
    // Validate symbol
    if (!OrderBookValidation::isValidSymbol(symbol)) {
        return INVALID_PRICE;
    }

    const PricePointBook* orderBook = getOrderBook(symbol);
    if (!orderBook) {
        return INVALID_PRICE;
    }
    return orderBook->getBestAsk();
}

std::optional<PriceLevel> OrderBookManager::getBestBidLevel(const Symbol& symbol) const {
    // Validate symbol
    if (!OrderBookValidation::isValidSymbol(symbol)) {
        return std::nullopt;
    }

    const PricePointBook* orderBook = getOrderBook(symbol);
    if (!orderBook) {
        return std::nullopt;
    }
    return orderBook->getBestBidLevel();
}

std::optional<PriceLevel> OrderBookManager::getBestAskLevel(const Symbol& symbol) const {
    // Validate symbol
    if (!OrderBookValidation::isValidSymbol(symbol)) {
        return std::nullopt;
    }

    const PricePointBook* orderBook = getOrderBook(symbol);
    if (!orderBook) {
        return std::nullopt;
    }
    return orderBook->getBestAskLevel();
}

bool OrderBookManager::hasSymbol(const Symbol& symbol) const {
    // Validate symbol
    if (!OrderBookValidation::isValidSymbol(symbol)) {
        return false;
    }

    std::shared_lock<std::shared_mutex> lock(mutex_);
    return orderBooks_.find(symbol) != orderBooks_.end();
}

size_t OrderBookManager::getSymbolCount() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    return orderBooks_.size();
}

bool OrderBookManager::removeSymbol(const Symbol& symbol) {
    // Validate symbol
    if (!OrderBookValidation::isValidSymbol(symbol)) {
        return false;
    }

    std::unique_lock<std::shared_mutex> lock(mutex_);
    auto it = orderBooks_.find(symbol);
    if (it != orderBooks_.end()) {
        orderBooks_.erase(it);
        return true;
    }
    return false;
}

void OrderBookManager::clear() {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    orderBooks_.clear();
    memoryPool_.reset();
}

PricePointBook* OrderBookManager::getOrCreateOrderBook(const Symbol& symbol) {
    // First try to get existing order book with shared lock
    {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        auto it = orderBooks_.find(symbol);
        if (it != orderBooks_.end()) {
            return it->second.get();
        }
    }

    // Need to create new order book with exclusive lock
    std::unique_lock<std::shared_mutex> lock(mutex_);
    
    // Double-check pattern - another thread might have created it
    auto it = orderBooks_.find(symbol);
    if (it != orderBooks_.end()) {
        return it->second.get();
    }

    // Check memory pressure before creating new order book
    if (isMemoryPressureHigh()) {
        if (!handleMemoryPressure(sizeof(PricePointBook))) {
            return nullptr; // Could not free enough memory
        }
    }

    // Create new order book with exception safety
    try {
        auto orderBook = std::make_unique<PricePointBook>();
        PricePointBook* ptr = orderBook.get();
        orderBooks_[symbol] = std::move(orderBook);
        return ptr;
    } catch (const std::bad_alloc&) {
        // Try to handle memory pressure and retry once
        if (handleMemoryPressure(sizeof(PricePointBook))) {
            try {
                auto orderBook = std::make_unique<PricePointBook>();
                PricePointBook* ptr = orderBook.get();
                orderBooks_[symbol] = std::move(orderBook);
                return ptr;
            } catch (const std::exception&) {
                return nullptr;
            }
        }
        return nullptr;
    } catch (const std::exception&) {
        return nullptr;
    }
}

const PricePointBook* OrderBookManager::getOrderBook(const Symbol& symbol) const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    auto it = orderBooks_.find(symbol);
    if (it != orderBooks_.end()) {
        return it->second.get();
    }
    return nullptr;
}

bool OrderBookManager::isValidSymbol(const Symbol& symbol) const {
    return OrderBookValidation::isValidSymbol(symbol);
}

bool OrderBookManager::handleMemoryPressure(size_t requiredSpace) {
    // Simple LRU-like strategy: remove symbols with empty order books first
    std::vector<Symbol> symbolsToRemove;
    
    for (const auto& pair : orderBooks_) {
        const auto& orderBook = pair.second;
        if (orderBook->bidEmpty() && orderBook->askEmpty()) {
            symbolsToRemove.push_back(pair.first);
        }
    }
    
    // Remove empty order books
    for (const auto& symbol : symbolsToRemove) {
        orderBooks_.erase(symbol);
    }
    
    // If still under pressure, remove oldest symbols (simple approach)
    if (isMemoryPressureHigh() && orderBooks_.size() > MAX_SYMBOLS / 2) {
        size_t toRemove = orderBooks_.size() / 4; // Remove 25% of symbols
        auto it = orderBooks_.begin();
        for (size_t i = 0; i < toRemove && it != orderBooks_.end(); ++i) {
            it = orderBooks_.erase(it);
        }
    }
    
    return !isMemoryPressureHigh();
}

bool OrderBookManager::isMemoryPressureHigh() const {
    // Simple heuristic: consider memory pressure high if we have too many symbols
    return orderBooks_.size() >= MAX_SYMBOLS * 0.9;
}

} // namespace OrderBook