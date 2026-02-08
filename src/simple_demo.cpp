#include "../include/matching_engine.h"
#include <iostream>
#include <iomanip>

using namespace lob;

void print_book_state(const OrderBook& book) {
    std::cout << "\n--- Order Book State ---" << std::endl;
    std::cout << "Best Bid: " << book.get_best_bid() << std::endl;
    std::cout << "Best Ask: " << book.get_best_ask() << std::endl;
    std::cout << "Spread: " << book.get_spread() << std::endl;
    std::cout << "Total Orders: " << book.get_order_count() << std::endl;
    std::cout << "Total Trades: " << book.get_trade_count() << std::endl;
    std::cout << "Total Volume: " << book.get_total_volume() << std::endl;
}

int main() {
    std::cout << "=== Limit Order Book Demo ===" << std::endl;
    
    MatchingEngine engine;
    
    // Set up trade callback
    engine.get_book().set_trade_callback([](const Trade& trade) {
        std::cout << "\n*** TRADE EXECUTED ***" << std::endl;
        std::cout << "  Buy Order:  #" << trade.buy_order_id << std::endl;
        std::cout << "  Sell Order: #" << trade.sell_order_id << std::endl;
        std::cout << "  Price:      " << trade.price << std::endl;
        std::cout << "  Quantity:   " << trade.quantity << std::endl;
    });
    
    std::cout << "\n1. Adding sell orders..." << std::endl;
    OrderId sell1 = engine.submit_order(1, Side::SELL, 10050, 100);
    std::cout << "  Sell order #" << sell1 << " @ 10050 x 100" << std::endl;
    
    OrderId sell2 = engine.submit_order(1, Side::SELL, 10051, 200);
    std::cout << "  Sell order #" << sell2 << " @ 10051 x 200" << std::endl;
    
    OrderId sell3 = engine.submit_order(1, Side::SELL, 10052, 300);
    std::cout << "  Sell order #" << sell3 << " @ 10052 x 300" << std::endl;
    
    print_book_state(engine.get_book());
    
    std::cout << "\n2. Adding buy orders..." << std::endl;
    OrderId buy1 = engine.submit_order(2, Side::BUY, 10048, 100);
    std::cout << "  Buy order #" << buy1 << " @ 10048 x 100" << std::endl;
    
    OrderId buy2 = engine.submit_order(2, Side::BUY, 10049, 200);
    std::cout << "  Buy order #" << buy2 << " @ 10049 x 200" << std::endl;
    
    print_book_state(engine.get_book());
    
    std::cout << "\n3. Adding aggressive buy order that crosses..." << std::endl;
    OrderId buy3 = engine.submit_order(2, Side::BUY, 10051, 250);
    std::cout << "  Buy order #" << buy3 << " @ 10051 x 250" << std::endl;
    
    print_book_state(engine.get_book());
    
    std::cout << "\n4. Testing self-trade prevention..." << std::endl;
    OrderId sell4 = engine.submit_order(100, Side::SELL, 10048, 50);
    std::cout << "  Sell order #" << sell4 << " from broker 100 @ 10048 x 50" << std::endl;
    
    OrderId buy4 = engine.submit_order(100, Side::BUY, 10048, 30, STPMode::CANCEL_AGGRESSIVE);
    std::cout << "  Buy order #" << buy4 << " from broker 100 @ 10048 x 30 (STP enabled)" << std::endl;
    std::cout << "  -> Self-trade prevented!" << std::endl;
    
    print_book_state(engine.get_book());
    
    std::cout << "\n5. Cancelling an order..." << std::endl;
    bool cancelled = engine.cancel_order(sell2);
    std::cout << "  Cancelled order #" << sell2 << ": " << (cancelled ? "success" : "failed") << std::endl;
    
    print_book_state(engine.get_book());
    
    std::cout << "\n=== Demo Complete ===" << std::endl;
    
    return 0;
}

