# Limit Order Book & Matching Engine

Deterministic limit order book and matching engine in C++20. Focused on correctness, clarity, and reproducible runs.

## Design

- **Price-time priority.** Each price level holds an intrusive doubly linked list of orders, so the earliest order at the best price fills first and any order can be unlinked in O(1).
- **Pre-allocated order pool.** All 1M `Order` objects are allocated once at startup and recycled through a free list.
- **Flat price ladder.** Bid and ask levels live in fixed arrays indexed directly by price, with 100K ticks per side. A bitset per side records which levels are non-empty.
- **Self-trade prevention.** Supports `STPMode::NONE`, `CANCEL_PASSIVE`, `CANCEL_AGGRESSIVE` and `CANCEL_BOTH`.
- **Deterministic replay.** Every submit, cancel and modify can be written to a binary journal and replayed to rebuild the same book state.

## Build

Requirements: C++20 compiler, CMake 3.20+

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

## Run

```bash
./build/demo
./build/verification_test
./build/performance_benchmark
./build/cancel_latency
```

## API sketch

```cpp
#include "matching_engine.h"
using namespace lob;

MatchingEngine engine;
engine.get_book().set_trade_callback([](const Trade& trade) {
    std::cout << "Trade: " << trade.quantity << " @ " << trade.price << std::endl;
});

OrderId buy_id = engine.submit_order(broker_id, Side::BUY, price, quantity, STPMode::CANCEL_AGGRESSIVE);
OrderId sell_id = engine.submit_order(broker_id, Side::SELL, price, quantity);

engine.cancel_order(buy_id);
engine.modify_order(sell_id, new_quantity);
```

## Benchmarks

| Operation | Result | Benchmark |
|---|---|---|
| Cancel, random order among 50K resting orders over 1,001 price levels | **83 ns mean** | `cancel_latency` |
| Insert, non-crossing | 31 µs median (see limitations) | `performance_benchmark` |
| Match, crossing buy | 3.3 µs median, 15 µs p99 (see limitations) | `performance_benchmark` |

**Setup**
- Hardware: Apple M1, macOS 15.5
- Compiler: Apple clang 17, `-O3 -march=native -flto`
- Run: single thread
- Reported value: median of 7 runs

**Methodology**
- `cancel_latency` times the whole batch of cancels and divides by the count. On Apple Silicon, `std::chrono` only ticks every ~41.7 ns, so timing one call at a time can't resolve sub-100 ns operations.
- `performance_benchmark` times each call individually. Its percentiles are only meaningful well above that ~41.7 ns tick.

## Known limitations

These are the next items on the roadmap:

- **Best bid/ask lookup is O(price levels).** `BestPriceTracker` tests the bitset one bit at a time, and matching does this lookup for every incoming order. That's why insert and match cost microseconds while cancel costs nanoseconds.
  - Planned fix: scan 64-bit words with `std::countl_zero`/`std::countr_zero`, or cache the best price and rescan only when that level empties.
- **Only incoming buy orders are correct.** `execute_trade` always treats the sell side as the resting order.
  - A fully filled incoming sell order corrupts the book.
  - Resting buy orders that an incoming sell fills completely aren't removed.
  - `verification_test` only covers incoming buys. The throughput and best-price benchmarks are disabled until this is fixed.
- **The order-id index allocates.** It's a `std::unordered_map`, so each insert allocates a node on the heap.
