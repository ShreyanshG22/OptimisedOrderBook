#pragma once

#include <cstddef>
#include <limits>
#include "types.h"

namespace OrderBook {

// System capacity constants
constexpr size_t MAX_SYMBOLS = 2000;           // Maximum number of concurrent symbols
constexpr size_t MAX_PRICE_LEVELS = 1000;     // Maximum price levels per side
constexpr size_t DEFAULT_SYMBOL_LENGTH = 16;   // Default symbol string length

// Memory pool configuration
constexpr size_t MEMORY_POOL_CHUNK_SIZE = 1024 * 1024;  // 1MB chunks
constexpr size_t MEMORY_POOL_ALIGNMENT = 64;             // Cache line alignment
constexpr size_t MEMORY_POOL_MAX_CHUNKS = 100;           // Maximum number of chunks

// Performance tuning constants
constexpr size_t CACHE_LINE_SIZE = 64;         // Typical cache line size
constexpr size_t PREFETCH_DISTANCE = 2;       // Prefetch distance for iterations

// String constants
constexpr const char* SNAPSHOT_EVENT_TYPE = "snapshot";
constexpr const char* UPDATE_EVENT_TYPE = "depthUpdate";

} // namespace OrderBook