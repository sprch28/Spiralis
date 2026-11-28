#ifndef ____SP_ALLOCATORS____
#define ____SP_ALLOCATORS____
#pragma once
#include "../setup/init.hpp"
#include "../core/type_traits.hpp"
#include "../core/malloc.hpp"

#include <iostream>
#include <stdlib.h>

#if ___SP_USING_PLATFORM_WINDOWS___
    #include <windows.h>
#else
    #include <sys/mman.h>
#endif

#if ___SP_USING_PLATFORM_APPLE___
    #include <mach/arm/vm_param.h>
#endif

namespace sp {
    struct placement_tag {};
    
    template <typename _Alloc, typename = void> struct allocator_ext{
        static constexpr ull true_capacity(ull n) noexcept { return n; }
    };
    template <typename _Alloc> struct allocator_ext<_Alloc, spt::void_t<decltype(_Alloc::capacity_for(spt::declval<ull>()))>>{
        static constexpr ull true_capacity(ull n) noexcept { return _Alloc::capacity_for(n); }
    };
}

inline void* operator new(decltype(sizeof(0)), sp::placement_tag, void* ptr) noexcept{
    return ptr;
}

inline void operator delete(void*, sp::placement_tag, void*) noexcept {}


namespace sp{

class _spiral_alloc_traits{
public:
    // Optimization flag: if a type is trivially copyable, containers can bypass 
    // individual copy/move construction loops and use raw memory operations (e.g., std::memcpy).
    static constexpr bool can_avoid_construct_on_trivially_copyable = true;

    // Bitwise movable flag: indicates whether objects stored by the allocator can be 
    // safely relocated in memory using raw copies (std::memmove / std::memcpy) rather than 
    // invoking individual move constructors and destructors.
    static constexpr bool is_bitwise_movable = false;

    // No-throw allocation flag: specifies whether the allocate() method is guaranteed 
    // never to throw an exception (e.g., returning nullptr or terminating instead of throwing bad_alloc).
    static constexpr bool is_nothrow_allocate = false; 

    // Stateless flag: indicates the allocator instance holds zero internal state (no pointers, 
    // sizes, or custom metadata), allowing containers to apply the Empty Base Optimization (EBO) to save storage space.
    static constexpr bool is_stateless = true;  

    // In-place growth flag: tells the container whether the allocator can expand an 
    // existing memory block in-place (leveraging OS extensions like mremap or VirtualAlloc) 
    // to avoid the overhead of reallocating, copying, and freeing.
    static constexpr bool supports_in_place_grow = false; 

    // Thread safety flag: declares whether allocate() and deallocate() can be 
    // invoked concurrently from multiple threads without requiring external locking mechanisms.
    static constexpr bool is_thread_safe = false; 
};


template <typename Alloc>
struct allocator_traits : public _spiral_alloc_traits{
    using allocator_type = Alloc;
    using value_type = typename Alloc::value_type;

    using pointer       = typename Alloc::value_type*; 
    using const_pointer = const typename Alloc::value_type*;
    using size_type     = __SP_SIZE_TYPE__;
    using difference_type = ptrdiff_t;

    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // SAFE DETECTION-BASED OPTIMIZATION TRAITS
    // Each detector checks if Alloc defines the flag; otherwise, it falls back to _spiral_alloc_traits defaults.

    template <typename A> using _triv_copy_t = spt::bool_constant<A::can_avoid_construct_on_trivially_copyable>;
    using can_avoid_construct_on_trivially_copyable = typename spt::detected_or<spt::bool_constant<_spiral_alloc_traits::can_avoid_construct_on_trivially_copyable>, _triv_copy_t, Alloc>::type;

    template <typename A> using _bitwise_movable_t = spt::bool_constant<A::is_bitwise_movable>;
    using is_bitwise_movable = typename spt::detected_or<spt::bool_constant<_spiral_alloc_traits::is_bitwise_movable>, _bitwise_movable_t, Alloc>::type;

    template <typename A> using _nothrow_alloc_t = spt::bool_constant<A::is_nothrow_allocate>;
    using is_nothrow_allocate = typename spt::detected_or<spt::bool_constant<_spiral_alloc_traits::is_nothrow_allocate>, _nothrow_alloc_t, Alloc>::type;

    template <typename A> using _stateless_t = spt::bool_constant<A::is_stateless>;
    using is_stateless = typename spt::detected_or<spt::bool_constant<_spiral_alloc_traits::is_stateless>, _stateless_t, Alloc>::type;

    template <typename A> using _in_place_grow_t = spt::bool_constant<A::supports_in_place_grow>;
    using supports_in_place_grow = typename spt::detected_or<spt::bool_constant<_spiral_alloc_traits::supports_in_place_grow>, _in_place_grow_t, Alloc>::type;

    template <typename A> using _thread_safe_t = spt::bool_constant<A::is_thread_safe>;
    using is_thread_safe = typename spt::detected_or<spt::bool_constant<_spiral_alloc_traits::is_thread_safe>, _thread_safe_t, Alloc>::type;

    static constexpr bool can_avoid_construct_on_trivially_copyable_v = can_avoid_construct_on_trivially_copyable::value;
    static constexpr bool is_bitwise_movable_v = is_bitwise_movable::value;
    static constexpr bool is_nothrow_allocate_v = is_nothrow_allocate::value;
    static constexpr bool is_stateless_v = is_stateless::value;
    static constexpr bool supports_in_place_grow_v = supports_in_place_grow::value;
    static constexpr bool is_thread_safe_v = is_thread_safe::value;

    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // SAFE DETECTION-BASED ALLOCATOR TRAITS

    template <typename A> using _copy_assign_t = typename A::propagate_on_container_copy_assignment;
    using propagate_on_container_copy_assignment = typename spt::detected_or<spt::false_type, _copy_assign_t, Alloc>::type;

    template <typename A> using _move_assign_t = typename A::propagate_on_container_move_assignment;
    using propagate_on_container_move_assignment = typename spt::detected_or<spt::false_type, _move_assign_t, Alloc>::type;

    template <typename A> using _swap_t = typename A::propagate_on_container_swap;
    using propagate_on_container_swap = typename spt::detected_or<spt::false_type, _swap_t, Alloc>::type;

    template <typename A> using _is_equal_t = typename A::is_always_equal;
    using is_always_equal = typename spt::detected_or<spt::bool_constant<spt::is_empty_v<Alloc>>, _is_equal_t, Alloc>::type;

    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // SELECT ON CONTAINER COPY CONSTRUCTION

    template <typename A>
    using _select_on_copy_expr = decltype(spt::declval<const A&>().select_on_container_copy_construction());

    static SP_FORCEINLINE Alloc select_on_container_copy_construction(const Alloc& a){
        return _select_on_copy_impl(spt::is_detected<_select_on_copy_expr, Alloc>{}, a);
    }
    template <typename A>
    static SP_FORCEINLINE Alloc _select_on_copy_impl(spt::true_type, const A& a){
        return a.select_on_container_copy_construction();
    }
    template <typename A>
    static SP_FORCEINLINE Alloc _select_on_copy_impl(spt::false_type, const A& a){
        return A(a);
    }

    // =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // EXPRESSION DETECTORS

    template <typename A, typename T, typename... Args>
    using construct_expr = decltype(spt::declval<A>().construct(spt::declval<T*>(), spt::declval<Args>()...));

    template <typename A, typename T>
    using destroy_expr = decltype(spt::declval<A>().destroy(spt::declval<T*>()));

    template <typename U, typename... Args>
    static SP_FORCEINLINE void construct(Alloc& a, U* p, Args&&... args){
        construct_impl(spt::is_detected<construct_expr, Alloc, U, Args...>{}, a, p, sp::forward<Args>(args)...);
    }
    template <typename U, typename... Args>
    static SP_FORCEINLINE void construct_impl(spt::true_type, Alloc& a, U* p, Args&&... args){
        a.construct(p, sp::forward<Args>(args)...);
    }
    template <typename U, typename... Args>
    static SP_FORCEINLINE void construct_impl(spt::false_type, Alloc&, U* p, Args&&... args){
        ::new (static_cast<void*>(p)) U(sp::forward<Args>(args)...);
    }

    template <typename T>
    static SP_FORCEINLINE void destroy(Alloc& a, T* p){
        destroy_impl(spt::is_detected<destroy_expr, Alloc, T>{}, a, p);
    }
    template <typename T>
    static SP_FORCEINLINE void destroy_impl(spt::true_type, Alloc& a, T* p) { a.destroy(p); }
    template <typename T>
    static SP_FORCEINLINE void destroy_impl(spt::false_type, Alloc&, T* p) { p->~T(); }

    SP_NODISCARD SP_FORCEINLINE static pointer allocate(Alloc& a, size_type n){
        return a.allocate(n);
    }

    SP_FORCEINLINE static void deallocate(Alloc& a, pointer p, size_type n) noexcept{
        a.deallocate(p, n);
    }

    template <typename A, typename Ptr, typename Size>
    using in_place_grow_expr = decltype(A::in_place_grow(spt::declval<Ptr>(), spt::declval<Size>(), spt::declval<Size>()));

    template <typename Ptr, typename Size>
    static SP_FORCEINLINE bool in_place_grow(Alloc& a, Ptr p, Size old_n, Size new_n) noexcept {
        return in_place_grow_impl(spt::is_detected<in_place_grow_expr, Alloc, Ptr, Size>{}, a, p, old_n, new_n);
    }

    template <typename Ptr, typename Size>
    static SP_FORCEINLINE bool in_place_grow_impl(spt::true_type, Alloc& a, Ptr p, Size old_n, Size new_n) noexcept {
        return Alloc::in_place_grow(p, old_n, new_n);
    }

    template <typename Ptr, typename Size>
    static SP_FORCEINLINE bool in_place_grow_impl(spt::false_type, Alloc&, Ptr, Size, Size) noexcept {
        return false;
    }
};


template <typename T>
class allocator : public _spiral_alloc_traits{
public:
    using value_type = T;
    constexpr allocator() noexcept = default;
    template <typename U>
    constexpr allocator(const allocator<U>&) noexcept {}

    constexpr T* allocate(size_type n){
        #if !__has_include(<sys/mman.h>)
            void* p = std::malloc(n * sizeof(T));
        #else
            void* p = sp::malloc(n * sizeof(T));
        #endif
        SP_IF_NOT_EXPECT(!p && n != 0) { /*std::cout << "ERROR: Could not allocate in sp::allocator\nRequested bytes: " << n << std::endl;*/ throw std::bad_alloc(); }
        return static_cast<T*>(p);
    }

    constexpr void deallocate(T* p, size_type n)noexcept{
        #if !__has_include(<sys/mman.h>)
            std::free(p);
        #else
            sp::free(p);
        #endif
    }
    static constexpr size_type get_alignment() { return 0; }
    SP_CONSTEXPR20 ~allocator() noexcept = default;

    static constexpr bool is_thread_safe = true; 
};

template <typename T>
class aligned_allocator : public _spiral_alloc_traits{
public:
    using value_type = T;

    constexpr aligned_allocator() noexcept = default;
    template <typename U>
    constexpr aligned_allocator(const aligned_allocator<U>&) noexcept {}

    constexpr T* allocate(size_type n){
        SP_IF_NOT_EXPECT(n==0) return nullptr;
        ull bytes = (sizeof(T) * n + sp_cache_line_size - 1) & ~(sp_cache_line_size - 1);
        void* p = nullptr;
    #if ___SP_USING_PLATFORM_APPLE___ || ___SP_USING_PLATFORM_LINUX___
        p = ::aligned_alloc(sp_cache_line_size, bytes);
    #else
        p = _aligned_malloc(bytes, sp_cache_line_size);
    #endif
    SP_IF_NOT_EXPECT(p == nullptr && n != 0) throw std::bad_alloc();
        return static_cast<T*>(p);
    }

    constexpr void deallocate(T* p, size_type n)noexcept{
    #if defined(_MSC_VER) || defined(__MINGW32__)
        _aligned_free(p);
    #else
        std::free(p);
    #endif
    }

    static constexpr size_type get_alignment() { return sp_cache_line_size; }
    SP_CONSTEXPR20 ~aligned_allocator() noexcept = default;

    static constexpr bool is_thread_safe = true;
};

template <typename T>
class page_allocator : public _spiral_alloc_traits{
public:
    using value_type = T;

    constexpr page_allocator() noexcept = default;
    template <typename U>
    constexpr page_allocator(const page_allocator<U>&) noexcept {}
    
    static constexpr size_type capacity_for(size_type n) noexcept {
        SP_IF_NOT_EXPECT(n == 0) return 0;
        size_type requested_bytes = n * sizeof(T);
        size_type allocated_bytes = (requested_bytes + 4095) & ~4095; // Align to nearest 4096 bytes (page size)
        return allocated_bytes / sizeof(T);
    }

    constexpr T* allocate(size_type n) {
        SP_IF_NOT_EXPECT(n == 0) return nullptr;
        size_type bytes = (n * sizeof(T) + 4095) & ~4095;
        
    #if ___SP_USING_PLATFORM_WINDOWS___
        void* ptr = VirtualAlloc(nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    #else
        void* ptr = mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        SP_IF_NOT_EXPECT(ptr == MAP_FAILED) ptr = nullptr;
    #endif
        SP_IF_NOT_EXPECT(!ptr) throw std::bad_alloc();
        return static_cast<T*>(ptr);
    }

    constexpr void deallocate(T* p, size_type n) noexcept {
        SP_IF_NOT_EXPECT(!p) return;
        size_type bytes = (n * sizeof(T) + 4095) & ~4095;
    #if ___SP_USING_PLATFORM_WINDOWS___
        VirtualFree(p, 0, MEM_RELEASE);
    #else
        munmap(static_cast<void*>(p), bytes);
    #endif
    }

    static constexpr bool in_place_grow(T* p, size_type old_n, size_type new_n) noexcept {
        SP_IF_NOT_EXPECT(!p || new_n <= old_n) return false;

        size_type old_bytes = (old_n * sizeof(T) + 4095) & ~4095;
        size_type new_bytes = (new_n * sizeof(T) + 4095) & ~4095;

    #if ___SP_USING_PLATFORM_WINDOWS___
        // Windows VirtualAlloc requires separate reservation logic for true in-place growth,
        // so we return false here to safely fall back to standard reallocate.
        return false;
    #elif ___SP_USING_PLATFORM_LINUX___
        // Linux mremap with MREMAP_MAYMOVE = 0 forces failure if the block cannot expand in-place.
        void* resized = mremap(static_cast<void*>(p), old_bytes, new_bytes, 0);
        return resized != MAP_FAILED;
    #else
        return false;
    #endif
    }

    static constexpr size_type get_alignment() { return 4096; }
    SP_CONSTEXPR20 ~page_allocator() noexcept = default;

    static constexpr bool supports_in_place_grow = true;
    static constexpr bool is_thread_safe = true;
};

template <typename T, typename U>
bool operator==(const page_allocator<T>&, const page_allocator<U>&) noexcept { return true; }
template <typename T, typename U>
bool operator!=(const page_allocator<T>&, const page_allocator<U>&) noexcept { return false; }

#if ___SP_CPP_VER___ >= 17

template <typename T, size_type N>
class unbinded_stack_allocator : public _spiral_alloc_traits{
private:
    alignas(T) char buffer[N * sizeof(T)];
    size_type offset = 0;
public:
    using value_type = T;
    //using size_type = __SP_SIZE_TYPE__;
    
    constexpr unbinded_stack_allocator() = default;
    
    constexpr unbinded_stack_allocator(const unbinded_stack_allocator&) noexcept : offset(0) {}
    constexpr unbinded_stack_allocator(unbinded_stack_allocator&&) noexcept : offset(0) {}
    constexpr unbinded_stack_allocator& operator=(const unbinded_stack_allocator&) noexcept { offset = 0; return *this; }
    constexpr unbinded_stack_allocator& operator=(unbinded_stack_allocator&&) noexcept { offset = 0; return *this; }

    static constexpr size_type capacity_for(size_type n) noexcept { return N; }
    
    SP_FORCEINLINE constexpr T* allocate(size_type n) {
        size_type bytes_requested = n * sizeof(T);
        SP_IF_NOT_EXPECT(offset + bytes_requested > sizeof(buffer)) { throw std::bad_alloc(); }
        void* raw_ptr = (void*)(&buffer[offset]);
        offset += bytes_requested;
        return static_cast<T*>(raw_ptr);
    }
    
    constexpr void deallocate(T* p, size_type n) noexcept{}
    SP_CONSTEXPR20 ~unbinded_stack_allocator() noexcept = default;

    static constexpr bool is_stateless = false;
};
template <ull N = 1024>
struct binded_stack_allocator {
    template <typename T>
    using r = typename sp::bind_alloc<sp::unbinded_stack_allocator, N>::template r<T>; // r for rebind
};

template <ull N = 1024>
using stack_alloc = binded_stack_allocator<N>;

#endif
}; // namespace sp
#endif // ____SP_ALLOCATORS____