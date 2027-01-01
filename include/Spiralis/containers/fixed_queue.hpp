#ifndef ____SP_FIXED_QUEUE____
#define ____SP_FIXED_QUEUE____
#pragma once
#include "../setup/init.hpp"
#include "../core/allocators.hpp"
#include "../core/type_traits.hpp"

// Alternatively called a circular buffer or ring buffer

namespace sp{

template <typename T, size_type capacity = 64, template <typename> class Alloc = sp::allocator>
class alignas(spt::get_allocator_alignment<Alloc<T>>()
? spt::get_allocator_alignment<Alloc<T>>()
: sp::max(alignof(Alloc<T>),sp::max(alignof(T*),alignof(size_type)))) fixed_queue{
private:
    // CLASS ATTRIBUTES
    template <typename, size_type, template <typename> class>
    friend class fixed_queue;
    static constexpr bool _is_aligned = (spt::get_allocator_alignment<Alloc<T>>() ? 1 : 0);

    alignas((_is_aligned) ? spt::get_allocator_alignment<Alloc<T>>() : sp::max(alignof(Alloc<T>),sp::max(alignof(T*),alignof(size_type))))
    T* data_;
    size_type size_;
    size_type idx_;
    SP_NO_UNIQUE_ADDRESS Alloc<T> alloc_;

    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // INTERNAL HELPER VARIABLES

    static constexpr bool _trivially_copyable = spt::is_trivially_copyable_v<T>;
    static constexpr bool _trivially_destructible = spt::is_trivially_destructible_v<T>;
    static constexpr bool _pow2_cap = (sp::popcount(capacity) == 1);
#if ___SP_CPP_VER___ >= 20
    static constexpr bool _can_avoid_c = _trivially_copyable;
#else
    static constexpr bool _can_avoid_c = false;
#endif
    using type_param = spt::conditional_t<_trivially_copyable && sizeof(T) <= 16, T, const T&>;

    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // INTERNAL HELPER FUNCTIONS

    // Possible reset
    constexpr void _cap_advance_prs(){
        if(size_!=0){
            SP_IF_CONSTEXPR(_pow2_cap) idx_ = ((idx_ + 1) & (capacity - 1));
            else idx_ = ((idx_ + 1) % capacity);
        }else idx_ = 0;
    }

    constexpr void _cap_advance(size_type& index) const {
        SP_IF_CONSTEXPR(_pow2_cap) index = ((index + 1) & (capacity - 1));
        else index = ((index + 1) % capacity);
    }

    constexpr void _cap_reverse(size_type& index) const {
        SP_IF_CONSTEXPR(_pow2_cap) index = ((index - 1) & (capacity - 1));
        else index = (index == 0) ? (capacity - 1) : (index - 1);
    }

    constexpr size_type _tail_index() const{
        SP_IF_CONSTEXPR(_pow2_cap) return ((idx_ + size_ - 1) & (capacity - 1));
        else return ((idx_ + size_ - 1) % capacity);
    }

    constexpr size_type _next_tail_index() const{
        SP_IF_CONSTEXPR(_pow2_cap) return ((idx_ + size_) & (capacity - 1));
        else return ((idx_ + size_) % capacity);
    }

    constexpr void _destroy_elements(){
        SP_IF_CONSTEXPR(!_trivially_destructible){
            size_type curr = idx_;
            for(size_type i = 0; i < size_; ++i){
                sp::allocator_traits<Alloc<T>>::destroy(alloc_, data_ + curr);
                _cap_advance(curr);
            }
            size_ = 0;
        }
    }

    constexpr void _deallocate(){
        sp::allocator_traits<Alloc<T>>::deallocate(alloc_, data_, capacity);
    }
// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
public:
using value_type = T;
using size_type = ::size_type;
using difference_type = sp::ptrdiff_t;
using iterator = fixed_queue_iterator<fixed_queue>;
using const_iterator = fixed_queue_iterator<const fixed_queue>;
using reverse_iterator = std::reverse_iterator<iterator>;
using const_reverse_iterator = std::reverse_iterator<const_iterator>;
// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// CONSTRUCTORS / DESTRUCTORS

    constexpr fixed_queue() : size_(0), idx_(0){
        data_ = sp::allocator_traits<Alloc<T>>::allocate(alloc_, capacity);
    }

    constexpr fixed_queue(std::initializer_list<T> list) : idx_(0), size_(0){
        data_ = sp::allocator_traits<Alloc<T>>::allocate(alloc_, capacity);
        for(const T& item : list){
            if(size_ == capacity) break;
            SP_IF_CONSTEXPR(_can_avoid_c)
                data_[size_] = item;
            else
                sp::allocator_traits<Alloc<T>>::construct(alloc_, data_ + size_, item);
            ++size_;
        }
    }

    template <size_type c, template <typename> class a>
    constexpr fixed_queue(const fixed_queue<T, c, a>& other) : idx_(0), size_(other.size_), alloc_(sp::allocator_traits<Alloc<T>>::select_on_container_copy_construction(other.alloc_)){
        data_ = sp::allocator_traits<Alloc<T>>::allocate(alloc_, capacity);
        SP_IF_NOT_EXPECT(capacity < other.size_) throw exceptions::spiralis_exception("Must have sufficient capacity to copy from other fixed_queue.");
        for(size_type i = 0; i < size_; ++i){
            SP_IF_CONSTEXPR(_can_avoid_c)
                data_[i] = other[i];
            else
                sp::allocator_traits<Alloc<T>>::construct(alloc_, data_ + i, other[i]);
        }
    }

    template <size_type c, template <typename> class a>
    constexpr fixed_queue(fixed_queue<T, c, a>&& other) : idx_(0), size_(other.size_){
        SP_IF_NOT_EXPECT(capacity < other.size_) throw exceptions::spiralis_exception("Must have sufficient capacity to move from other fixed_queue.");
        SP_IF_CONSTEXPR((!spt::is_same_v<Alloc<T>, a<T>>)){
            data_ = sp::allocator_traits<Alloc<T>>::allocate(alloc_, capacity);   
            for(size_type i = 0; i < size_; ++i){
                SP_IF_CONSTEXPR(_can_avoid_c)
                    data_[i] = sp::move(other[i]);
                else
                    sp::allocator_traits<Alloc<T>>::construct(alloc_, data_ + i, sp::move(other[i]));
            }
            other._destroy_elements();
        }else{
            alloc_ = sp::move(other.alloc_);
            data_ = other.data_;
            idx_ = other.idx_;
        }
    }

    SP_CONSTEXPR20 ~fixed_queue() noexcept{
        _destroy_elements();
        _deallocate();
    }

    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // OPERATORS

    SP_FORCEINLINE constexpr T& operator[](size_type idx){
        SP_IF_CONSTEXPR(_pow2_cap) return data_[(idx_ + idx) & (capacity - 1)];
        else return data_[(idx_ + idx) % capacity];
    }
    SP_FORCEINLINE constexpr const T& operator[](size_type idx) const{
        SP_IF_CONSTEXPR(_pow2_cap) return data_[(idx_ + idx) & (capacity - 1)];
        else return data_[(idx_ + idx) % capacity];
    }

    template <size_type c, template <typename> class a>
    SP_FORCEINLINE constexpr fixed_queue& operator=(const fixed_queue<T, c, a>& other){
        SP_IF_NOT_EXPECT(this == static_cast<const void*>(&other)) return *this;
        SP_IF_NOT_EXPECT(capacity < other.size_) throw exceptions::spiralis_exception("Must have sufficient capacity to copy from other fixed_queue.");
        
        _destroy_elements();
        
        size_ = other.size_;
        idx_ = 0;
        
        for(size_type i = 0; i < size_; ++i){
            SP_IF_CONSTEXPR(_can_avoid_c)
                sp::allocator_traits<Alloc<T>>::construct(alloc_, data_ + i, other[i]);
            else
                data_[i] = other[i];
        }
        return *this;
    }

    template <size_type c, template <typename> class a>
    SP_FORCEINLINE constexpr fixed_queue& operator=(fixed_queue<T, c, a>&& other){
        SP_IF_NOT_EXPECT(this == static_cast<const void*>(&other)) return *this;
        SP_IF_NOT_EXPECT(capacity < other.size_) throw exceptions::spiralis_exception("Must have sufficient capacity to move from other fixed_queue.");
        
        _destroy_elements();
        
        constexpr bool propagate = sp::allocator_traits<Alloc<T>>::propagate_on_container_move_assignment::value;

        SP_IF_CONSTEXPR((capacity == c && spt::is_same_v<Alloc<T>, a<T>>)){
            SP_IF_CONSTEXPR(propagate){
                _deallocate();
                alloc_ = sp::move(other.alloc_);
            }
            data_ = other.data_;
            size_ = other.size_;
            idx_ = other.idx_;
            other.data_ = nullptr;
            other.size_ = 0;
            other.idx_ = 0;
        }else{
            SP_IF_CONSTEXPR(propagate) alloc_ = sp::move(other.alloc_);
            size_ = other.size_;
            idx_ = 0;
            for(size_type i = 0; i < size_; ++i){
                SP_IF_CONSTEXPR(_can_avoid_c)
                    data_[i] = sp::move(other[i]);
                else
                    sp::allocator_traits<Alloc<T>>::construct(alloc_, data_ + i, sp::move(other[i]));
            }
            other._destroy_elements();
        }
        return *this;
    }

    template <size_type c2, template <typename> class a2>
    SP_FORCEINLINE constexpr bool operator==(const fixed_queue<T, c2, a2>& other) const{
        SP_IF_NOT_EXPECT(size_ != other.size_) return false;
        for(size_type i = 0; i < size_; ++i) SP_IF_NOT_EXPECT((*this)[i] != other[i]) return false;
        return true;
    }

    template <size_type c2, template <typename> class a2>
    SP_FORCEINLINE constexpr bool operator!=(const fixed_queue<T, c2, a2>& other) const{
        return !(*this == other);
    }

    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // ACCESS FUNCTIONS

    SP_FORCEINLINE constexpr const T& front() const { return data_[idx_]; }
    SP_FORCEINLINE constexpr T& front() { return data_[idx_]; }
    SP_FORCEINLINE constexpr const T& back() const { return data_[_tail_index()]; }
    SP_FORCEINLINE constexpr T& back() { return data_[_tail_index()]; }
    SP_FORCEINLINE constexpr size_type size() const { return size_; }
    SP_FORCEINLINE constexpr bool empty() const { return size_ == 0; }
    SP_FORCEINLINE constexpr bool is_empty() const { return size_ == 0; }
    SP_FORCEINLINE constexpr const T* data() const { return data_; }
    SP_FORCEINLINE constexpr T* data() { return data_; }
    SP_FORCEINLINE constexpr const T* offset_data() const { return data_ + idx_; }
    SP_FORCEINLINE constexpr T* offset_data() { return data_ + idx_; }
    SP_FORCEINLINE constexpr size_type idx() const { return idx_; }
    SP_FORCEINLINE constexpr Alloc<T>& alloc() { return alloc_; }
    SP_FORCEINLINE constexpr const Alloc<T>& alloc() const { return alloc_; }
    SP_FORCEINLINE static constexpr size_type capacity_val() { return capacity; }
    SP_FORCEINLINE constexpr size_type max_size() const { return capacity; }
    SP_FORCEINLINE constexpr size_type remaining_capacity() const { return capacity - size_; }

    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // MODIFYING FUNCTIONS

    template <typename... Args>
    SP_FORCEINLINE constexpr bool emplace_front(Args&&... args){
        SP_IF_NOT_EXPECT(size_ == capacity) return false;
        else{
            _cap_reverse(idx_);
            sp::allocator_traits<Alloc<T>>::construct(alloc_, data_ + idx_, sp::forward<Args>(args)...);
            ++size_;
            return true;
        }
    }
    template <typename... Args>
    constexpr SP_FORCEINLINE bool emplace_back(Args&&... args){
        SP_IF_NOT_EXPECT(size_ == capacity) return false;
        else{
            sp::allocator_traits<Alloc<T>>::construct(alloc_, data_ + _next_tail_index(), sp::forward<Args>(args)...);
            ++size_;
            return true;
        }
    }


    constexpr SP_FORCEINLINE bool push_front(type_param item) { return emplace_front(item); }
    constexpr SP_FORCEINLINE T pop_front(){
        SP_IF_NOT_EXPECT(size_ == 0) throw exceptions::spiralis_exception("Cannot pop from an empty fixed_queue.");
        else{
            T ret = sp::move(data_[idx_]);
            SP_IF_CONSTEXPR(!_trivially_destructible) sp::allocator_traits<Alloc<T>>::destroy(alloc_, data_ + idx_);
            
            _cap_advance_prs();

            --size_;
            return ret;
        }
    }

    constexpr SP_FORCEINLINE bool push_back(type_param item) { return emplace_back(item); }
    constexpr SP_FORCEINLINE T pop_back(){
        SP_IF_NOT_EXPECT(size_ == 0) throw exceptions::spiralis_exception("Cannot pop from an empty fixed_queue.");
        else{
            size_type target = _tail_index();
            T ret = sp::move(data_[target]);
            SP_IF_CONSTEXPR(!_trivially_destructible) sp::allocator_traits<Alloc<T>>::destroy(alloc_, data_ + target);
            
            --size_;
            return ret;
        }
    }

    constexpr void clear() noexcept{
        _destroy_elements();
        idx_ = 0;
    }

    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // ITERATORS

    constexpr iterator begin() noexcept { return iterator(this, 0); }
    constexpr iterator end() noexcept { return iterator(this, size_); }

    constexpr const_iterator begin() const noexcept { return const_iterator(this, 0); }
    constexpr const_iterator end() const noexcept { return const_iterator(this, size_); }
    constexpr const_iterator cbegin() const noexcept { return const_iterator(this, 0); }
    constexpr const_iterator cend() const noexcept { return const_iterator(this, size_); }

    constexpr reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }
    constexpr reverse_iterator rend() noexcept { return reverse_iterator(begin()); }

    constexpr const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(end()); }
    constexpr const_reverse_iterator rend() const noexcept { return const_reverse_iterator(begin()); }
    constexpr const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator(end()); }
    constexpr const_reverse_iterator crend() const noexcept { return const_reverse_iterator(begin()); }

};

} // namespace sp



#endif // ____SP_FIXED_QUEUE____