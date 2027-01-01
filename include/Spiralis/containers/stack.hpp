#ifndef ____SP_STACK____
#define ____SP_STACK____
#pragma once
#include "../setup/init.hpp"
#include "../core/allocators.hpp"
namespace sp{
template <typename T, template <typename> class Alloc = sp::allocator>
class alignas(spt::get_allocator_alignment<Alloc<T>>()
? spt::get_allocator_alignment<Alloc<T>>()
: sp::max(alignof(Alloc<T>),sp::max(alignof(T*),alignof(size_type)))) stack{ // FILO
private:
    static constexpr bool _is_aligned = (spt::get_allocator_alignment<Alloc<T>>() ? 1 : 0);
    alignas((_is_aligned) ? spt::get_allocator_alignment<Alloc<T>>() : sp::max(alignof(Alloc<T>),sp::max(alignof(T*),alignof(size_type))))
    T* data_;
    size_type size_;
    size_type capacity_;
    SP_NO_UNIQUE_ADDRESS Alloc<T> alloc_;

    static constexpr bool _trivially_copyable = spt::is_trivially_copyable_v<T>;
    static constexpr bool _trivially_destructible = spt::is_trivially_destructible_v<T>;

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

    SP_FORCEINLINE constexpr void _destroy_all(){
        SP_IF_CONSTEXPR(!_trivially_destructible){
            _SP_APPLY_UNROLLED_(size_, _destroy(i));
        }
        size_ = 0;
    }

    void reallocate(size_type n){
        T* new_data = sp::allocator_traits<Alloc<T>>::allocate(alloc_,n);
        SP_IF_CONSTEXPR(_trivially_copyable) std::memcpy(new_data, data_, size_ * sizeof(T));
        else _SP_APPLY_UNROLLED_(size_,sp::allocator_traits<Alloc<T>>::construct(alloc_,new_data+i,sp::move(data_[i])));
        size_type new_size = size_;
        _destroy_all();
        _deallocate();
        capacity_ = n;
        data_ = new_data;
        size_ = new_size;
    }
public:
    constexpr stack() : data_(nullptr), size_(0), capacity_(0) {}
    constexpr stack(size_type init_cap) : size_(0){
        SP_IF_NOT_EXPECT(init_cap==0){
            data_ = nullptr;
            capacity_ = 0;
        }else{
            capacity_ = next_pow2(init_cap-1); // Can't underflow
            _alloc(capacity_);
        }
    }
    constexpr stack(std::initializer_list<T> list){
        size_type sz = list.size();
        SP_IF_NOT_EXPECT(sz==0){
            data_ = nullptr;
            capacity_ = 0;
            size_ = 0;
        }else{
            capacity_ = next_pow2(sz);
            _alloc(capacity_);
            for(const T& i : list){
                _construct(size_,i);
                ++size_;
            }
        }
    }
    constexpr stack(const stack& other) : size_(0), capacity_(other.capacity_), alloc_(other.alloc_){
        SP_IF_NOT_EXPECT(other.capacity_==0){
            data_ = nullptr;
            return;
        }
        _alloc(other.capacity_);
        SP_IF_CONSTEXPR(_trivially_copyable){
            std::memcpy(data_,other.data_,other.size_*sizeof(T));
            size_ = other.size_;
        }else{
            for(ull i = 0; i < other.size_; ++i){
                _construct(i,other.data_[i]);
                ++size_;
            }
        }
    }
    constexpr stack(stack&& other) noexcept : data_(other.data_), size_(other.size_), capacity_(other.capacity_), alloc_(sp::move(other.alloc_)){
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }
    SP_CONSTEXPR20 ~stack(){
        _destroy_all();
        _deallocate();
    }

    SP_FORCEINLINE SP_PURE constexpr size_type size() const { return size_; }
    SP_FORCEINLINE SP_PURE constexpr size_type capacity() const { return capacity_; }
    SP_FORCEINLINE SP_PURE constexpr bool is_empty() const { return size_ == 0; }
    SP_FORCEINLINE SP_PURE constexpr bool empty() const { return size_ == 0; }
    SP_FORCEINLINE constexpr const T* data() const { return data_; }
    SP_FORCEINLINE constexpr T* data() { return data_; }
    SP_FORCEINLINE constexpr const T& bottom() const { return data_[0]; }
    SP_FORCEINLINE constexpr T& bottom() { return data_[0]; }
    SP_FORCEINLINE constexpr const T& top() const { return data_[size_-1]; }
    SP_FORCEINLINE constexpr T& top() { return data_[size_-1]; }

    template <typename... Args>
    SP_FORCEINLINE constexpr stack& emplace(Args&&... args){
        SP_IF_NOT_EXPECT(size_>=capacity_) reallocate(next_pow2(capacity_));
        _construct(size_,sp::forward<Args>(args)...);
        ++size_;
        return *this;
    }
    SP_FORCEINLINE constexpr stack& push(const T& item) { return emplace(item); }
    SP_FORCEINLINE constexpr stack& push(T&& item) { return emplace(sp::move(item)); }

    SP_FORCEINLINE constexpr stack& pop(){
        _destroy(--size_);
        return *this;
    }
    SP_FORCEINLINE constexpr T pop_out(){
        T item = sp::move(data_[--size_]);
        _destroy(size_);
        return item;
    }

    SP_FORCEINLINE constexpr stack& clear(){
        _destroy_all();
        return *this;
    }

    SP_FORCEINLINE constexpr void operator=(const stack& other){
        SP_IF_NOT_EXPECT(this==&other) return;
        _destroy_all();
        _deallocate();
        capacity_ = other.capacity_;
        SP_IF_NOT_EXPECT(capacity_==0){
            data_ = nullptr;
            return;
        }
        _alloc(other.capacity_);
        SP_IF_CONSTEXPR(_trivially_copyable){
            std::memcpy(data_,other.data_,other.size_*sizeof(T));
            size_ = other.size_;
        }else{
            for(ull i = 0; i < other.size_; ++i){
                _construct(i,other.data_[i]);
                ++size_;
            }
        }
    }

    SP_FORCEINLINE constexpr void operator=(stack&& other) noexcept{
        SP_IF_NOT_EXPECT(this==&other) return;
        _destroy_all();
        _deallocate();

        data_ = other.data_;
        size_ = other.size_;
        capacity_ = other.capacity_;
        alloc_ = sp::move(other.alloc_);

        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    SP_FORCEINLINE constexpr bool operator==(const stack& other) const{
        SP_IF_NOT_EXPECT(size_!=other.size_) return false;
        _SP_APPLY_UNROLLED_(size_, SP_IF_NOT_EXPECT(data_[i]!=other.data_[i]) return false);
        return true;
    }
    SP_FORCEINLINE constexpr bool operator!=(const stack& other) const{
        return !(*this==other);
    }

    SP_FORCEINLINE constexpr void swap(stack& other) noexcept{
        sp::swap(data_,other.data_);
        sp::swap(size_,other.size_);
        sp::swap(capacity_,other.capacity_);
        sp::swap(alloc_,other.alloc_);
    }

}; // class stack
} // namespace sp
#endif // ____SP_STACK____