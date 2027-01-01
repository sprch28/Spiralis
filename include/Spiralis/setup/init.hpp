#ifndef ____SPIRALIS_INIT____
#define ____SPIRALIS_INIT____
#pragma once

#if defined(_WIN32) || defined(_WIN64)
    #include <apiset.h>
    #include <minwindef.h>
    #include <sysinfoapi.h>
#elif defined(__unix__) || defined(__APPLE__)
    #include <unistd.h>
#endif

// ===========================// ===========================// ===========================// ===========================
// THREE UNDERSCORES: SYSTEM DETECTION
// ---------------------------------------------------------------------------------------------------------------------

// must be little-endian system
#if defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__)
    #if __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
        #error "Big-endian is not supported."
    #endif
#else
    #error "Unable to determine endianness at compile-time"
#endif

#ifdef __cplusplus
    #if __cplusplus <= 201103L
        #define ___SP_CPP_VER___ 11
    #elif __cplusplus <= 201402L
        #define ___SP_CPP_VER___ 14
    #elif __cplusplus <= 201703L
        #define ___SP_CPP_VER___ 17
    #elif __cplusplus <= 202002L
        #define ___SP_CPP_VER___ 20
    #elif __cplusplus <= 202302L
        #define ___SP_CPP_VER___ 23
    #else
        #define ___SP_CPP_VER___ 26
    #endif
#else
    #error "Modern C++ not detected."
#endif

#if ___SP_CPP_VER___ < 14
    #error "Spiralis currently requires C++14 or higher."
#endif

// Compiler detection
#if defined(__clang__)
    #define ___SP_USING_COMPILER_CLANG___ 1
    #define ___SP_USING_COMPILER_GCC___ 0
    #define ___SP_USING_COMPILER_MSVC___ 0
    #define ___SP_USING_COMPILER_MINGW___ 0
    #define ___SP_USING_COMPILER_UNKNOWN___ 0
#elif defined(__GNUC__)
    #define ___SP_USING_COMPILER_CLANG___ 0
    #define ___SP_USING_COMPILER_GCC___ 1
    #define ___SP_USING_COMPILER_MSVC___ 0
    #define ___SP_USING_COMPILER_MINGW___ 0
    #define ___SP_USING_COMPILER_UNKNOWN___ 0
#elif defined(_MSC_VER)
    #define ___SP_USING_COMPILER_GCC___ 0
    #define ___SP_USING_COMPILER_CLANG___ 0
    #define ___SP_USING_COMPILER_MSVC___ 1
    #define ___SP_USING_COMPILER_MINGW___ 0
    #define ___SP_USING_COMPILER_UNKNOWN___ 0
#elif defined(__MINGW32__)
    #define ___SP_USING_COMPILER_GCC___ 0
    #define ___SP_USING_COMPILER_CLANG___ 0
    #define ___SP_USING_COMPILER_MSVC___ 0
    #define ___SP_USING_COMPILER_MINGW___ 1
    #define ___SP_USING_COMPILER_UNKNOWN___ 0
#else
    #define ___SP_USING_COMPILER_GCC___ 0
    #define ___SP_USING_COMPILER_CLANG___ 0
    #define ___SP_USING_COMPILER_MSVC___ 0
    #define ___SP_USING_COMPILER_MINGW___ 0
    #define ___SP_USING_COMPILER_UNKNOWN___ 1
#endif

// Platform detection
#if defined(_WIN32)
    #define ___SP_USING_PLATFORM_WINDOWS___ 1
    #define ___SP_USING_PLATFORM_LINUX___ 0
    #define ___SP_USING_PLATFORM_APPLE___ 0
    #define ___SP_USING_PLATFORM_UNKNOWN___ 0
#elif defined(__linux__)
    #define ___SP_USING_PLATFORM_WINDOWS___ 0
    #define ___SP_USING_PLATFORM_LINUX___ 1
    #define ___SP_USING_PLATFORM_APPLE___ 0
    #define ___SP_USING_PLATFORM_UNKNOWN___ 0
#elif defined(__APPLE__)
    #define ___SP_USING_PLATFORM_WINDOWS___ 0
    #define ___SP_USING_PLATFORM_LINUX___ 0
    #define ___SP_USING_PLATFORM_APPLE___ 1
    #define ___SP_USING_PLATFORM_UNKNOWN___ 0
#else
    #define ___SP_USING_PLATFORM_WINDOWS___ 0
    #define ___SP_USING_PLATFORM_LINUX___ 0
    #define ___SP_USING_PLATFORM_APPLE___ 0
    #define ___SP_USING_PLATFORM_UNKNOWN___ 1
#endif

// SIMD detection
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
    #if defined(__AVX512F__)
        #define ___SP_SIMD_LEVEL___ 5  // AVX-512
    #elif defined(__AVX2__)
        #define ___SP_SIMD_LEVEL___ 4  // AVX2
    #elif defined(__AVX__)
        #define ___SP_SIMD_LEVEL___ 3  // AVX
    #elif defined(__SSE4_1__)
        #define ___SP_SIMD_LEVEL___ 2  // SSE4.1
    #else
        #define ___SP_SIMD_LEVEL___ 1  // SSE/SSE2
    #endif
#elif defined(__aarch64__) || defined(_M_ARM64) || defined(__arm__) || defined(_M_ARM)
    #if defined(__ARM_FEATURE_SME)
        #define ___SP_SIMD_LEVEL___ 12 // ARM SME
    #elif defined(__ARM_FEATURE_SVE)
        #define ___SP_SIMD_LEVEL___ 11 // ARM SVE
    #else
        #define ___SP_SIMD_LEVEL___ 10 // NEON
    #endif
#endif



// ===========================// ===========================// ===========================// ===========================
// TWO UNDERSCORES: COMPILE-TIME CONFIGURATIONS
// ---------------------------------------------------------------------------------------------------------------------
#ifndef __SP_LIKELY__
    #define __SP_LIKELY__ 1
#endif
#ifndef __SP_UNROLL_LOOPS__
    #define __SP_UNROLL_LOOPS__ 0
#endif
#ifndef __SP_DEFAULT_MAP_TRAITS__
    #define __SP_DEFAULT_MAP_TRAITS__ 1, 75, sp::basic_hash, sp::allocator
#endif
#ifndef __SP_DEFAULT_SAFETY_LEVEL__
    #define __SP_DEFAULT_SAFETY_LEVEL__ 1
#endif
#ifndef __SP_SIZE_TYPE__
    #define __SP_SIZE_TYPE__ decltype(sizeof(0))
#endif
#ifndef __SP_IO_BUFFER_SIZE__
    #define __SP_IO_BUFFER_SIZE__ 32768 // 1 << 15
#endif
#ifndef __SP_HBA_DEFAULT_COMPRESS__
    #define __SP_HBA_DEFAULT_COMPRESS__ true
#endif
#ifndef __SP_HBA_NUM_LAYERS__
    #define __SP_HBA_NUM_LAYERS__ 3
#endif

// Application of configurations
#if __SP_LIKELY__ == 1
    #define _SP_LIKELY_   [[likely]]
    #define _SP_UNLIKELY_ [[unlikely]]
#else
    #define _SP_LIKELY_
    #define _SP_UNLIKELY_
#endif

#if __SP_UNROLL_LOOPS__ == 1
    #define IF_UNROLL(...)   __VA_ARGS__
    #define IF_NO_UNROLL(...)
#else
    #define IF_UNROLL(...)
    #define IF_NO_UNROLL(...) __VA_ARGS__
#endif

// define ull and ll in global namespace
#ifndef __SP_GLOBAL_NAMESPACE_ULL__
    #define __SP_GLOBAL_NAMESPACE_ULL__ 1
#else
    #define __SP_GLOBAL_NAMESPACE_ULL__ 0
#endif

#ifndef __SP_DEFAULT_SOCKET_BUF_SIZE__
    #define __SP_DEFAULT_SOCKET_BUF_SIZE__ (1024 * 1024)
#endif



// ===========================// ===========================// ===========================// ===========================
// ONE UNDERSCORE: INTERNAL HELPERS
// ---------------------------------------------------------------------------------------------------------------------

// ===========================
// Manual loop unrolling
#ifndef _SP_APPLY_UNROLLED_
#define _SP_APPLY_UNROLLED_(loop_until, operation) \
    do { \
        IF_UNROLL( unsigned long long __i = 0; for (; __i + 3 < loop_until; __i += 4) { \
            { unsigned long long i = __i; operation; } { unsigned long long i = __i + 1; operation; } \
            { unsigned long long i = __i + 2; operation; } { unsigned long long i = __i + 3; operation; } \
        } while (__i < loop_until) { unsigned long long i = __i; operation; __i++; } ) \
        IF_NO_UNROLL( for (unsigned long long i = 0; i < loop_until; i++) { operation; } ) \
    } while (0)
#endif

#ifndef _SP_NP_APPLY_UNROLLED_
    #if !(___SP_USING_COMPILER_GNU___ || ___SP_USING_COMPILER_CLANG___)
        #define _SP_NP_APPLY_UNROLLED_(loop_until, operation) _SP_APPLY_UNROLLED_(loop_until,operation)
    #else
        #define _SP_NP_APPLY_UNROLLED_(loop_until, operation) do { for(ull i = 0; i < loop_until; ++i) { operation; } }while(0);
    #endif
#endif

#ifndef _SP_EXPLICIT_UNROLLED_
#define _SP_EXPLICIT_UNROLLED_(loop_var, start_value, loop_until, operation) \
    do { \
        IF_UNROLL( unsigned long long __i = start_value; for (; __i + 3 < loop_until; __i += 4) { \
            { unsigned long long loop_var = __i; operation; } { unsigned long long loop_var = __i + 1; operation; } \
            { unsigned long long loop_var = __i + 2; operation; } { unsigned long long loop_var = __i + 3; operation; } \
        } while (__i < loop_until) { unsigned long long loop_var = __i; operation; __i++; } ) \
        IF_NO_UNROLL( for (unsigned long long loop_var = start_value; loop_var < loop_until; loop_var++) { operation; } ) \
    } while (0)
#endif

// Prefetching
#if ___SP_USING_COMPILER_GCC__ || ___SP_USING_COMPILER_CLANG___
    #define _SP_PREFETCH_(addr, rw, locality) __builtin_prefetch(addr, rw, locality)
#elif ___SP_USING_COMPILER_MSVC___
    #include <immintrin.h>
    #define _SP_PREFETCH_(addr, rw, locality) _mm_prefetch((const char*)(addr), _MM_HINT_T0)
#else
    #define _SP_PREFETCH_(addr, rw, locality)
#endif

// Alignment
#if ___SP_USING_COMPILER_GCC___ || ___SP_USING_COMPILER_CLANG___
    #define _SP_ASSUME_ALIGNED_(ptr, alignment) \
        ((decltype(ptr))__builtin_assume_aligned((ptr), (alignment)))
#elif ___SP_USING_COMPILER_MSVC___
    #define _SP_ASSUME_ALIGNED_(ptr, alignment) \
        (__assume(((uintptr_t)(ptr) & ((alignment) - 1)) == 0), (ptr))
#else
    #define _SP_ASSUME_ALIGNED_(ptr, alignment) (ptr)
#endif

// IO Access
#define _SP_GRANT_IO_ACCESS_ \
    friend class ::sp::IO; \
    template <short __t, template <typename> class __Alloc, bool __u> friend class string_impl; \
    template <typename __t, typename __U> friend struct spt::has_getSpiralMessage; \
    template <typename __t, typename __U> friend struct spt::has_getSpiralBinary;



// ===========================// ===========================// ===========================// ===========================
// NO UNDERSCORES: COMPILER ATTRIBUTES & UTILITIES
// ---------------------------------------------------------------------------------------------------------------------
#define SP_MO_RELAXED __ATOMIC_RELAXED
#define SP_MO_ACQUIRE __ATOMIC_ACQUIRE
#define SP_MO_RELEASE __ATOMIC_RELEASE
#define SP_MO_ACQUIRE_RELEASE __ATOMIC_ACQ_REL
#define SP_MO_SEQUENTIALLY_CONSISTENT __ATOMIC_SEQ_CST

#if ___SP_USING_COMPILER_CLANG___
    #define SP_OPTIMIZE_LOOP _Pragma("clang loop vectorize(enable) interleave(enable)")
    #define SP_UNROLL        _Pragma("clang loop unroll(enable)")
#elif ___SP_USING_COMPILER_GNU___
    #define SP_OPTIMIZE_LOOP _Pragma("GCC ivdep")
    #define SP_UNROLL        _Pragma("GCC unroll 4")
#elif ___SP_USING_COMPILER_MSVC___
    #define SP_OPTIMIZE_LOOP _Pragma("loop(ivdep)")
    #define SP_UNROLL
#else
    #define SP_OPTIMIZE_LOOP
    #define SP_UNROLL
#endif

// Core attributes
#define SP_NODISCARD [[nodiscard]]
#if ___SP_USING_COMPILER_MSVC___ && (_MSC_VER >= 1929)
    #define SP_NO_UNIQUE_ADDRESS [[msvc::no_unique_address]]
#elif defined(__has_cpp_attribute) && __has_cpp_attribute(no_unique_address) >= 201803L
    #define SP_NO_UNIQUE_ADDRESS [[no_unique_address]]
#else
    #define SP_NO_UNIQUE_ADDRESS
#endif

#if ___SP_USING_COMPILER_GCC__ || ___SP_USING_COMPILER_CLANG___
    // Forces function inlining
    #define SP_FORCEINLINE      __attribute__((always_inline)) inline
    // Ensures functions will not be inlined.
    #define SP_NOINLINE         __attribute__((noinline))
    // Signal the function is expected frequently: optimize aggressively and take up more I-cache space
    #define SP_HOT              __attribute__((hot))
    // Function is rarely called: Don't optimize heaviliy and leave more room in the I-cache
    #define SP_COLD             __attribute__((cold))
    // Return value can be affected by global variables and parameters
    #define SP_PURE             __attribute__((pure))
    // Return value can only be affected by parameters
    #define SP_CONST            __attribute__((const))
    // Pull instructions of all called functions into the flattened function (essentially reverse-inlining)
    #define SP_FLATTEN          __attribute__((flatten))
    // Disable compiler optimizations for the function
    #define SP_OPTNONE          __attribute__((optnone))
    // Returns a pointer that will never be nullptr
    #define SP_RETURNS_NONNULL  __attribute__((returns_nonnull))
    // Returns a pointer to data that isn't pointed to by anything else
    #define SP_MALLOC           __attribute__((malloc))
    // Informs compiler that returned pointer is aligned to n bytes
    #define SP_ALLOC_ALIGN(n)   __attribute__((alloc_align(n)))
    // No pointer side effects: Can unroll more aggressively
    #define SP_RESTRICT         __restrict__
    // (Hardly practical) can affect global variables of other files, but not this one
    // Will not call back into current translation unit
    #define SP_LEAF             __attribute__((leaf))
    // Eliminates structure padding
    #define SP_PACKED             __attribute__((packed))

    // Guarantees zero-overhead tail-call recursion/dispatching by recycling the stack frame. Hard error if impossible
    #define SP_MUSTTAIL __attribute__((musttail))

    // Disables background sanitizers (ASan/TSan) inside this scope to run custom raw memory arithmetic safely
    #define SP_NOSANITIZE(checker) __attribute__((no_sanitize(checker)))

    #if defined(__clang__)
        #define SP_DIAGNOSE_ERROR(cond, msg) __attribute__((diagnose_if(cond, msg, "error")))
        #define SP_DIAGNOSE_WARN(cond, msg) __attribute__((diagnose_if(cond, msg, "warning")))
    #else
        #define SP_DIAGNOSE_ERROR(cond, msg)
        #define SP_DIAGNOSE_WARN(cond, msg)
    #endif

    // Tells the compiler that execution can branch back into existence here out of order
    #define SP_RETURNS_TWICE __attribute__((returns_twice))

    // Bypasses regular C++ ABI pointer rules to pass custom wrapper objects directly inside physical CPU registers
    #if defined(__clang__)
        #define SP_TRIVIAL_ABI __attribute__((trivial_abi))
    #else
        #define SP_TRIVIAL_ABI
    #endif

    #if __SP_LIKELY__ == 1
        #define SP_EXPECT(expr, cond)   __builtin_expect((expr), (cond))
        #define SP_IF_EXPECT(expr)      if (__builtin_expect((expr), true)) [[likely]]
        #define SP_IF_NOT_EXPECT(expr)  if (__builtin_expect((expr), false)) [[unlikely]]
    #else
        #define SP_EXPECT(expr, cond)   (expr)
        #define SP_IF_EXPECT(expr)      if ((expr))
        #define SP_IF_NOT_EXPECT(expr)  if ((expr))
    #endif

#elif ___SP_USING_COMPILER_MSVC___
    #include <sal.h>
    #define SP_MALLOC
    #define SP_ALLOC_ALIGN(n)
    #define SP_HOT
    #define SP_COLD
    #define SP_PURE
    #define SP_LEAF
    #define SP_FORCEINLINE      __forceinline
    #define SP_NOINLINE         __declspec(noinline)
    #define SP_CONST            __declspec(noalias)
    #define SP_FLATTEN          inline
    #define SP_OPTNONE          __declspec(noinline)
    #define SP_RETURNS_NONNULL  _Ret_notnull_
    #define SP_RESTRICT         __restrict
    #define SP_EXPECT(expr, cond)   (expr)
    #define SP_PACKED

    #define SP_MUSTTAIL 
    #define SP_NOSANITIZE(checker)
    #define SP_DIAGNOSE_ERROR(cond, msg)
    #define SP_DIAGNOSE_WARN(cond, msg)
    #define SP_RETURNS_TWICE
    #define SP_TRIVIAL_ABI

    #if __SP_LIKELY__ == 1
        #define SP_IF_EXPECT(expr)      if ((expr)) [[likely]]
        #define SP_IF_NOT_EXPECT(expr)  if ((expr)) [[unlikely]]
    #else
        #define SP_IF_EXPECT(expr)      if ((expr))
        #define SP_IF_NOT_EXPECT(expr)  if ((expr))
    #endif

#else
    #define SP_FORCEINLINE
    #define SP_FLATTEN      inline
    #define SP_NOINLINE
    #define SP_HOT
    #define SP_COLD
    #define SP_PURE
    #define SP_CONST
    #define SP_OPTNONE
    #define SP_RETURNS_NONNULL
    #define SP_MALLOC
    #define SP_ALLOC_ALIGN(n)
    #define SP_RESTRICT
    #define SP_LEAF
    #define SP_PACKED
    #define SP_EXPECT(expr, cond)   (expr)
    #define SP_IF_EXPECT(expr)      if (expr)
    #define SP_IF_NOT_EXPECT(expr)  if (expr)

    #define SP_MUSTTAIL
    #define SP_NOSANITIZE(checker)
    #define SP_DIAGNOSE_ERROR(cond, msg)
    #define SP_DIAGNOSE_WARN(cond, msg)
    #define SP_RETURNS_TWICE
    #define SP_TRIVIAL_ABI
#endif


// Function signature helpers
#define _SP_FUNC_NI_   SP_NODISCARD SP_FORCEINLINE
#define _SP_FUNC_NIF_  SP_NODISCARD SP_FORCEINLINE SP_FLATTEN
#define _SP_FUNC_NIFH_ SP_NODISCARD SP_FORCEINLINE SP_FLATTEN SP_HOT
#define _SP_FUNC_NP_   SP_NODISCARD SP_PURE
#define _SP_FUNC_NIP_  SP_NODISCARD SP_FORCEINLINE SP_PURE
#define _SP_FUNC_NIFP_ SP_NODISCARD SP_FORCEINLINE SP_FLATTEN SP_PURE
#define _SP_FUNC_FH_   SP_FLATTEN SP_HOT
#define _SP_FUNC_FHP_  SP_FLATTEN SP_HOT SP_PURE
#define _SP_FUNC_FI_   SP_FLATTEN SP_FORCEINLINE
#define _SP_FUNC_HF_   SP_HOT SP_FLATTEN
#define _SP_FUNC_NFO_  SP_NODISCARD SP_FORCEINLINE
#define _SP_FUNC_NFORN_ _SP_FUNC_NFO_ SP_RETURNS_NONNULL
#define _SP_FUNC_NFOP_  _SP_FUNC_NFO_ SP_PURE

#if ___SP_CPP_VER___ >= 17
    #define SP_IF_CONSTEXPR(expr) if constexpr((expr))
    #define SP_INLINE17 inline
#else
    #define SP_IF_CONSTEXPR(expr) if((expr))
    #define SP_INLINE17
#endif

#if ___SP_CPP_VER___ >= 23
    #define SP_CONSTEXPR23 constexpr
    #define SP_CONSTEXPR20 constexpr
#elif ___SP_CPP_VER___ >= 20
    #define SP_CONSTEXPR23
    #define SP_CONSTEXPR20 constexpr
#else
    #define SP_CONSTEXPR23
    #define SP_CONSTEXPR20
#endif

#if ___SP_USING_COMPILER_CLANG___
    #define SP_PRAGMA_UNROLL _Pragma("clang loop unroll(enable)")
#elif ___SP_USING_COMPILER_GNU___
    #define SP_PRAGMA_UNROLL _Pragma("GCC unroll 4")
#elif ___SP_USING_COMPILER_MSVC___
    #define SP_PRAGMA_UNROLL 
#else
    #define SP_PRAGMA_UNROLL
#endif

// ===========================// ===========================// ===========================// ===========================
// VARIABLES AND UTILITY FUNCTIONS
// ---------------------------------------------------------------------------------------------------------------------

namespace sp {
    typedef unsigned long long ull;
    typedef long long ll;
    // Forward declarations
    enum Device { CPU, GPU };
    class IO;

    using size_type = __SP_SIZE_TYPE__;
    using ptrdiff_t = decltype(static_cast<int*>(nullptr) - static_cast<int*>(nullptr));
    using nullptr_t = decltype(nullptr);

    // Page size
    SP_FORCEINLINE ull get_system_page_size() {
    #if defined(_WIN32) || defined(_WIN64)
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        return si.dwPageSize;
    #elif defined(__unix__) || defined(__APPLE__)
        return static_cast<ull>(sysconf(_SC_PAGESIZE));
    #else
        return 4096;
    #endif
    }

    // Cache line size
    #if defined(__s390x__) || defined(__zarch__)
        constexpr ull sp_cache_line_size = 256ULL;
    #elif defined(__ia64__) || defined(_M_IA64) || defined(__powerpc__) || defined(__ppc__)
        constexpr ull sp_cache_line_size = 128ULL;
    #else
        constexpr ull sp_cache_line_size = 64ULL;
    #endif

    static constexpr size_type npos = (size_type)(-1);
} // namespace sp

#if __SP_GLOBAL_NAMESPACE_ULL__ == 1
    typedef sp::ull ull;
    typedef sp::ll ll;
#endif

typedef sp::size_type size_type;

// -----------------------------------------------------------------------
#endif // ____SPIRALIS_INIT____