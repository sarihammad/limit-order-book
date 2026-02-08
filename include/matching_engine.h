#pragma once

#include "types.h"
#include "order_book.h"
#include <fstream>
#include <vector>
#include <chrono>
#include <atomic>

namespace lob {

class MatchingEngine {
public:
    MatchingEngine() 
        : log_file_(), replay_mode_(false), 
          next_order_id_(1), message_count_(0) {}
    
    ~MatchingEngine() {
        close_log();
    }
    
    // Initialize logging
    bool open_log(const std::string& filename) {
        if (log_file_.is_open()) {
            log_file_.close();
        }
        
        log_file_.open(filename, std::ios::binary | std::ios::out | std::ios::trunc);
        return log_file_.is_open();
    }
    
    void close_log() {
        if (log_file_.is_open()) {
            log_file_.flush();
            log_file_.close();
        }
    }
    
    // Submit new order
    OrderId submit_order(
        BrokerId broker_id,
        Side side,
        Price price,
        Quantity quantity,
        STPMode stp_mode = STPMode::NONE
    ) {
        OrderId order_id = next_order_id_++;
        Timestamp timestamp = get_timestamp();
        
        // Log the order
        if (!replay_mode_ && log_file_.is_open()) {
            LogEntry entry;
            entry.type = MessageType::NEW_ORDER;
            entry.timestamp = timestamp;
            entry.order_id = order_id;
            entry.broker_id = broker_id;
            entry.price = price;
            entry.quantity = quantity;
            entry.side = side;
            entry.stp_mode = stp_mode;
            log_entry(entry);
        }
        
        // Process order
        book_.add_order(order_id, broker_id, side, price, quantity, timestamp, stp_mode);
        ++message_count_;
        
        return order_id;
    }
    
    // Cancel order
    bool cancel_order(OrderId order_id) {
        Timestamp timestamp = get_timestamp();
        
        // Log the cancellation
        if (!replay_mode_ && log_file_.is_open()) {
            LogEntry entry;
            entry.type = MessageType::CANCEL_ORDER;
            entry.timestamp = timestamp;
            entry.order_id = order_id;
            log_entry(entry);
        }
        
        bool result = book_.cancel_order(order_id);
        ++message_count_;
        
        return result;
    }
    
    // Modify order
    bool modify_order(OrderId order_id, Quantity new_quantity) {
        Timestamp timestamp = get_timestamp();
        
        // Log the modification
        if (!replay_mode_ && log_file_.is_open()) {
            LogEntry entry;
            entry.type = MessageType::MODIFY_ORDER;
            entry.timestamp = timestamp;
            entry.order_id = order_id;
            entry.quantity = new_quantity;
            log_entry(entry);
        }
        
        bool result = book_.modify_order(order_id, new_quantity);
        ++message_count_;
        
        return result;
    }
    
    // Replay from log file
    bool replay(const std::string& filename) {
        std::ifstream replay_file(filename, std::ios::binary);
        if (!replay_file.is_open()) {
            return false;
        }
        
        replay_mode_ = true;
        book_.clear();
        next_order_id_ = 1;
        message_count_ = 0;
        
        LogEntry entry;
        while (replay_file.read(reinterpret_cast<char*>(&entry), sizeof(LogEntry))) {
            switch (entry.type) {
                case MessageType::NEW_ORDER:
                    book_.add_order(
                        entry.order_id,
                        entry.broker_id,
                        entry.side,
                        entry.price,
                        entry.quantity,
                        entry.timestamp,
                        entry.stp_mode
                    );
                    next_order_id_ = std::max(next_order_id_, entry.order_id + 1);
                    break;
                    
                case MessageType::CANCEL_ORDER:
                    book_.cancel_order(entry.order_id);
                    break;
                    
                case MessageType::MODIFY_ORDER:
                    book_.modify_order(entry.order_id, entry.quantity);
                    break;
                    
                default:
                    break;
            }
            ++message_count_;
        }
        
        replay_file.close();
        replay_mode_ = false;
        
        return true;
    }
    
    // Get order book reference
    [[nodiscard]] OrderBook& get_book() noexcept {
        return book_;
    }
    
    [[nodiscard]] const OrderBook& get_book() const noexcept {
        return book_;
    }
    
    // Get message count
    [[nodiscard]] size_t get_message_count() const noexcept {
        return message_count_;
    }
    
    // Reset engine
    void reset() {
        book_.clear();
        next_order_id_ = 1;
        message_count_ = 0;
    }

private:
    void log_entry(const LogEntry& entry) {
        log_file_.write(reinterpret_cast<const char*>(&entry), sizeof(LogEntry));
    }
    
    [[nodiscard]] static Timestamp get_timestamp() noexcept {
        auto now = std::chrono::high_resolution_clock::now();
        auto nanos = std::chrono::duration_cast<std::chrono::nanoseconds>(
            now.time_since_epoch()
        );
        return static_cast<Timestamp>(nanos.count());
    }

private:
    OrderBook book_;
    std::ofstream log_file_;
    bool replay_mode_;
    OrderId next_order_id_;
    size_t message_count_;
};

} // namespace lob

