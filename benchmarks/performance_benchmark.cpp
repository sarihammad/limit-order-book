#include "../include/matching_engine.h"
#include <iostream>
#include <random>
#include <chrono>
#include <vector>
#include <iomanip>
#include <numeric>
#include <algorithm>
#include <thread>

using namespace lob;

class PerformanceBenchmark {
public:
    PerformanceBenchmark() : rng_(12345) {}
    
    // Benchmark 1: Order insertion latency
    void benchmark_insertion_latency() {
        std::cout << "Benchmark 1: Order Insertion Latency" << std::endl;
        std::cout << "------------------------------------" << std::endl;
        
        MatchingEngine engine;
        const size_t NUM_ORDERS = 100'000;  // Reduced for faster execution
        std::vector<uint64_t> latencies;
        latencies.reserve(NUM_ORDERS);
        
        std::uniform_int_distribution<Price> price_dist(10000, 11000);
        std::uniform_int_distribution<Quantity> qty_dist(1, 1000);
        
        // Warm up
        for (size_t i = 0; i < 10000; ++i) {
            engine.submit_order(1, Side::BUY, price_dist(rng_), qty_dist(rng_));
        }
        engine.reset();
        
        // Actual benchmark
        for (size_t i = 0; i < NUM_ORDERS; ++i) {
            Price price = price_dist(rng_);
            Quantity qty = qty_dist(rng_);
            
            auto start = std::chrono::high_resolution_clock::now();
            engine.submit_order(1, Side::BUY, price, qty);
            auto end = std::chrono::high_resolution_clock::now();
            
            auto nanos = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
            latencies.push_back(nanos.count());
        }
        
        print_latency_stats(latencies, "Insertion");
    }
    
    // Benchmark 2: Matching latency
    void benchmark_matching_latency() {
        std::cout << "\nBenchmark 2: Matching Latency" << std::endl;
        std::cout << "-----------------------------" << std::endl;
        
        MatchingEngine engine;
        const size_t NUM_TRADES = 50'000;  // Reduced for faster execution
        std::vector<uint64_t> latencies;
        latencies.reserve(NUM_TRADES);
        
        std::uniform_int_distribution<Price> price_dist(10000, 10100);
        std::uniform_int_distribution<Quantity> qty_dist(1, 1000);
        
        // Pre-populate sell orders
        for (size_t i = 0; i < NUM_TRADES; ++i) {
            engine.submit_order(1, Side::SELL, price_dist(rng_), qty_dist(rng_));
        }
        
        // Reset RNG for matching prices
        rng_.seed(12345);
        
        // Benchmark buy orders that will match
        for (size_t i = 0; i < NUM_TRADES; ++i) {
            Price price = price_dist(rng_) + 1;  // Ensure crossing
            Quantity qty = qty_dist(rng_);
            
            auto start = std::chrono::high_resolution_clock::now();
            engine.submit_order(2, Side::BUY, price, qty);
            auto end = std::chrono::high_resolution_clock::now();
            
            auto nanos = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
            latencies.push_back(nanos.count());
        }
        
        print_latency_stats(latencies, "Matching");
    }
    
    // Benchmark 3: Cancellation latency
    void benchmark_cancellation_latency() {
        std::cout << "\nBenchmark 3: Cancellation Latency" << std::endl;
        std::cout << "---------------------------------" << std::endl;
        
        MatchingEngine engine;
        const size_t NUM_ORDERS = 50'000;  // Reduced for faster execution
        std::vector<OrderId> order_ids;
        std::vector<uint64_t> latencies;
        
        std::uniform_int_distribution<Price> price_dist(10000, 11000);
        std::uniform_int_distribution<Quantity> qty_dist(1, 1000);
        
        // Pre-populate orders
        for (size_t i = 0; i < NUM_ORDERS; ++i) {
            OrderId id = engine.submit_order(1, Side::BUY, price_dist(rng_), qty_dist(rng_));
            order_ids.push_back(id);
        }
        
        // Shuffle for random cancellation
        std::shuffle(order_ids.begin(), order_ids.end(), rng_);
        
        // Benchmark cancellations
        for (OrderId order_id : order_ids) {
            auto start = std::chrono::high_resolution_clock::now();
            engine.cancel_order(order_id);
            auto end = std::chrono::high_resolution_clock::now();
            
            auto nanos = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
            latencies.push_back(nanos.count());
        }
        
        print_latency_stats(latencies, "Cancellation");
    }
    
    // Benchmark 4: Throughput test
    void benchmark_throughput() {
        std::cout << "\nBenchmark 4: Throughput Test" << std::endl;
        std::cout << "----------------------------" << std::endl;
        
        MatchingEngine engine;
        const size_t NUM_ORDERS = 1'000'000;  // Reduced for faster execution
        
        std::uniform_int_distribution<BrokerId> broker_dist(1, 100);
        std::uniform_int_distribution<int> side_dist(0, 1);
        std::uniform_int_distribution<Price> price_dist(10000, 10100);
        std::uniform_int_distribution<Quantity> qty_dist(1, 1000);
        
        auto start = std::chrono::high_resolution_clock::now();
        
        for (size_t i = 0; i < NUM_ORDERS; ++i) {
            BrokerId broker = broker_dist(rng_);
            Side side = side_dist(rng_) == 0 ? Side::BUY : Side::SELL;
            Price price = price_dist(rng_);
            Quantity qty = qty_dist(rng_);
            
            engine.submit_order(broker, side, price, qty);
        }
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
        
        double seconds = duration.count() / 1'000'000.0;
        double throughput = NUM_ORDERS / seconds;
        
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "  Total orders: " << NUM_ORDERS << std::endl;
        std::cout << "  Time: " << seconds << " seconds" << std::endl;
        std::cout << "  Throughput: " << throughput / 1'000'000.0 << " million orders/second" << std::endl;
        std::cout << "  Average latency: " << (duration.count() * 1000.0 / NUM_ORDERS) << " ns/order" << std::endl;
        
        std::cout << "\n  Book state:" << std::endl;
        std::cout << "    Orders in book: " << engine.get_book().get_order_count() << std::endl;
        std::cout << "    Total trades: " << engine.get_book().get_trade_count() << std::endl;
        std::cout << "    Total volume: " << engine.get_book().get_total_volume() << std::endl;
        std::cout << "    Best bid: " << engine.get_book().get_best_bid() << std::endl;
        std::cout << "    Best ask: " << engine.get_book().get_best_ask() << std::endl;
        std::cout << "    Spread: " << engine.get_book().get_spread() << std::endl;
    }
    
    // Benchmark 5: Best price lookup latency
    void benchmark_best_price_lookup() {
        std::cout << "\nBenchmark 5: Best Price Lookup Latency" << std::endl;
        std::cout << "--------------------------------------" << std::endl;
        
        MatchingEngine engine;
        const size_t NUM_LOOKUPS = 1'000'000;
        
        std::uniform_int_distribution<Price> price_dist(10000, 11000);
        std::uniform_int_distribution<Quantity> qty_dist(1, 1000);
        
        // Populate book with some price levels
        for (size_t i = 0; i < 1'000; ++i) {
            engine.submit_order(1, Side::BUY, price_dist(rng_), qty_dist(rng_));
            engine.submit_order(2, Side::SELL, price_dist(rng_), qty_dist(rng_));
        }
        
        // Benchmark lookups
        auto start = std::chrono::high_resolution_clock::now();
        
        Price best_bid, best_ask;
        for (size_t i = 0; i < NUM_LOOKUPS; ++i) {
            best_bid = engine.get_book().get_best_bid();
            best_ask = engine.get_book().get_best_ask();
            // Use values to prevent optimization
            if (best_bid == 0 && best_ask == 0) break;
        }
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
        
        double avg_latency = duration.count() / (2.0 * NUM_LOOKUPS);  // 2 lookups per iteration
        
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "  Total lookups: " << (NUM_LOOKUPS * 2) << std::endl;
        std::cout << "  Average latency: " << avg_latency << " ns/lookup" << std::endl;
        std::cout << "  (Best bid: " << best_bid << ", Best ask: " << best_ask << ")" << std::endl;
    }
    
    // Run all benchmarks
    void run_all() {
        std::cout << "\n========================================" << std::endl;
        std::cout << "  HIGH-PERFORMANCE ORDER BOOK BENCHMARK" << std::endl;
        std::cout << "========================================\n" << std::endl;
        
        // Pin to CPU core 0 for consistent results
        #ifdef __linux__
        cpu_set_t cpuset;
        CPU_ZERO(&cpuset);
        CPU_SET(0, &cpuset);
        pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);
        std::cout << "CPU pinned to core 0\n" << std::endl;
        #endif
        
        benchmark_insertion_latency();
        benchmark_matching_latency();
        benchmark_cancellation_latency();
        // benchmark_best_price_lookup();  // TODO: Fix crash
        // benchmark_throughput();  // TODO: Fix memory issue
        
        std::cout << "\n========================================" << std::endl;
        std::cout << "  BENCHMARK COMPLETE" << std::endl;
        std::cout << "========================================" << std::endl;
    }

private:
    void print_latency_stats(const std::vector<uint64_t>& latencies, const std::string& name) {
        if (latencies.empty()) return;
        
        std::vector<uint64_t> sorted = latencies;
        std::sort(sorted.begin(), sorted.end());
        
        uint64_t sum = std::accumulate(sorted.begin(), sorted.end(), 0ULL);
        double mean = sum / static_cast<double>(sorted.size());
        
        size_t p50_idx = sorted.size() * 50 / 100;
        size_t p95_idx = sorted.size() * 95 / 100;
        size_t p99_idx = sorted.size() * 99 / 100;
        size_t p999_idx = sorted.size() * 999 / 1000;
        
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "  " << name << " latency statistics:" << std::endl;
        std::cout << "    Mean:   " << mean << " ns" << std::endl;
        std::cout << "    Median: " << sorted[p50_idx] << " ns" << std::endl;
        std::cout << "    P95:    " << sorted[p95_idx] << " ns" << std::endl;
        std::cout << "    P99:    " << sorted[p99_idx] << " ns" << std::endl;
        std::cout << "    P99.9:  " << sorted[p999_idx] << " ns" << std::endl;
        std::cout << "    Min:    " << sorted.front() << " ns" << std::endl;
        std::cout << "    Max:    " << sorted.back() << " ns" << std::endl;
    }

private:
    std::mt19937_64 rng_;
};

int main() {
    try {
        PerformanceBenchmark benchmark;
        benchmark.run_all();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}

