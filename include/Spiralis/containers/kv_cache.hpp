#ifndef ____SP_KV_CACHE____
#define ____SP_KV_CACHE____

/*  -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
                    KV Cache Page Management

Zero-fragmentation KV cache system for transformer inference.

Components:
    - page_pool_allocator: Recycles fixed-size memory pages with zero heap fragmentation
    - kv_cache_page: Individual cache page with rolling context window (sp::fixed_queue)
    - kv_page_manager: Manages active pages via sp::hba for O(log_64 N) access with lazy eviction

Design:
    - Pages are allocated from OS via page_allocator (4KB aligned)
    - Evicted pages return to pool instead of OS (zero fragmentation)
    - Rolling windows use sp::fixed_queue (zero allocation after init)
    - Page tracking uses sp::hba (lazy erasure, periodic compression)

*///-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

#pragma once
#include "../setup/init.hpp"
#include "../core/allocators.hpp"
#include "../core/type_traits.hpp"
#include "../containers/fixed_queue.hpp"
#include "../containers/hba.hpp"
#include "../containers/pair.hpp"

namespace sp {

// ============================================================================
// PAGE POOL ALLOCATOR
// Recycles fixed-size pages to eliminate heap fragmentation
// ============================================================================

template <typename T, size_type PoolCapacity = 64>
class page_pool_allocator {
public:
    using value_type = T;
    static SP_INLINE17 constexpr _spiral_alloc_traits<false, false, false, false, false, false> traits{};

private:
    T* free_stack_[PoolCapacity];
    size_type free_count_ = 0;
    size_type page_size_;
    SP_NO_UNIQUE_ADDRESS page_allocator<T> backing_alloc_;

public:
    constexpr page_pool_allocator() noexcept : page_size_(1) {}
    
    explicit constexpr page_pool_allocator(size_type page_size) noexcept 
        : page_size_(page_size) {}

    template <typename U>
    constexpr page_pool_allocator(const page_pool_allocator<U, PoolCapacity>& other) noexcept 
        : page_size_(other.template page_size_for_type<T>()) {}

    constexpr page_pool_allocator(const page_pool_allocator& other) noexcept 
        : page_size_(other.page_size_), free_count_(0) {}

    constexpr page_pool_allocator(page_pool_allocator&& other) noexcept 
        : page_size_(other.page_size_), free_count_(other.free_count_) {
        for (size_type i = 0; i < free_count_; ++i) {
            free_stack_[i] = other.free_stack_[i];
        }
        other.free_count_ = 0;
    }

    SP_CONSTEXPR20 ~page_pool_allocator() noexcept {
        drain_pool();
    }

    constexpr page_pool_allocator& operator=(const page_pool_allocator&) noexcept { return *this; }
    constexpr page_pool_allocator& operator=(page_pool_allocator&& other) noexcept {
        if (this != &other) {
            drain_pool();
            page_size_ = other.page_size_;
            free_count_ = other.free_count_;
            for (size_type i = 0; i < free_count_; ++i) {
                free_stack_[i] = other.free_stack_[i];
            }
            other.free_count_ = 0;
        }
        return *this;
    }

    SP_NODISCARD T* allocate(size_type n) {
        // Try to reuse from pool first
        if (free_count_ > 0 && n <= page_size_) {
            return free_stack_[--free_count_];
        }
        // Fall back to page allocator
        return sp::allocator_traits<page_allocator<T>>::allocate(backing_alloc_, n);
    }

    void deallocate(T* p, size_type n) noexcept {
        SP_IF_NOT_EXPECT(!p) return;
        
        // Return to pool if space available and size matches
        if (free_count_ < PoolCapacity && n <= page_size_) {
            free_stack_[free_count_++] = p;
        } else {
            // Pool full or size mismatch - return to OS
            sp::allocator_traits<page_allocator<T>>::deallocate(backing_alloc_, p, n);
        }
    }

    // Recycle a page back to pool (explicit interface)
    bool recycle(T* p, size_type n) noexcept {
        SP_IF_NOT_EXPECT(!p) return false;
        if (free_count_ < PoolCapacity && n <= page_size_) {
            free_stack_[free_count_++] = p;
            return true;
        }
        return false;
    }

    // Release all pooled pages back to OS
    void drain_pool() noexcept {
        while (free_count_ > 0) {
            sp::allocator_traits<page_allocator<T>>::deallocate(
                backing_alloc_, free_stack_[--free_count_], page_size_);
        }
    }

    SP_FORCEINLINE constexpr size_type pool_size() const noexcept { return free_count_; }
    SP_FORCEINLINE constexpr size_type pool_capacity() const noexcept { return PoolCapacity; }
    SP_FORCEINLINE constexpr size_type page_size() const noexcept { return page_size_; }

    template <typename U>
    SP_FORCEINLINE constexpr size_type page_size_for_type() const noexcept {
        return (page_size_ * sizeof(T)) / sizeof(U);
    }
};

template <typename T, typename U, size_type C>
bool operator==(const page_pool_allocator<T, C>&, const page_pool_allocator<U, C>&) noexcept { return false; }
template <typename T, typename U, size_type C>
bool operator!=(const page_pool_allocator<T, C>&, const page_pool_allocator<U, C>&) noexcept { return true; }

// ============================================================================
// KV CACHE ENTRY
// Single key-value pair with metadata
// ============================================================================

template <typename K, typename V>
struct kv_entry {
    K key;
    V value;
    ull sequence_id;  // For ordering/eviction decisions

    constexpr kv_entry() : key{}, value{}, sequence_id(0) {}
    constexpr kv_entry(const K& k, const V& v, ull seq = 0) 
        : key(k), value(v), sequence_id(seq) {}
    constexpr kv_entry(K&& k, V&& v, ull seq = 0) 
        : key(sp::move(k)), value(sp::move(v)), sequence_id(seq) {}
};

// ============================================================================
// KV CACHE PAGE
// Fixed-capacity page with rolling context window
// ============================================================================

template <typename K, typename V, size_type EntriesPerPage = 64>
class kv_cache_page {
public:
    using entry_type = kv_entry<K, V>;
    using window_type = sp::fixed_queue<entry_type, EntriesPerPage, sp::allocator>;
    using value_type = entry_type;
    using size_type = ::size_type;
    using difference_type = sp::ptrdiff_t;

private:
    window_type entries_;
    ull page_id_;
    ull min_sequence_;  // Oldest entry's sequence
    ull max_sequence_;  // Newest entry's sequence

public:
    constexpr kv_cache_page() : page_id_(0), min_sequence_(0), max_sequence_(0) {}
    
    explicit constexpr kv_cache_page(ull page_id) 
        : page_id_(page_id), min_sequence_(0), max_sequence_(0) {}

    // Insert with automatic eviction of oldest when full
    template <typename KK, typename VV>
    SP_FORCEINLINE bool insert(KK&& key, VV&& val, ull seq) {
        if (entries_.size() == EntriesPerPage) {
            // Evict oldest (front of queue)
            entries_.pop_front();
            // Update min_sequence to next oldest
            if (!entries_.empty()) {
                min_sequence_ = entries_.front().sequence_id;
            }
        }
        
        bool success = entries_.emplace_back(
            sp::forward<KK>(key), 
            sp::forward<VV>(val), 
            seq
        );
        
        if (success) {
            max_sequence_ = seq;
            if (entries_.size() == 1) {
                min_sequence_ = seq;
            }
        }
        return success;
    }

    // Lookup by key (linear scan within page - pages are small)
    SP_NODISCARD const V* find(const K& key) const noexcept {
        for (size_type i = 0; i < entries_.size(); ++i) {
            if (entries_[i].key == key) {
                return &entries_[i].value;
            }
        }
        return nullptr;
    }

    SP_NODISCARD V* find(const K& key) noexcept {
        for (size_type i = 0; i < entries_.size(); ++i) {
            if (entries_[i].key == key) {
                return &entries_[i].value;
            }
        }
        return nullptr;
    }

    // Evict entries older than given sequence
    size_type evict_before(ull seq) {
        size_type evicted = 0;
        while (!entries_.empty() && entries_.front().sequence_id < seq) {
            entries_.pop_front();
            ++evicted;
        }
        if (!entries_.empty()) {
            min_sequence_ = entries_.front().sequence_id;
        } else {
            min_sequence_ = max_sequence_ = 0;
        }
        return evicted;
    }

    SP_FORCEINLINE void clear() noexcept { 
        entries_.clear(); 
        min_sequence_ = max_sequence_ = 0;
    }

    // Accessors
    SP_FORCEINLINE constexpr size_type size() const noexcept { return entries_.size(); }
    SP_FORCEINLINE constexpr size_type capacity() const noexcept { return EntriesPerPage; }
    SP_FORCEINLINE constexpr bool empty() const noexcept { return entries_.empty(); }
    SP_FORCEINLINE constexpr bool full() const noexcept { return entries_.size() == EntriesPerPage; }
    SP_FORCEINLINE constexpr ull page_id() const noexcept { return page_id_; }
    SP_FORCEINLINE constexpr ull min_seq() const noexcept { return min_sequence_; }
    SP_FORCEINLINE constexpr ull max_seq() const noexcept { return max_sequence_; }

    // Direct access to underlying queue for iteration
    SP_FORCEINLINE constexpr const window_type& entries() const noexcept { return entries_; }
    SP_FORCEINLINE constexpr window_type& entries() noexcept { return entries_; }
};

// ============================================================================
// KV PAGE MANAGER
// Manages collection of cache pages with lazy eviction via hba
// ============================================================================

template <
    typename K, 
    typename V, 
    size_type EntriesPerPage = 64,
    size_type MaxPages = 256,
    size_type PoolCapacity = 64
>
class kv_page_manager {
public:
    using page_type = kv_cache_page<K, V, EntriesPerPage>;
    using page_ptr = page_type*;
    using pool_alloc = page_pool_allocator<page_type, PoolCapacity>;

private:
    // hba tracks active pages with lazy erasure
    sp::hba<page_ptr, 2, true, sp::allocator> active_pages_;
    pool_alloc page_pool_;
    ull next_page_id_ = 0;
    ull global_sequence_ = 0;
    float compress_threshold_ = 0.5f;  // Compress when utilization drops below 50%

    // Allocate a new page from pool
    SP_FORCEINLINE page_ptr allocate_page() {
        page_ptr p = page_pool_.allocate(1);
        SP_IF_NOT_EXPECT(!p) return nullptr;
        sp::allocator_traits<pool_alloc>::construct(page_pool_, p, next_page_id_++);
        return p;
    }

    // Return page to pool
    SP_FORCEINLINE void recycle_page(page_ptr p) {
        if (p) {
            sp::allocator_traits<pool_alloc>::destroy(page_pool_, p);
            page_pool_.recycle(p, 1);
        }
    }

    // Check if compression is needed
    SP_FORCEINLINE void maybe_compress() {
        if (!active_pages_.is_contiguous()) {
            size_type cap = active_pages_.capacity();
            size_type sz = active_pages_.size();
            if (cap > 0 && static_cast<float>(sz) / cap < compress_threshold_) {
                active_pages_.compress();
            }
        }
    }

public:
    constexpr kv_page_manager() : page_pool_(1) {}
    
    explicit constexpr kv_page_manager(float compress_thresh) 
        : page_pool_(1), compress_threshold_(compress_thresh) {}

    SP_CONSTEXPR20 ~kv_page_manager() {
        clear();
    }

    // Insert a key-value pair, creating new page if needed
    template <typename KK, typename VV>
    bool insert(KK&& key, VV&& val) {
        ull seq = global_sequence_++;
        
        // Try to insert into existing pages (most recent first)
        if (active_pages_.size() > 0) {
            page_ptr last_page = active_pages_.back();
            if (last_page && !last_page->full()) {
                return last_page->insert(sp::forward<KK>(key), sp::forward<VV>(val), seq);
            }
        }

        // Need a new page
        SP_IF_NOT_EXPECT(active_pages_.size() >= MaxPages) {
            // At capacity - evict oldest page
            if (active_pages_.size() > 0) {
                page_ptr oldest = active_pages_.front();
                active_pages_.erase(0);
                recycle_page(oldest);
                maybe_compress();
            }
        }

        page_ptr new_page = allocate_page();
        SP_IF_NOT_EXPECT(!new_page) return false;
        
        bool success = new_page->insert(sp::forward<KK>(key), sp::forward<VV>(val), seq);
        if (success) {
            active_pages_.push_back(new_page);
        } else {
            recycle_page(new_page);
        }
        return success;
    }

    // Lookup by key across all pages
    SP_NODISCARD const V* find(const K& key) const noexcept {
        // Search from newest to oldest (reverse order)
        for (size_type i = active_pages_.size(); i > 0; --i) {
            page_ptr page = active_pages_[i - 1];
            if (page) {
                const V* result = page->find(key);
                if (result) return result;
            }
        }
        return nullptr;
    }

    SP_NODISCARD V* find(const K& key) noexcept {
        for (size_type i = active_pages_.size(); i > 0; --i) {
            page_ptr page = active_pages_[i - 1];
            if (page) {
                V* result = page->find(key);
                if (result) return result;
            }
        }
        return nullptr;
    }

    // Evict a specific page by index
    void evict_page(size_type idx) {
        SP_IF_NOT_EXPECT(idx >= active_pages_.size()) return;
        page_ptr page = active_pages_[idx];
        active_pages_.erase(idx);
        recycle_page(page);
        maybe_compress();
    }

    // Evict all entries older than sequence
    size_type evict_before_sequence(ull seq) {
        size_type total_evicted = 0;
        size_type i = 0;
        while (i < active_pages_.size()) {
            page_ptr page = active_pages_[i];
            if (page) {
                total_evicted += page->evict_before(seq);
                if (page->empty()) {
                    active_pages_.erase(i);
                    recycle_page(page);
                    // Don't increment i - next element shifted down
                    continue;
                }
            }
            ++i;
        }
        maybe_compress();
        return total_evicted;
    }

    // Evict oldest N entries across all pages
    size_type evict_oldest(size_type count) {
        size_type evicted = 0;
        while (evicted < count && active_pages_.size() > 0) {
            page_ptr oldest_page = active_pages_.front();
            if (!oldest_page || oldest_page->empty()) {
                active_pages_.erase(0);
                recycle_page(oldest_page);
                continue;
            }
            
            size_type page_entries = oldest_page->size();
            size_type to_evict = (count - evicted < page_entries) ? (count - evicted) : page_entries;
            
            for (size_type j = 0; j < to_evict; ++j) {
                oldest_page->entries().pop_front();
                ++evicted;
            }
            
            if (oldest_page->empty()) {
                active_pages_.erase(0);
                recycle_page(oldest_page);
            }
        }
        maybe_compress();
        return evicted;
    }

    // Clear all pages
    void clear() {
        for (size_type i = 0; i < active_pages_.size(); ++i) {
            recycle_page(active_pages_[i]);
        }
        active_pages_.clear();
        global_sequence_ = 0;
    }

    // Force compression of page tracking
    SP_FORCEINLINE void compress() { active_pages_.compress(); }

    // Drain the page pool (release memory to OS)
    SP_FORCEINLINE void drain_pool() { page_pool_.drain_pool(); }

    // Statistics
    SP_FORCEINLINE constexpr size_type page_count() const noexcept { return active_pages_.size(); }
    SP_FORCEINLINE constexpr size_type max_pages() const noexcept { return MaxPages; }
    SP_FORCEINLINE constexpr size_type pool_size() const noexcept { return page_pool_.pool_size(); }
    SP_FORCEINLINE constexpr ull current_sequence() const noexcept { return global_sequence_; }
    SP_FORCEINLINE constexpr bool is_contiguous() const noexcept { return active_pages_.is_contiguous(); }

    size_type total_entries() const noexcept {
        size_type total = 0;
        for (size_type i = 0; i < active_pages_.size(); ++i) {
            if (active_pages_[i]) {
                total += active_pages_[i]->size();
            }
        }
        return total;
    }

    // Memory usage estimate (bytes)
    size_type memory_usage() const noexcept {
        size_type page_mem = active_pages_.size() * sizeof(page_type);
        size_type pool_mem = page_pool_.pool_size() * sizeof(page_type);
        size_type meta_mem = active_pages_.get_meta_size() * sizeof(ull);
        return page_mem + pool_mem + meta_mem;
    }

    // Access underlying structures (for advanced use)
    SP_FORCEINLINE const auto& pages() const noexcept { return active_pages_; }
    SP_FORCEINLINE auto& pages() noexcept { return active_pages_; }
};

// ============================================================================
// CONVENIENCE TYPE ALIASES
// ============================================================================

// Default KV cache for token IDs -> embeddings
template <typename V, size_type ContextWindow = 2048>
using token_kv_cache = kv_page_manager<ull, V, 64, ContextWindow / 64, 32>;

// Attention KV cache (key/value vectors per position)
template <typename T, size_type SeqLen = 2048, size_type HeadDim = 64>
struct attention_kv_cache {
    using key_cache = kv_page_manager<ull, T, HeadDim, SeqLen / HeadDim, 16>;
    using value_cache = kv_page_manager<ull, T, HeadDim, SeqLen / HeadDim, 16>;
    
    key_cache keys;
    value_cache values;
    
    template <typename KT, typename VT>
    bool insert(ull pos, KT&& k, VT&& v) {
        return keys.insert(pos, sp::forward<KT>(k)) && 
               values.insert(pos, sp::forward<VT>(v));
    }
    
    void clear() { keys.clear(); values.clear(); }
    void drain_pool() { keys.drain_pool(); values.drain_pool(); }
};

} // namespace sp

#endif // ____SP_KV_CACHE____
