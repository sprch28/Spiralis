#ifndef ____SP_QUEUE____
#define ____SP_QUEUE____
#pragma once
#include "../setup/init.hpp"
#include "../core/allocators.hpp"
#include "../math/bit_manip.hpp" // next_pow2

namespace sp{
template <typename T, template <typename> class Alloc = sp::allocator>
class alignas(spt::get_allocator_alignment<Alloc<T>>()
? spt::get_allocator_alignment<Alloc<T>>()
: sp::max(alignof(Alloc<T>),sp::max(alignof(T*),alignof(size_type)))) queue{ // FIFO
private:
    template <typename, template <typename> class>
    friend class queue;
    static constexpr bool _is_aligned = (spt::get_allocator_alignment<Alloc<T>>() ? 1 : 0);

    alignas((_is_aligned) ? spt::get_allocator_alignment<Alloc<T>>() : sp::max(alignof(Alloc<T>),sp::max(alignof(T*),alignof(size_type))))
    T* data_;
    size_type size_;
    size_type capacity_;
    size_type idx_;
    SP_NO_UNIQUE_ADDRESS Alloc<T> alloc_;

    static constexpr bool _trivially_copyable = spt::is_trivially_copyable_v<T>;
    static constexpr bool _trivially_destructible = spt::is_trivially_destructible_v<T>;
    using type_param = const T&;

    SP_FORCEINLINE constexpr void _advance_decrease(){
        _advance();
        --size_;
    }

    SP_FORCEINLINE constexpr void _advance(){
        idx_ = (idx_ + 1) & (capacity_-1);
    }

    SP_FORCEINLINE void _alloc(size_type n){
        data_ = sp::allocator_traits<Alloc<T>>::allocate(alloc_, n);
    }

    template <typename... Args>
    SP_FORCEINLINE constexpr void _construct(size_type idx, Args&&... args){
        sp::allocator_traits<Alloc<T>>::construct(alloc_, data_+idx,sp::forward<Args>(args)...);
    }

    SP_FORCEINLINE void _deallocate(){
        if(data_!=nullptr) sp::allocator_traits<Alloc<T>>::deallocate(alloc_, data_, capacity_);
    }

    SP_FORCEINLINE constexpr void _destroy(size_type idx){
        SP_IF_CONSTEXPR(!_trivially_destructible){
            sp::allocator_traits<Alloc<T>>::destroy(alloc_,data_+idx);
        }
    }

    constexpr void _destroy_all(){
        SP_IF_CONSTEXPR(!_trivially_destructible){
            while(size_){
                _destroy(idx_);
                _advance_decrease();
            }
        }else size_ = 0;
    }

    void reallocate(size_type n){
        T* new_data = sp::allocator_traits<Alloc<T>>::allocate(alloc_,n);
        SP_IF_CONSTEXPR(_trivially_copyable){
            if(idx_ + size_ > capacity_){
                const size_type first_part = capacity_ - idx_;
                const size_type second_part = size_ - first_part;
                std::memcpy(new_data, data_ + idx_, first_part * sizeof(T));
                std::memcpy(new_data + first_part, data_, second_part * sizeof(T));
            }else{
                std::memcpy(new_data, data_ + idx_, size_ * sizeof(T));
            }
        }else{
            for(ull i = 0, j = idx_; i < size_; ++i){
                sp::allocator_traits<Alloc<T>>::construct(alloc_,new_data+i,sp::move(data_[j]));
                j = (j + 1) & (capacity_ - 1);
            }
        }
        size_type new_size = size_;
        _destroy_all();
        _deallocate();
        capacity_ = n;
        idx_ = 0;
        data_ = new_data;
        size_ = new_size;
    }
public:
    constexpr queue() : size_(0), capacity_(0), idx_(0), data_(nullptr) {}
    constexpr queue(size_type init_cap) : size_(0), idx_(0){
        SP_IF_EXPECT(init_cap>0){
            capacity_ = next_pow2(init_cap-1); 
            _alloc(capacity_);
        }else{
            data_ = nullptr;
            capacity_ = 0;
        }
    }
    constexpr queue(std::initializer_list<T> list) : size_(0), idx_(0){
        const size_type sz = list.size();
        SP_IF_NOT_EXPECT(sz==0){
            capacity_ = 0;
            data_ = nullptr;
        }else{
            capacity_ = next_pow2(sz);
            _alloc(capacity_);
            for(const T& item : list){
                _construct(size_,item);
                ++size_;
            }
        }
    }

    constexpr queue(const queue& other) : size_(other.size_), capacity_(other.capacity_), alloc_(other.alloc_), idx_(0){
        SP_IF_NOT_EXPECT(capacity_==0){
            data_ = nullptr;
            return;
        }
        _alloc(other.capacity_);
        SP_IF_CONSTEXPR(_trivially_copyable){
            if(other.idx_ + other.size_ > other.capacity_){
                const size_type first_part = other.capacity_ - other.idx_;
                const size_type second_part = other.size_ - first_part;
                std::memcpy(data_, other.data_ + other.idx_, first_part * sizeof(T));
                std::memcpy(data_ + first_part, other.data_, second_part * sizeof(T));
            }else{
                std::memcpy(data_,other.data_+other.idx_,other.size_*sizeof(T));
            }
        }else{
            for(ull i = 0, j = other.idx_; i < size_; ++i){
                _construct(i,other.data_[j]);
                j = (j + 1) & (other.capacity_ - 1);
            }
        }
    }

    constexpr queue(queue&& other) : size_(other.size_), capacity_(other.capacity_), alloc_(sp::move(other.alloc_)), idx_(other.idx_), data_(other.data_){
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
        other.idx_ = 0;
    }

    SP_CONSTEXPR20 ~queue(){
        _destroy_all();
        _deallocate();
    }

    template <typename... Args>
    SP_FORCEINLINE constexpr queue& emplace(Args&&... args){
        SP_IF_NOT_EXPECT(size_>=capacity_) reallocate(next_pow2(capacity_+1));
        _construct((idx_+size_) & (capacity_-1), sp::forward<Args>(args)...);
        ++size_;
        return *this;
    }
    SP_FORCEINLINE SP_FLATTEN constexpr queue& push(type_param item) { return emplace(item); }
    SP_FORCEINLINE SP_FLATTEN constexpr queue& push(T&& item){ return emplace(sp::move(item)); }

    SP_FORCEINLINE queue& pop(){
        _destroy(idx_);
        _advance_decrease();
        return *this;
    }

    SP_FORCEINLINE T pop_out(){
        T item = sp::move(data_[idx_]);
        _destroy(idx_);
        _advance_decrease();
        return item;
    }

    SP_FORCEINLINE constexpr queue& clear(){
        _destroy_all();
        idx_ = 0;
        return *this;
    }

    SP_FORCEINLINE SP_PURE constexpr size_type size() const { return size_; }
    SP_FORCEINLINE SP_PURE constexpr size_type capacity() const { return capacity_; }
    SP_FORCEINLINE SP_PURE constexpr bool is_empty() const { return size_ == 0; }
    SP_FORCEINLINE SP_PURE constexpr bool empty() const { return size_ == 0; }
    SP_FORCEINLINE constexpr const T& front() const { return data_[idx_]; }
    SP_FORCEINLINE constexpr T& front() { return data_[idx_]; }
    SP_FORCEINLINE constexpr T& back() { return data_[(idx_+size_-1) & (capacity_-1)]; }
    SP_FORCEINLINE constexpr const T& back() const { return data_[(idx_+size_-1) & (capacity_-1)]; }
    SP_FORCEINLINE constexpr T& operator[](size_type pos) { return data_[(idx_+pos) & (capacity_-1)]; }
    SP_FORCEINLINE constexpr const T& operator[](size_type pos) const { return data_[(idx_+pos) & (capacity_-1)]; }
    SP_FORCEINLINE constexpr T* data() { return data_; }
    SP_FORCEINLINE constexpr const T* data() const { return data_; }
    SP_FORCEINLINE constexpr T* offset_data() { return data_ + idx_; }
    SP_FORCEINLINE constexpr const T* offset_data() const { return data_ + idx_; }

    SP_FORCEINLINE constexpr void operator=(type_param other){
        SP_IF_NOT_EXPECT(this==&other) return;
        _destroy_all();
        _deallocate();
        size_ = other.size_;
        capacity_ = other.capacity_;
        alloc_ = other.alloc_;
        idx_ = 0;
        SP_IF_NOT_EXPECT(capacity_==0){
            data_ = nullptr;
            return;
        }
        _alloc(other.capacity_);
        SP_IF_CONSTEXPR(_trivially_copyable){
            if(other.idx_ + other.size_ > other.capacity_){
                const size_type first_part = other.capacity_ - other.idx_;
                const size_type second_part = other.size_ - first_part;
                std::memcpy(data_, other.data_ + other.idx_, first_part * sizeof(T));
                std::memcpy(data_ + first_part, other.data_, second_part * sizeof(T));
            }else{
                std::memcpy(data_,other.data_+other.idx_,other.size_*sizeof(T));
            }
        }else{
            for(ull i = 0, j = other.idx_; i < size_; ++i){
                _construct(i,other.data_[j]);
                j = (j + 1) & (other.capacity_ - 1);
            }
        }
    }
    SP_FORCEINLINE constexpr void operator=(queue&& other){
        SP_IF_NOT_EXPECT(this==&other) return;
        _destroy_all();
        _deallocate();

        data_ = other.data_;
        size_ = other.size_;
        capacity_ = other.capacity_;
        alloc_ = sp::move(other.alloc_);
        idx_ = other.idx_;

        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
        other.idx_ = 0;
    }
    SP_FORCEINLINE constexpr bool operator==(type_param other) const{
        SP_IF_NOT_EXPECT(size_!=other.size_) return false;
        for(size_type k = 0, i = idx_, j = other.idx_; k < size_; ++k, i = (i + 1) & (capacity_ - 1), j = (j + 1) & (capacity_ - 1)){
            SP_IF_NOT_EXPECT(data_[i]!=other.data_[j]) return false;
        }
        return true;
    }
    SP_FORCEINLINE constexpr bool operator!=(type_param other) const{
        return !(*this==other);
    }
    SP_FORCEINLINE constexpr void swap(queue& other) noexcept{
        sp::swap(data_,other.data_);
        sp::swap(size_,other.size_);
        sp::swap(capacity_,other.capacity_);
        sp::swap(alloc_,other.alloc_);
        sp::swap(idx_,other.idx_);
    }
}; // class queue
} // namespace sp

#endif // ____SP_QUEUE____