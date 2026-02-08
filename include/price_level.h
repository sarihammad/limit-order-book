#pragma once

#include "types.h"
#include "intrusive_list.h"
#include <bitset>
#include <array>

namespace lob {

// Single price level containing orders at that price
struct PriceLevel {
    Price price;
    IntrusiveOrderList orders;
    Quantity total_quantity;
    
    PriceLevel() noexcept : price(0), total_quantity(0) {}
    
    void add_order(Order* order) noexcept {
        orders.push_back(order);
        total_quantity += order->quantity;
    }
    
    void remove_order(Order* order) noexcept {
        orders.remove(order);
        total_quantity -= order->quantity;
    }
    
    [[nodiscard]] bool empty() const noexcept {
        return orders.empty();
    }
};

// Bitset-based best price tracker using hardware intrinsics
class BestPriceTracker {
public:
    BestPriceTracker() noexcept {
        bitset_.reset();
    }
    
    void set(Price price) noexcept {
        if (price < MAX_PRICE_LEVELS) [[likely]] {
            bitset_.set(price);
        }
    }
    
    void reset(Price price) noexcept {
        if (price < MAX_PRICE_LEVELS) [[likely]] {
            bitset_.reset(price);
        }
    }
    
    [[nodiscard]] bool test(Price price) const noexcept {
        if (price < MAX_PRICE_LEVELS) [[likely]] {
            return bitset_.test(price);
        }
        return false;
    }
    
    // Find best bid (highest price with liquidity)
    [[nodiscard]] Price find_best_bid() const noexcept {
        // Search from high to low
        for (size_t i = MAX_PRICE_LEVELS; i-- > 0;) {
            if (bitset_.test(i)) {
                return static_cast<Price>(i);
            }
        }
        return 0;  // No bids
    }
    
    // Find best ask (lowest price with liquidity)
    [[nodiscard]] Price find_best_ask() const noexcept {
        // Search from low to high
        for (size_t i = 0; i < MAX_PRICE_LEVELS; ++i) {
            if (bitset_.test(i)) {
                return static_cast<Price>(i);
            }
        }
        return MAX_PRICE_LEVELS;  // No asks
    }
    
    [[nodiscard]] bool has_any() const noexcept {
        return bitset_.any();
    }
    
    void clear() noexcept {
        bitset_.reset();
    }

private:
    std::bitset<MAX_PRICE_LEVELS> bitset_;
};

} // namespace lob

