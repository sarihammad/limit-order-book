#pragma once

#include "types.h"
#include <cstddef>

namespace lob {

// Intrusive doubly-linked list for orders at a price level
class IntrusiveOrderList {
public:
    IntrusiveOrderList() noexcept : head_(nullptr), tail_(nullptr), size_(0) {}
    
    // Add order to the end (FIFO for price-time priority)
    void push_back(Order* order) noexcept {
        order->next = nullptr;
        order->prev = tail_;
        
        if (tail_) {
            tail_->next = order;
        } else {
            head_ = order;
        }
        
        tail_ = order;
        ++size_;
    }
    
    // Remove specific order (O(1) with pointer)
    void remove(Order* order) noexcept {
        if (order->prev) {
            order->prev->next = order->next;
        } else {
            head_ = order->next;
        }
        
        if (order->next) {
            order->next->prev = order->prev;
        } else {
            tail_ = order->prev;
        }
        
        order->prev = nullptr;
        order->next = nullptr;
        --size_;
    }
    
    // Get first order (for matching)
    [[nodiscard]] Order* front() const noexcept {
        return head_;
    }
    
    // Pop first order
    Order* pop_front() noexcept {
        if (!head_) {
            return nullptr;
        }
        
        Order* order = head_;
        head_ = head_->next;
        
        if (head_) {
            head_->prev = nullptr;
        } else {
            tail_ = nullptr;
        }
        
        order->next = nullptr;
        order->prev = nullptr;
        --size_;
        
        return order;
    }
    
    [[nodiscard]] bool empty() const noexcept {
        return head_ == nullptr;
    }
    
    [[nodiscard]] size_t size() const noexcept {
        return size_;
    }
    
    // Clear all orders (doesn't deallocate, caller's responsibility)
    void clear() noexcept {
        head_ = nullptr;
        tail_ = nullptr;
        size_ = 0;
    }

private:
    Order* head_;
    Order* tail_;
    size_t size_;
};

} // namespace lob

