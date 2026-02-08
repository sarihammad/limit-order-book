#pragma once

#include <cstddef>
#include <cstdint>
#include <new>
#include <stdexcept>

namespace lob {

template<typename T, size_t PoolSize = 1'000'000>
class MemoryPool {
public:
    MemoryPool() noexcept : free_list_(nullptr), allocated_count_(0) {
        // Pre-allocate entire pool - use standard new, not aligned
        pool_ = static_cast<T*>(::operator new(sizeof(T) * PoolSize));
        
        // Initialize free list
        for (size_t i = 0; i < PoolSize - 1; ++i) {
            *reinterpret_cast<T**>(&pool_[i]) = &pool_[i + 1];
        }
        *reinterpret_cast<T**>(&pool_[PoolSize - 1]) = nullptr;
        free_list_ = &pool_[0];
    }
    
    ~MemoryPool() noexcept {
        ::operator delete(pool_);
    }
    
    // Non-copyable, non-movable
    MemoryPool(const MemoryPool&) = delete;
    MemoryPool& operator=(const MemoryPool&) = delete;
    MemoryPool(MemoryPool&&) = delete;
    MemoryPool& operator=(MemoryPool&&) = delete;
    
    [[nodiscard]] T* allocate() noexcept {
        if (!free_list_) [[unlikely]] {
            return nullptr;  // Pool exhausted
        }
        
        T* obj = free_list_;
        free_list_ = *reinterpret_cast<T**>(free_list_);
        ++allocated_count_;
        
        return obj;
    }
    
    void deallocate(T* obj) noexcept {
        if (!obj) [[unlikely]] {
            return;
        }
        
        *reinterpret_cast<T**>(obj) = free_list_;
        free_list_ = obj;
        --allocated_count_;
    }
    
    [[nodiscard]] size_t allocated() const noexcept {
        return allocated_count_;
    }
    
    [[nodiscard]] size_t capacity() const noexcept {
        return PoolSize;
    }
    
    [[nodiscard]] size_t available() const noexcept {
        return PoolSize - allocated_count_;
    }

private:
    T* pool_;
    T* free_list_;
    size_t allocated_count_;
};

} // namespace lob

