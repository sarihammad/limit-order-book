#pragma once

#include "types.h"
#include "memory_pool.h"
#include "intrusive_list.h"
#include "price_level.h"
#include <array>
#include <unordered_map>
#include <vector>
#include <functional>

namespace lob {

class OrderBook {
public:
    using TradeCallback = std::function<void(const Trade&)>;
    
    OrderBook() noexcept 
        : order_pool_(), trade_count_(0), total_volume_(0) {
        // Initialize price level arrays
        for (size_t i = 0; i < MAX_PRICE_LEVELS; ++i) {
            bid_levels_[i].price = i;
            ask_levels_[i].price = i;
        }
    }
    
    // Add new limit order
    [[nodiscard]] bool add_order(
        OrderId order_id,
        BrokerId broker_id,
        Side side,
        Price price,
        Quantity quantity,
        Timestamp timestamp,
        STPMode stp_mode = STPMode::NONE
    ) noexcept {
        if (price >= MAX_PRICE_LEVELS || quantity == 0) [[unlikely]] {
            return false;
        }
        
        // Allocate order from pool
        Order* order = order_pool_.allocate();
        if (!order) [[unlikely]] {
            return false;  // Pool exhausted
        }
        
        // Initialize order
        order->order_id = order_id;
        order->broker_id = broker_id;
        order->price = price;
        order->quantity = quantity;
        order->timestamp = timestamp;
        order->side = side;
        order->stp_mode = stp_mode;
        order->prev = nullptr;
        order->next = nullptr;
        
        // Store in order map
        order_map_[order_id] = order;
        
        // Try to match
        if (side == Side::BUY) {
            match_buy_order(order);
        } else {
            match_sell_order(order);
        }
        
        // If order still has quantity, add to book
        if (order->quantity > 0) {
            add_to_book(order);
        } else {
            // Fully matched, cleanup
            order_map_.erase(order_id);
            order_pool_.deallocate(order);
        }
        
        return true;
    }
    
    // Cancel order
    [[nodiscard]] bool cancel_order(OrderId order_id) noexcept {
        auto it = order_map_.find(order_id);
        if (it == order_map_.end()) [[unlikely]] {
            return false;
        }
        
        Order* order = it->second;
        remove_from_book(order);
        order_map_.erase(it);
        order_pool_.deallocate(order);
        
        return true;
    }
    
    // Modify order quantity (only reduction supported for safety)
    [[nodiscard]] bool modify_order(OrderId order_id, Quantity new_quantity) noexcept {
        auto it = order_map_.find(order_id);
        if (it == order_map_.end()) [[unlikely]] {
            return false;
        }
        
        Order* order = it->second;
        if (new_quantity >= order->quantity || new_quantity == 0) [[unlikely]] {
            return false;  // Only allow reduction
        }
        
        // Update quantity in price level
        auto& level = get_price_level(order->side, order->price);
        level.total_quantity -= (order->quantity - new_quantity);
        order->quantity = new_quantity;
        
        return true;
    }
    
    // Get best bid price
    [[nodiscard]] Price get_best_bid() const noexcept {
        return bid_tracker_.find_best_bid();
    }
    
    // Get best ask price
    [[nodiscard]] Price get_best_ask() const noexcept {
        return ask_tracker_.find_best_ask();
    }
    
    // Get mid price
    [[nodiscard]] Price get_mid_price() const noexcept {
        Price best_bid = get_best_bid();
        Price best_ask = get_best_ask();
        if (best_bid == 0 || best_ask == MAX_PRICE_LEVELS) {
            return 0;
        }
        return (best_bid + best_ask) / 2;
    }
    
    // Get spread
    [[nodiscard]] Price get_spread() const noexcept {
        Price best_bid = get_best_bid();
        Price best_ask = get_best_ask();
        if (best_bid == 0 || best_ask == MAX_PRICE_LEVELS) {
            return 0;
        }
        return best_ask - best_bid;
    }
    
    // Get total volume at price level
    [[nodiscard]] Quantity get_volume_at_price(Side side, Price price) const noexcept {
        if (price >= MAX_PRICE_LEVELS) [[unlikely]] {
            return 0;
        }
        return get_price_level(side, price).total_quantity;
    }
    
    // Get total traded volume
    [[nodiscard]] Quantity get_total_volume() const noexcept {
        return total_volume_;
    }
    
    // Get trade count
    [[nodiscard]] size_t get_trade_count() const noexcept {
        return trade_count_;
    }
    
    // Get order count
    [[nodiscard]] size_t get_order_count() const noexcept {
        return order_map_.size();
    }
    
    // Set trade callback
    void set_trade_callback(TradeCallback callback) noexcept {
        trade_callback_ = std::move(callback);
    }
    
    // Clear all orders
    void clear() noexcept {
        for (auto& [id, order] : order_map_) {
            order_pool_.deallocate(order);
        }
        order_map_.clear();
        
        for (auto& level : bid_levels_) {
            level.orders.clear();
            level.total_quantity = 0;
        }
        for (auto& level : ask_levels_) {
            level.orders.clear();
            level.total_quantity = 0;
        }
        
        bid_tracker_.clear();
        ask_tracker_.clear();
        trade_count_ = 0;
        total_volume_ = 0;
    }

private:
    // Match buy order against ask side
    void match_buy_order(Order* buy_order) noexcept {
        while (buy_order->quantity > 0) {
            Price best_ask = ask_tracker_.find_best_ask();
            
            // No more asks or price too high
            if (best_ask == MAX_PRICE_LEVELS || best_ask > buy_order->price) [[unlikely]] {
                break;
            }
            
            auto& ask_level = ask_levels_[best_ask];
            Order* sell_order = ask_level.orders.front();
            
            if (!sell_order) [[unlikely]] {
                // Level is empty, update tracker
                ask_tracker_.reset(best_ask);
                continue;
            }
            
            // Check self-trade prevention
            if (should_prevent_self_trade(buy_order, sell_order)) {
                handle_self_trade(buy_order, sell_order);
                if (buy_order->quantity == 0) {
                    break;
                }
                continue;
            }
            
            // Execute trade
            execute_trade(buy_order, sell_order, best_ask);
        }
    }
    
    // Match sell order against bid side
    void match_sell_order(Order* sell_order) noexcept {
        while (sell_order->quantity > 0) {
            Price best_bid = bid_tracker_.find_best_bid();
            
            // No more bids or price too low
            if (best_bid == 0 || best_bid < sell_order->price) [[unlikely]] {
                break;
            }
            
            auto& bid_level = bid_levels_[best_bid];
            Order* buy_order = bid_level.orders.front();
            
            if (!buy_order) [[unlikely]] {
                // Level is empty, update tracker
                bid_tracker_.reset(best_bid);
                continue;
            }
            
            // Check self-trade prevention
            if (should_prevent_self_trade(buy_order, sell_order)) {
                handle_self_trade(buy_order, sell_order);
                if (sell_order->quantity == 0) {
                    break;
                }
                continue;
            }
            
            // Execute trade
            execute_trade(buy_order, sell_order, best_bid);
        }
    }
    
    // Execute trade between two orders
    void execute_trade(Order* buy_order, Order* sell_order, Price price) noexcept {
        Quantity trade_qty = std::min(buy_order->quantity, sell_order->quantity);
        
        // Save order IDs before potentially deallocating
        OrderId buy_id = buy_order->order_id;
        OrderId sell_id = sell_order->order_id;
        
        buy_order->quantity -= trade_qty;
        sell_order->quantity -= trade_qty;
        
        // Update price level quantities
        auto& bid_level = bid_levels_[buy_order->price];
        auto& ask_level = ask_levels_[sell_order->price];
        bid_level.total_quantity -= trade_qty;
        ask_level.total_quantity -= trade_qty;
        
        // If sell order is fully filled, remove from book
        if (sell_order->quantity == 0) {
            ask_level.orders.pop_front();
            if (ask_level.empty()) {
                ask_tracker_.reset(sell_order->price);
            }
            
            order_map_.erase(sell_id);
            order_pool_.deallocate(sell_order);
        }
        
        // Update stats
        ++trade_count_;
        total_volume_ += trade_qty;
        
        // Callback
        if (trade_callback_) [[likely]] {
            Trade trade{
                buy_id,
                sell_id,
                price,
                trade_qty,
                std::max(buy_order->timestamp, buy_order->timestamp)  // Use buy_order timestamp since sell may be freed
            };
            trade_callback_(trade);
        }
    }
    
    // Add order to book (after matching)
    void add_to_book(Order* order) noexcept {
        auto& level = get_price_level(order->side, order->price);
        level.add_order(order);
        
        // Update best price tracker
        if (order->side == Side::BUY) {
            bid_tracker_.set(order->price);
        } else {
            ask_tracker_.set(order->price);
        }
    }
    
    // Remove order from book
    void remove_from_book(Order* order) noexcept {
        auto& level = get_price_level(order->side, order->price);
        level.remove_order(order);
        
        // Update tracker if level is now empty
        if (level.empty()) {
            if (order->side == Side::BUY) {
                bid_tracker_.reset(order->price);
            } else {
                ask_tracker_.reset(order->price);
            }
        }
    }
    
    // Self-trade prevention
    [[nodiscard]] bool should_prevent_self_trade(
        const Order* buy_order,
        const Order* sell_order
    ) const noexcept {
        if (buy_order->broker_id == sell_order->broker_id) {
            STPMode mode = std::max(buy_order->stp_mode, sell_order->stp_mode);
            return mode != STPMode::NONE;
        }
        return false;
    }
    
    void handle_self_trade(Order* buy_order, Order* sell_order) noexcept {
        STPMode mode = std::max(buy_order->stp_mode, sell_order->stp_mode);
        
        switch (mode) {
            case STPMode::CANCEL_PASSIVE:
                // Cancel the passive (resting) sell order
                remove_from_book(sell_order);
                order_map_.erase(sell_order->order_id);
                order_pool_.deallocate(sell_order);
                break;
                
            case STPMode::CANCEL_AGGRESSIVE:
                // Cancel the aggressive (incoming) buy order
                buy_order->quantity = 0;
                break;
                
            case STPMode::CANCEL_BOTH:
                // Cancel both orders
                remove_from_book(sell_order);
                order_map_.erase(sell_order->order_id);
                order_pool_.deallocate(sell_order);
                buy_order->quantity = 0;
                break;
                
            default:
                break;
        }
    }
    
    // Get price level reference
    [[nodiscard]] PriceLevel& get_price_level(Side side, Price price) noexcept {
        return (side == Side::BUY) ? bid_levels_[price] : ask_levels_[price];
    }
    
    [[nodiscard]] const PriceLevel& get_price_level(Side side, Price price) const noexcept {
        return (side == Side::BUY) ? bid_levels_[price] : ask_levels_[price];
    }

private:
    // Fixed-size arrays for price levels
    std::array<PriceLevel, MAX_PRICE_LEVELS> bid_levels_;
    std::array<PriceLevel, MAX_PRICE_LEVELS> ask_levels_;
    
    // Best price trackers with bitsets
    BestPriceTracker bid_tracker_;
    BestPriceTracker ask_tracker_;
    
    // Order lookup map
    std::unordered_map<OrderId, Order*> order_map_;
    
    // Memory pool for orders
    MemoryPool<Order> order_pool_;
    
    // Trade callback
    TradeCallback trade_callback_;
    
    // Statistics
    size_t trade_count_;
    Quantity total_volume_;
};

} // namespace lob

