# Limit Order Book & Matching Engine

Deterministic limit order book and matching engine in C++20. Focused on correctness, clarity, and reproducible runs.

## Build

Requirements: C++20 compiler, CMake 3.20+

```bash
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . -j$(nproc)
```

## Run

```bash
./demo
./verification_test
./performance_benchmark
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

## Notes

Self-trade prevention supports `STPMode::NONE`, `CANCEL_PASSIVE`, `CANCEL_AGGRESSIVE`, and `CANCEL_BOTH`.
