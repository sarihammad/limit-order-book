#pragma once

#include <cstdint>
#include <cstring>
#include <array>

namespace lob {

// Order-related types
using OrderId = uint64_t;
using Price = uint64_t;  // Fixed-point price (e.g., cents)
using Quantity = uint64_t;
using BrokerId = uint32_t;
using Timestamp = uint64_t;  // Nanoseconds since epoch

// Price level constants
constexpr Price MIN_PRICE = 0;
constexpr Price MAX_PRICE = 100'000;  // $1,000.00 in cents
constexpr size_t MAX_PRICE_LEVELS = MAX_PRICE - MIN_PRICE + 1;

// Order side
enum class Side : uint8_t {
    BUY = 0,
    SELL = 1
};

// Self-trade prevention modes
enum class STPMode : uint8_t {
    NONE = 0,
    CANCEL_PASSIVE = 1,
    CANCEL_AGGRESSIVE = 2,
    CANCEL_BOTH = 3
};

// Message types for logging
enum class MessageType : uint8_t {
    NEW_ORDER = 1,
    CANCEL_ORDER = 2,
    MODIFY_ORDER = 3,
    TRADE = 4
};

// Order structure (intrusive list node)
struct Order {
    OrderId order_id;
    BrokerId broker_id;
    Price price;
    Quantity quantity;
    Timestamp timestamp;
    Side side;
    STPMode stp_mode;
    
    // Intrusive doubly-linked list pointers
    Order* prev;
    Order* next;
    
    Order() noexcept 
        : order_id(0), broker_id(0), price(0), quantity(0), 
          timestamp(0), side(Side::BUY), stp_mode(STPMode::NONE),
          prev(nullptr), next(nullptr) {}
};

// Trade execution result
struct Trade {
    OrderId buy_order_id;
    OrderId sell_order_id;
    Price price;
    Quantity quantity;
    Timestamp timestamp;
};

// Message log entry
struct alignas(64) LogEntry {
    MessageType type;
    Timestamp timestamp;
    OrderId order_id;
    BrokerId broker_id;
    Price price;
    Quantity quantity;
    Side side;
    STPMode stp_mode;
    
    LogEntry() noexcept : type(MessageType::NEW_ORDER), timestamp(0), 
                          order_id(0), broker_id(0), price(0), 
                          quantity(0), side(Side::BUY), 
                          stp_mode(STPMode::NONE) {}
};

} // namespace lob

