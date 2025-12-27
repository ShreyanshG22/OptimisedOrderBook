# Optimized Price Point Book

A high-performance C++ implementation of an order book data structure designed for real-time processing of Binance depth stream events.

## Project Structure

```
├── CMakeLists.txt              # Build configuration
├── README.md                   # Project documentation
├── include/                    # Header files
│   ├── order_book.h           # Main header with forward declarations
│   ├── types.h                # Core type definitions and utilities
│   └── constants.h            # System constants and configuration
├── src/                       # Source files
│   └── main.cpp               # Sample application
├── tests/                     # Test files
│   └── test_types.cpp         # Basic type tests
└── build/                     # Build output directory
```

## Core Types

- **Price**: Fixed-point integer with 8 decimal places (int64_t)
- **Quantity**: Fixed-point integer with 8 decimal places (int64_t)
- **PriceLevel**: Structure containing price and quantity pair
- **Symbol**: String identifier for trading symbols

## Building

```bash
mkdir -p build
cd build
cmake ..
make
```

## Running

```bash
# Run sample application
./OptimizedPricePointBook_sample

# Run tests
./OptimizedPricePointBook_tests
```

## Features

- Fixed-point arithmetic for precise price calculations
- Memory-efficient data structures
- Cache-optimized memory layout
- Support for up to 2000 concurrent symbols
- Microsecond-level performance targets