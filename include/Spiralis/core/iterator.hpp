#ifndef ____SP_ITERATOR_HPP____
#define ____SP_ITERATOR_HPP____
#pragma once
#include "../setup/init.hpp"

namespace sp{

template <typename T>
class iterator{
private:
    T* _data;
public:
    using iterator_category = std::random_access_iterator_tag;
    using value_type = T;
    using pointer = T*;
    using reference = T&;
    using difference_type = ptrdiff_t;
    // size_type is defined in init.hpp so we don't have to define it here

    SP_FORCEINLINE constexpr iterator(pointer p = nullptr) : _data(p){}
    template <typename U, typename = spt::enable_if_t<spt::is_same_v<const U, T>>>
    SP_FORCEINLINE constexpr iterator(const iterator<U>& other) : _data(other.operator->()) {}
    SP_FORCEINLINE constexpr iterator(const iterator& other) : _data(other._data) {}
    SP_FORCEINLINE constexpr iterator& operator=(const iterator& other) {
        SP_IF_EXPECT(this != &other) {
            _data = other._data;
        }
        return *this;
    }

    SP_FORCEINLINE constexpr iterator(pointer p, size_type index) : _data(p + index) {}

    SP_FORCEINLINE constexpr reference operator*() const { return *_data; }
    SP_FORCEINLINE constexpr pointer operator->() const { return _data; }

    SP_FORCEINLINE constexpr iterator& operator++() { ++_data; return *this; }
    SP_FORCEINLINE constexpr iterator& operator--() { --_data; return *this; }

    SP_FORCEINLINE constexpr iterator operator++(int) { iterator tmp(*this); ++_data; return tmp; }
    SP_FORCEINLINE constexpr iterator operator--(int) { iterator tmp(*this); --_data; return tmp; }

    SP_FORCEINLINE constexpr iterator& operator+=(difference_type n) { _data += n; return *this; }
    SP_FORCEINLINE constexpr iterator& operator-=(difference_type n) { _data -= n; return *this; }

    SP_FORCEINLINE constexpr friend bool operator==(const iterator& a, const iterator& b) { return a._data == b._data; }
    SP_FORCEINLINE constexpr friend bool operator!=(const iterator& a, const iterator& b) { return a._data != b._data; }
    SP_FORCEINLINE constexpr friend bool operator<(const iterator& a, const iterator& b) { return a._data < b._data; }
    SP_FORCEINLINE constexpr friend bool operator>(const iterator& a, const iterator& b) { return a._data > b._data; }
    SP_FORCEINLINE constexpr friend bool operator<=(const iterator& a, const iterator& b) { return a._data <= b._data; }
    SP_FORCEINLINE constexpr friend bool operator>=(const iterator& a, const iterator& b) { return a._data >= b._data; }

    SP_FORCEINLINE constexpr friend iterator operator+(const iterator& a, difference_type n) { return iterator(a._data + n); }
    SP_FORCEINLINE constexpr friend iterator operator-(const iterator& a, difference_type n) { return iterator(a._data - n); }

    SP_FORCEINLINE constexpr friend difference_type operator-(const iterator& a, const iterator& b) { return a._data - b._data; }

    SP_FORCEINLINE constexpr reference operator[](difference_type n) const { return _data[n]; }
};

template <typename Queue>
class fixed_queue_iterator{
public:
    using iterator_category = std::random_access_iterator_tag;
    using value_type = typename Queue::value_type;
    using difference_type = typename Queue::difference_type;
    using pointer = value_type*;
    using reference = value_type&;

    constexpr fixed_queue_iterator() noexcept : queue_(nullptr), index_(0) {}
    constexpr fixed_queue_iterator(Queue* q, typename Queue::size_type idx) noexcept : queue_(q), index_(idx) {}

    template <typename Q2, typename = spt::enable_if_t<spt::is_same_v<const Q2, Queue>>>
    constexpr fixed_queue_iterator(const fixed_queue_iterator<Q2>& other) noexcept : queue_(other.queue_), index_(other.index_) {}

    constexpr reference operator*() const { return (*queue_)[index_]; }
    constexpr pointer operator->() const { return &((*queue_)[index_]); }

    constexpr fixed_queue_iterator& operator++() noexcept { ++index_; return *this; }
    constexpr fixed_queue_iterator operator++(int) noexcept { 
        fixed_queue_iterator tmp = *this; 
        ++index_; 
        return tmp; 
    }

    constexpr fixed_queue_iterator& operator--() noexcept { --index_; return *this; }
    constexpr fixed_queue_iterator operator--(int) noexcept { 
        fixed_queue_iterator tmp = *this; 
        --index_; 
        return tmp; 
    }

    constexpr fixed_queue_iterator& operator+=(difference_type n) noexcept { index_ += n; return *this; }
    constexpr fixed_queue_iterator& operator-=(difference_type n) noexcept { index_ -= n; return *this; }

    constexpr friend bool operator==(const fixed_queue_iterator& a, const fixed_queue_iterator& b) noexcept{ 
        return a.queue_ == b.queue_ && a.index_ == b.index_; 
    }
    constexpr friend bool operator!=(const fixed_queue_iterator& a, const fixed_queue_iterator& b) noexcept{ 
        return !(a == b); 
    }
    constexpr friend bool operator<(const fixed_queue_iterator& a, const fixed_queue_iterator& b) noexcept{ 
        return a.index_ < b.index_; 
    }
    constexpr friend bool operator>(const fixed_queue_iterator& a, const fixed_queue_iterator& b) noexcept{ 
        return a.index_ > b.index_; 
    }
    constexpr friend bool operator<=(const fixed_queue_iterator& a, const fixed_queue_iterator& b) noexcept{ 
        return a.index_ <= b.index_; 
    }
    constexpr friend bool operator>=(const fixed_queue_iterator& a, const fixed_queue_iterator& b) noexcept{ 
        return a.index_ >= b.index_; 
    }

    constexpr friend fixed_queue_iterator operator+(fixed_queue_iterator a, difference_type n) noexcept{ 
        a.index_ += n; return a; 
    }
    constexpr friend fixed_queue_iterator operator+(difference_type n, fixed_queue_iterator a) noexcept{ 
        a.index_ += n; return a; 
    }
    constexpr friend fixed_queue_iterator operator-(fixed_queue_iterator a, difference_type n) noexcept{ 
        a.index_ -= n; return a; 
    }
    constexpr friend difference_type operator-(const fixed_queue_iterator& a, const fixed_queue_iterator& b) noexcept{ 
        return static_cast<difference_type>(a.index_) - static_cast<difference_type>(b.index_); 
    }

    constexpr reference operator[](difference_type n) const { return (*queue_)[index_ + n]; }

private:
    Queue* queue_;
    typename Queue::size_type index_;

    template <typename> friend class fixed_queue_iterator;
};

/// Bidirectional iterator that skips empty buckets.
/// When the load factor is below 30 % it "teleports" by scanning the 64-bit
/// state chunks instead of checking every slot individually.
/// @tparam IsConst `true` for `const_iterator`, `false` for mutable `iterator`.
template <bool IsConst, typename Key, typename Value, class Entry>
class hash_map_iterator{
    template <typename K, typename V, short _safety_level, int _threshold, typename Hash, template <typename> class Allocator>
    friend class hash_map;
private:
    using bucket_ptr = spt::conditional_t<IsConst, const Entry*, Entry*>;
    using state_ptr  = const ull*;

    bucket_ptr _ptr_buckets;
    state_ptr  _ptr_states;
    size_type  _index;
    size_type  _capacity;
    bool _teleport;

    constexpr hash_map_iterator(bucket_ptr b, state_ptr s, size_type idx, size_type cap, bool teleport = false) : _ptr_buckets(b), _ptr_states(s), _index(idx), _capacity(cap), _teleport(teleport) {}

    static constexpr SP_FORCEINLINE size_type lookahead_len(){
        return sp_cache_line_size / sizeof(Entry);
    }
public:
    //using iterator_category = sp::forward_iterator_tag;
    using Val = spt::conditional_t<IsConst, const Entry, Entry>;
    using difference_type = std::ptrdiff_t;
    using pointer = Val*;
    using reference = Val&;

    constexpr hash_map_iterator() : _ptr_buckets(nullptr), _ptr_states(nullptr), _index(0), _capacity(0), _teleport(false) {}

    // Allow conversion from iterator to const_iterator
    template <bool OtherIsConst>
    constexpr hash_map_iterator(const hash_map_iterator<OtherIsConst, Key, Value, Entry>& other) : _ptr_buckets(other._ptr_buckets), _ptr_states(other._ptr_states), _index(other._index), _capacity(other._capacity), _teleport(other._teleport) {}

    constexpr reference operator*() const { return _ptr_buckets[_index]; }
    constexpr pointer operator->() const { return _ptr_buckets+_index; }

    SP_HOT constexpr hash_map_iterator& operator++(){ // teleports between occupied buckets instead of checking each one's occupation status
        if(_teleport){
            _index++;
            SP_IF_NOT_EXPECT(_index>=_capacity){ // return if at end
                _index = _capacity; // safe guard
                return *this; 
            }
            size_type chunk_idx = _index >> 6;
            size_type mask = (~0ULL << (_index & 63)); // filter to unviewed bits (all bits to the LEFT of target index)
            size_type current_chunk = _ptr_states[chunk_idx] & mask; // apply the mask to the 64 "loaded" states: only display "new" ones
            size_type max_state_len = _capacity >> 6; // ensure we don't pass this
            if(!current_chunk){ // if empty, jump to next 64-bit chunk
                size_type max_state_len = _capacity >> 6;
                size_type p_idx = (chunk_idx + 16) & (max_state_len - 1); // pointer mask
                _SP_PREFETCH_(&_ptr_states[p_idx], 0, 3); // prefetch ahead to reduce CPU stall time
                do {
                    chunk_idx++;
                    SP_IF_NOT_EXPECT(chunk_idx >= max_state_len) { // passed the end chunk
                        _index = _capacity;
                        return *this;
                    }
                    current_chunk = _ptr_states[chunk_idx];
                } while(!current_chunk);
            }
            // loop ensures a set bit exists; no need for ffsll, can use ctzll
            _index = (chunk_idx << 6) + trailing_zeros(current_chunk);
            return *this;
        }else{
            do{
                SP_IF_CONSTEXPR(sizeof(Entry)>=16){
                    size_type lookahead = (_index + lookahead_len()) & (_capacity-1);
                    _SP_PREFETCH_(&_ptr_buckets[lookahead], 0, 1);
                    _SP_PREFETCH_(&_ptr_states[lookahead >> 6], 0, 1);
                }
                _index++;
                SP_IF_NOT_EXPECT(_index>=_capacity){
                    _index = _capacity;
                    return *this;
                }
            }while(!(_ptr_states[_index >> 6] & (1ULL << (_index & 63))));
            return *this;
        }
    }
    SP_HOT SP_FLATTEN constexpr hash_map_iterator operator++(int){
        hash_map_iterator temp(*this);
        ++(*this);
        return temp;
    }

    SP_HOT constexpr hash_map_iterator& operator--(){
        if(_teleport){
            _index--;
            SP_IF_NOT_EXPECT(_index==0){
                return *this;
            }
            size_type chunk_idx = _index >> 6;
            size_type mask = (~0ULL >> (63-(_index&63)));
            size_type current_chunk = _ptr_states[chunk_idx] & mask;
            if(!current_chunk){
                do{
                    chunk_idx--;
                    current_chunk = _ptr_states[chunk_idx];
                    SP_IF_NOT_EXPECT(chunk_idx==0&&!current_chunk){
                        _index = 0;
                        return *this;
                    }
                }while(!current_chunk);
            }
            _index = (chunk_idx << 6) + (63-leading_zeros(current_chunk));
            return *this;
        }else{
            do{
                _index--;
                SP_IF_NOT_EXPECT(_index==0){
                    return *this;
                }
            }while(!(_ptr_states[_index >> 6] & (1ULL << (_index & 63))));
            return *this;
        }
    }
    SP_HOT SP_FLATTEN constexpr hash_map_iterator operator--(int){
        hash_map_iterator temp = *this;
        --(*this);
        return temp;
    }

    constexpr bool operator==(const hash_map_iterator& other) const { return _index == other._index; }
    constexpr bool operator!=(const hash_map_iterator& other) const { return _index != other._index; }
};

template <typename It>
SP_FORCEINLINE constexpr It operator+(typename It::difference_type n, const It& it) { return it + n; }
}


namespace sp{

template <typename T>
using string_iterator = iterator<T>;

template <typename T>
using array_iterator = iterator<T>;

#if defined(__SP_ML__)
    template <typename T>
    using flat_tensor_iterator = iterator<T>;
#endif

}; // namespace sp

#endif