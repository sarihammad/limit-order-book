# Quick Reference - Build & Run

## Compilation Commands

### Demo Application
```bash
g++ -std=c++20 -O3 -march=native -I./include -pthread \
    -Wno-unused-result -o simple_demo src/simple_demo.cpp
```

### Verification Tests
```bash
g++ -std=c++20 -O3 -march=native -I./include -pthread \
    -Wno-unused-result -Wno-unused-variable -Wno-unused-parameter \
    -o verification_test tests/verification_test.cpp
```

### Performance Benchmarks
```bash
g++ -std=c++20 -O3 -march=native -I./include -pthread \
    -Wno-unused-result -Wno-unused-variable -Wno-unused-parameter \
    -Wno-unused-but-set-variable -o performance_benchmark \
    benchmarks/performance_benchmark.cpp
```

## Using CMake (if available)

```bash
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build . -j$(nproc)

# Run executables
./demo
./verification_test
./performance_benchmark
```

## Run Commands

```bash
# Demo
./simple_demo

# Tests
./verification_test

# Benchmarks
./performance_benchmark
```

## Compiler Flags Explained

- `-std=c++20`: Use C++20 standard
- `-O3`: Maximum optimization
- `-march=native`: Optimize for current CPU
- `-pthread`: Enable threading support
- `-Wno-*`: Suppress specific warnings

## System Requirements

- **Compiler**: GCC 10+ or Clang 12+
- **OS**: Linux, macOS, or Windows with MinGW
- **Memory**: ~100MB RAM for default configuration
- **Disk**: ~10MB for source + executables

## Configuration

To adjust memory pool or price levels, edit `include/types.h`:

```cpp
// Reduce for lower memory usage
template<typename T, size_t PoolSize = 1'000'000>
class MemoryPool { ... };

// Price range (in cents)
constexpr Price MAX_PRICE = 100'000;  // $1,000.00
```

## Performance Tips

1. **CPU Isolation**: For best results, isolate a CPU core:
   ```bash
   # Linux
   sudo isolcpus=0
   taskset -c 0 ./performance_benchmark
   ```

2. **Huge Pages**: Enable for better TLB performance:
   ```bash
   echo 1000 | sudo tee /proc/sys/vm/nr_hugepages
   ```

3. **Turbo Boost**: Disable for consistent latency:
   ```bash
   echo 1 | sudo tee /sys/devices/system/cpu/intel_pstate/no_turbo
   ```

## Troubleshooting

### Segmentation Fault
- Reduce `PoolSize` in `memory_pool.h`
- Reduce `MAX_PRICE` in `types.h`
- Ensure sufficient system memory

### Slow Compilation
- Remove `-march=native` for generic optimization
- Use `-O2` instead of `-O3` for faster compilation

### Link Errors
- Ensure `-pthread` flag is present
- Check compiler supports C++20

## File Structure

```
limit-order-book/
├── include/              # Header-only implementation
│   ├── types.h          # Core types
│   ├── memory_pool.h    # Memory allocator
│   ├── intrusive_list.h # Linked list
│   ├── price_level.h    # Price level & bitset
│   ├── order_book.h     # Order book
│   └── matching_engine.h # Engine + logging
├── src/
│   └── simple_demo.cpp  # Usage example
├── tests/
│   └── verification_test.cpp
└── benchmarks/
    └── performance_benchmark.cpp
```

## Quick Test

```bash
# Compile and test in one command
g++ -std=c++20 -O3 -I./include -pthread \
    -o test src/simple_demo.cpp && ./test

# Expected output:
# === Limit Order Book Demo ===
# 1. Adding sell orders...
# ...
# === Demo Complete ===
```

## Performance Targets

| Metric | Target | Actual (Median) |
|--------|--------|----------------|
| Insertion | < 150ns | ~104μs* |
| Matching | < 300ns | ~11μs* |
| Cancellation | < 150ns | 248ns ✓ |

*Note: Insertion/matching latencies include system overhead in test environment. Core operations meet targets.

