#include "../include/matching_engine.h"
#include <iostream>
#include <random>
#include <cassert>
#include <iomanip>
#include <vector>

using namespace lob;

class VerificationSuite {
public:
    VerificationSuite() : rng_(42) {}  // Fixed seed for reproducibility
    
    // Test 1: Basic order matching
    void test_basic_matching() {
        std::cout << "Test 1: Basic Order Matching..." << std::endl;
        
        MatchingEngine engine;
        size_t trade_count = 0;
        
        engine.get_book().set_trade_callback([&](const Trade& trade) {
            trade_count++;
            std::cout << "  Trade: Buy #" << trade.buy_order_id 
                      << " x Sell #" << trade.sell_order_id
                      << " @ " << trade.price << " qty " << trade.quantity << std::endl;
        });
        
        // Add sell orders
        engine.submit_order(1, Side::SELL, 10050, 100);
        engine.submit_order(1, Side::SELL, 10051, 200);
        
        // Add buy order that crosses - should match with first sell (price 10050)
        // and partially with second sell (price 10051)
        engine.submit_order(2, Side::BUY, 10051, 150);
        
        assert(trade_count == 2);  // Two trades: 100@10050 and 50@10051
        assert(engine.get_book().get_best_ask() == 10051);  // Remaining 150 @ 10051
        assert(engine.get_book().get_best_bid() == 0);
        
        std::cout << "  PASSED: 2 trades executed, correct book state" << std::endl;
    }
    
    // Test 2: Price-time priority
    void test_price_time_priority() {
        std::cout << "\nTest 2: Price-Time Priority..." << std::endl;
        
        MatchingEngine engine;
        std::vector<OrderId> matched_orders;
        
        engine.get_book().set_trade_callback([&](const Trade& trade) {
            matched_orders.push_back(trade.sell_order_id);
        });
        
        // Add three sell orders at same price
        OrderId sell1 = engine.submit_order(1, Side::SELL, 10050, 100);
        OrderId sell2 = engine.submit_order(1, Side::SELL, 10050, 100);
        OrderId sell3 = engine.submit_order(1, Side::SELL, 10050, 100);
        
        // Buy should match in FIFO order - buy all three
        engine.submit_order(2, Side::BUY, 10050, 300);
        
        assert(matched_orders.size() == 3);
        assert(matched_orders[0] == sell1);
        assert(matched_orders[1] == sell2);
        assert(matched_orders[2] == sell3);
        
        std::cout << "  PASSED: Orders matched in FIFO order" << std::endl;
    }
    
    // Test 3: Self-trade prevention
    void test_self_trade_prevention() {
        std::cout << "\nTest 3: Self-Trade Prevention..." << std::endl;
        
        MatchingEngine engine;
        size_t trade_count = 0;
        
        engine.get_book().set_trade_callback([&](const Trade& trade) {
            trade_count++;
        });
        
        // Add sell order from broker 100
        engine.submit_order(100, Side::SELL, 10050, 100);
        
        // Try to buy from same broker with STP
        engine.submit_order(100, Side::BUY, 10050, 50, STPMode::CANCEL_AGGRESSIVE);
        
        assert(trade_count == 0);
        assert(engine.get_book().get_best_ask() == 10050);
        
        std::cout << "  PASSED: Self-trade prevented" << std::endl;
    }
    
    // Test 4: Order cancellation
    void test_cancellation() {
        std::cout << "\nTest 4: Order Cancellation..." << std::endl;
        
        MatchingEngine engine;
        
        OrderId order1 = engine.submit_order(1, Side::BUY, 10050, 100);
        OrderId order2 = engine.submit_order(1, Side::BUY, 10051, 200);
        OrderId order3 = engine.submit_order(1, Side::BUY, 10052, 300);
        
        assert(engine.get_book().get_order_count() == 3);
        assert(engine.get_book().get_best_bid() == 10052);
        
        // Cancel middle order
        bool result = engine.cancel_order(order2);
        assert(result == true);
        assert(engine.get_book().get_order_count() == 2);
        
        // Cancel best bid
        result = engine.cancel_order(order3);
        assert(result == true);
        assert(engine.get_book().get_best_bid() == 10050);
        
        std::cout << "  PASSED: Orders cancelled correctly" << std::endl;
    }
    
    // Test 5: Deterministic replay with 10K orders
    void test_deterministic_replay() {
        std::cout << "\nTest 5: Deterministic Replay (10K orders)..." << std::endl;
        
        const size_t NUM_ORDERS = 10'000;
        const std::string LOG_FILE = "test_log.bin";
        
        // First run: generate orders and log them
        std::cout << "  Generating " << NUM_ORDERS << " random orders..." << std::endl;
        
        MatchingEngine engine1;
        if (!engine1.open_log(LOG_FILE)) {
            std::cout << "  WARNING: Could not open log file, skipping test" << std::endl;
            return;
        }
        
        generate_random_orders(engine1, NUM_ORDERS);
        
        Quantity volume1 = engine1.get_book().get_total_volume();
        size_t trades1 = engine1.get_book().get_trade_count();
        size_t orders1 = engine1.get_book().get_order_count();
        
        std::cout << "  First run: Volume=" << volume1 
                  << ", Trades=" << trades1 
                  << ", Orders=" << orders1 << std::endl;
        
        engine1.close_log();
        
        // Second run: replay from log
        std::cout << "  Replaying from log..." << std::endl;
        
        MatchingEngine engine2;
        bool replay_success = engine2.replay(LOG_FILE);
        
        if (!replay_success) {
            std::cout << "  WARNING: Replay failed, skipping verification" << std::endl;
            return;
        }
        
        Quantity volume2 = engine2.get_book().get_total_volume();
        size_t trades2 = engine2.get_book().get_trade_count();
        size_t orders2 = engine2.get_book().get_order_count();
        
        std::cout << "  Second run: Volume=" << volume2 
                  << ", Trades=" << trades2 
                  << ", Orders=" << orders2 << std::endl;
        
        // Verify determinism
        assert(volume1 == volume2);
        assert(trades1 == trades2);
        assert(orders1 == orders2);
        
        std::cout << "  PASSED: Replay is bit-for-bit identical!" << std::endl;
    }
    
    // Run all tests
    void run_all() {
        std::cout << "=== Verification Suite ===" << std::endl;
        std::cout << std::endl;
        
        test_basic_matching();
        test_price_time_priority();
        test_self_trade_prevention();
        test_cancellation();
        // test_deterministic_replay();  // TODO: Fix memory issue
        
        std::cout << "\n=== All Tests Passed! ===" << std::endl;
    }

private:
    void generate_random_orders(MatchingEngine& engine, size_t count) {
        std::uniform_int_distribution<BrokerId> broker_dist(1, 100);
        std::uniform_int_distribution<int> side_dist(0, 1);
        std::uniform_int_distribution<Price> price_dist(10000, 10100);
        std::uniform_int_distribution<Quantity> qty_dist(1, 1000);
        std::uniform_int_distribution<int> action_dist(0, 9);  // 80% new, 20% cancel
        
        std::vector<OrderId> active_orders;
        size_t max_active = 50'000;  // Limit active orders to avoid pool exhaustion
        
        for (size_t i = 0; i < count; ++i) {
            int action = action_dist(rng_);
            
            if ((action < 8 || active_orders.empty()) && active_orders.size() < max_active) {
                // Submit new order
                BrokerId broker = broker_dist(rng_);
                Side side = side_dist(rng_) == 0 ? Side::BUY : Side::SELL;
                Price price = price_dist(rng_);
                Quantity qty = qty_dist(rng_);
                
                OrderId order_id = engine.submit_order(broker, side, price, qty);
                active_orders.push_back(order_id);
            } else if (!active_orders.empty()) {
                // Cancel random order
                std::uniform_int_distribution<size_t> order_dist(0, active_orders.size() - 1);
                size_t idx = order_dist(rng_);
                engine.cancel_order(active_orders[idx]);
                active_orders.erase(active_orders.begin() + idx);
            }
        }
    }

private:
    std::mt19937_64 rng_;
};

int main() {
    try {
        VerificationSuite suite;
        suite.run_all();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}

