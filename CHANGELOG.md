# Changelog

## [Unreleased]

---

## Next commit:
* `include/Spiralis/containers/deque`, `include/Spiralis/containers/priority_queue`
* `include/Spiralis/io/io_files/io_text`

## 2026-12-31: First of three planned commits

### New additions - `include/Spiralis/setup/init.hpp`
Now includes by default:
* `core/atomics.hpp`
* `containers/fixed_queue.hpp`
* `containers/queue.hpp`
* `containers/stack.hpp`

### Added - `include/Spiralis/core/atomics.hpp`
Atomic class in the new file:
* Atomic loads and stores using compiler intrinsics
* Atomic compare and swap (CAS) for lock-free data structures

### Added - `include/Spiralis/containers/stack.hpp`
Stack class (FILO) with a data pointer, size count, and capacity count. O(1) access anywhere.
### Class Methods
* Constructors:
  * `stack()`
  * `stack(const stack&)`
  * `stack(stack&&)`
  * `stack(size_type init_cap)`
  * `stack(std::initializer_list<T>)`
* `push`, `pop`, `emplace` identical to the STL
* `pop_out`: returns popped element
* Access methods:
  * `size()`, `capacity()`, `is_empty()`, `empty()` (*alias for is_empty*)
  * `top()`, `bottom()`, `data()`
* Operator overloads:
  * `operator=(const stack&)`, `operator=(stack&&)`
  * `operator==(const stack&)`, `operator!=(const stack&)`
* Additional Methods:
  `swap(stack&)`
  `clear()`

### Added - `include/Spiralis/containers/queue.hpp`
Queue class (FIFO) backed by a circular buffer instead of a deque; internal benchmarks yield over 3x performance compared to std::queue in all areas, with copy construction having a massive 20x performance (idk how but I won't complain)
### Class Methods
* Constructors:
  * `queue()`
  * `queue(const queue&)`
  * `queue(queue&&)`
  * `queue(size_type init_cap)`
  * `queue(std::initializer_list<T>)`

* `push`, `pop`, and `emplace` that behave identical to the STL
* `pop_out` that returns the popped element
* Access methods:
  * `size()`, `capacity()`, `is_empty()`, `empty()` (*alias for is_empty*)
  * `front()`, `back()`, `operator[]`, `data()`, `offset_data()`
* Operator Overloads:
  * `operator=(const queue&)`, `operator=(queue&&)`
  * `operator==(const queue&)`, `operator!=(const queue&)`
* Additional Methods:
  * `swap(queue&)`
  * `clear()`

### Fixed & Added - `include/Spiralis/containers/fixed_queue.hpp`
* Added: `offset_data()` and its const version: Gives the data pointer starting at `idx_`
* Fixed: removed dependency on `can_avoid_construct_on_trivially_copyable`: Allocators aren't permitted a contract that bypasses construction based on trivial copyability

### Fixed - `include/Spiralis/core/allocators.hpp`
* Removed `can_avoid_construct_on_trivially_copyable`: Unnecesary contract that will likely cause UB below C++20

### Fixed - `include/Spiralis/math/hashes.hpp`
* Fixed `basic_hash` to remove ambiguity via correct `enable_if_t` function headers
* Added `template` keyword to a hash not working properly (tbh I forgot which one but it was stopping compilation)

### <span style="color: red;">IMPORTANT:</span> Changed - `include/Spiralis/math/bit_manip.hpp`
* Changed `next_pow2` to **always** round up a power of two, even if it's already at one. For keeping current pow2, just call `next_pow2(n-1)`.
  * Many files rely on this function, so this change should be taken into consideration if other files suddenly start producing subtle errors (notably on allocations)



---




## 2025-01-14

### Added — `include/Spiralis/io/binary_format.hpp`

New binary serialization format for O(1) hash map loading with precomputed hash tables.

#### New Components
- `hash_id` enum — Identifies hash functor used to build serialized map (basic_hash, identity, fnv1a, murmur3, wyhash, custom)
- `load_result` enum — Result codes for binary load operations (success, invalid_magic, checksum_mismatch, hash_mismatch, type_size_mismatch, read_error, allocation_failed, threshold_mismatch)
- `load_result_to_string(load_result)` — Human-readable error messages
- `binary_map_header` — 64-byte cache-line-aligned on-disk header containing:
  - Magic bytes "SPMAP01\0" for format identification
  - Hash function ID for loader validation
  - Key/value sizes for type compatibility checks
  - Load-factor threshold percentage
  - Flags (trivially copyable indicators)
  - Entry count, capacity, states array size
  - Byte offsets to bucket and states arrays
  - XOR checksum for corruption detection
- `detail::hash_to_id<Hash>` — Compile-time mapping from hash functor type to hash_id

#### Design Properties
- Header is exactly 64 bytes (one cache line) for efficient I/O
- All fields are little-endian (Spiralis requirement)
- Checksum uses rotating XOR pattern to catch byte-swap and single-bit errors
- Format version embedded in magic bytes for future compatibility

---

### Added — `include/Spiralis/containers/hash_map.hpp`

#### New Methods
- `save_to_binary(io)` — Serializes hash map to binary format with embedded header; writes [64-byte header][bucket array][states array]; requires trivially copyable Key and Value types
- `load_from_binary(io)` — Static factory that loads hash map from binary file; returns `sp::pair<hash_map, load_result>`; O(1) lookup-ready immediately (no rehashing); validates header magic, checksum, hash function ID, and type sizes
- `get_hash_id()` — Returns the `hash_id` for this map's hash functor at compile time

#### Design Properties
- Binary format enables O(1) model loading for ML inference (tensor name → offset lookup)
- Bucket array and states array are written/read as raw memory (memcpy-equivalent)
- Hash function mismatch is a hard error (lookups would fail silently otherwise)
- Type size mismatch is a hard error (memory layout would be corrupted)
- Threshold mismatch is a soft warning (map still functional, just different rehash behavior)

---

### Changed — `include/Spiralis/Spiralis.hpp`

#### Added
- `#include "io/binary_format.hpp"` — New binary format header included after math/hashes.hpp (required for template specializations)

---

## 2025-01-13

### Added — `include/Spiralis/containers/kv_cache.hpp`

New KV cache system for transformer inference with zero-fragmentation memory management.

#### New Components
- `page_pool_allocator<T, PoolCapacity>` — Wraps `page_allocator` (4KB aligned OS pages) with a fixed-size free stack for recycled pages; `allocate()` pulls from pool first, falls back to OS; `deallocate()` returns to pool instead of OS (zero heap fragmentation); `drain_pool()` releases all pooled memory back to OS
- `kv_entry<K, V>` — Simple struct holding key, value, and sequence_id for ordering/eviction decisions
- `kv_cache_page<K, V, EntriesPerPage>` — Individual cache page using `sp::fixed_queue` internally for rolling context window; zero allocations after construction; auto-evicts oldest entry when full (FIFO); O(1) insert, O(n) lookup within page
- `kv_page_manager<K, V, EntriesPerPage, MaxPages, PoolCapacity>` — Manages collection of cache pages using `sp::hba` for O(log₆₄ N) page access with lazy erasure; automatic compression when utilization drops below threshold; page recycling through pool allocator; eviction strategies by index, sequence, or count

#### Convenience Type Aliases
- `token_kv_cache<V, ContextWindow>` — Default KV cache for token ID → embedding mappings
- `attention_kv_cache<T, SeqLen, HeadDim>` — Paired K/V caches for attention layers

#### Design Properties
- Dynamic page allocation on demand via `sp::hba` + `page_pool_allocator`
- Rolling context windows via `sp::fixed_queue` (circular buffer, zero allocation after init)
- Memory recycling through pool (pages return to free stack instead of OS)
- Zero heap fragmentation using `page_allocator` with OS pages (mmap/VirtualAlloc)
- Lazy eviction via `sp::hba` hole tracking without data shifting
- Periodic defragmentation via `compress()` when utilization falls below threshold

---

### Fixed — `include/Spiralis/core/allocators.hpp`

#### Added
- `can_avoid_construct_on_trivially_copyable_v` — Missing trait in `allocator_traits` that `fixed_queue` depends on; set to `is_zero_initialized_v` as optimization hint for skipping `construct()` on trivially copyable types

---

### Fixed — `include/Spiralis/containers/fixed_queue.hpp`

#### Added
- `value_type` type alias — Required by `fixed_queue_iterator`
- `size_type` type alias — Required by `fixed_queue_iterator`  
- `difference_type` type alias — Required by `fixed_queue_iterator`

---

### Changed — `include/Spiralis/Spiralis.hpp`

#### Added
- `#include "containers/kv_cache.hpp"` — New KV cache header included in main Spiralis header

---

### Fixes — `include/Spiralis/core/iterator.hpp`

#### Fixed
- `flat_tensor_iterator<T>` alias was wrapped in `#if defined(__SP_ML__)`, making it invisible to any translation unit that didn't define `__SP_ML__` before including the header — caused red underlines on all iterator return types in `tensor.hpp`; moved the alias outside the guard so it is always available alongside `string_iterator` and `array_iterator`

---

### Performance — `include/Spiralis/containers/tensor.hpp` & `include/Spiralis/container-funcs/tensor-funcs.hpp`

I added a new constructor in the tensor file and edited the functions to use it. 
This does in fact make them a lot more efficient it actually saves us a shit ton of memset size and
lets us function with memory bandwidth at much larger sizes.

#### Changed
- Added private `_uninit_tag` sentinel and a corresponding flat uninitialized constructor to `tensor` — allocates and sets up 1D shape/stride metadata without zero-initializing the data buffer
- `arange(start, stop, step)` — replaced `tensor(size)` (allocate + memset) with `tensor(_uninit_tag{}, size)` (allocate only); eliminates a redundant write pass over the entire buffer
- `arange(stop)` — same change as above
- `linspace(start, stop, steps)` — same change as above

---

### Documentation — `include/Spiralis/containers/tensor.hpp` & `include/Spiralis/container-funcs/tensor-funcs.hpp`

This is just a bunch of documentation that I added.

#### Added
- `tensor<T, Allocator>` — class-level doc with `@tparam`, `@note` on alignment derivation and `c_` naming convention
- `type_param`, `flat_iterator`, `const_flat_iterator` — `///<` inline docs
- Default constructor — `@brief`
- Nested init-list constructor — `@brief`, `@tparam U`
- Flat init-list constructor — `@brief`
- `vector<size_type>` constructor — `@brief`, `@param shapes`
- Variadic integral constructor — `@brief`, `@tparam Args`, `@param args`
- Copy constructor — `@brief`
- Move constructor — `@brief`
- Destructor — `@brief`
- `operator()(Idxs...)` (both overloads) — `@brief`, `@param idxs`, `@return`; const overload uses `@copydoc`
- `operator[](size_type)` (both overloads) — `@brief`, `@param physical_idx`, `@return`; const overload uses `@copydoc`
- `operator=(const tensor&)` — `@brief`, `@return`
- `operator=(tensor&&)` — `@brief`, `@return`
- `operator+=/-=/*=/=` (all three overloads each) — `@brief` on tensor overload; scalar and generic overloads use `@copydoc`
- `operator+/-/*/` (all three overloads each) — same pattern
- `operator>` — `@brief`
- `operator~` — `@brief`
- `operator%` — `@brief`
- `data()` (both overloads) — `@brief`; const overload uses `@copydoc`
- `size()`, `rank()`, `shape()`, `stride()` — `@brief` each
- `empty()`, `is_empty()` — `@brief`; `is_empty` uses `@copydoc`
- `print_flat()` — `@brief`, `@return`
- `print()` — `@brief`, `@return`
- `begin()`/`cbegin()`, `end()`/`cend()` (all overloads) — `@brief`, `@return`; const overloads use `@copydoc`
- `t()` — `@brief`, `@return`
- `c_t()` — `@brief`
- `reshape()` — `@brief`, `@param args`, `@return`, `@throws`
- `c_reshape()` — `@brief`, `@param args`
- Math op groups (base arithmetic, curved/exponential, limiting/rounding, activation, trig, hyperbolic, special, fractional) — `@name` group doc with `@brief` describing the pattern
- `leaky_relu()` — `@brief`, `@param alpha`, `@return`
- `c_leaky_relu()` — `@brief`, `@param alpha`
- `clamp()` — `@brief`, `@return`
- `c_clamp()` — `@brief`
- `softmax()` — `@brief`, `@return`
- `c_softmax()` — `@brief`
- `log_softmax()` — `@brief`, `@return`
- `c_log_softmax()` — `@brief`
- `sum()`, `mean()` — `@brief` each
- `prod()`, `min()`, `max()`, `argmin()`, `argmax()` — `@brief` each
- `matmul()` — `@brief`, `@tparam check_dims`, `@param B`, `@return`, `@throws`, `@note` on loop order
- `spml` class — class-level doc with `@brief`, `@note` on friend access
- `zeros()` — `@brief`, `@tparam T`, `@param args`
- `full()` — `@brief`, `@tparam T`, `@param val`, `@param args`
- `ones()` — `@brief`, `@tparam T`, `@param args`
- `arange(start, stop, step)` — `@brief`, `@tparam T`, `@param start/stop/step`, `@throws`
- `arange(stop)` — `@brief`, `@tparam T`, `@param stop`
- `linspace()` — `@brief`, `@tparam T`, `@tparam inclusive`, `@param start/stop/steps`
- `randoms()` — `@brief`, `@tparam T`, `@param args`, `@note` on distribution

---

### Added — `include/Spiralis/containers/array.hpp`

#### New functions
- `binary_search(value)` — O(log n) binary search on a sorted array; returns the index of a matching element or `size()` if not found
- `binary_search_by(value, comp)` — same as `binary_search` but uses a custom strict-weak-ordering comparator
- `lower_bound(value)` — returns the index of the first element not less than `value`; array must be sorted ascending
- `lower_bound_by(value, comp)` — same as `lower_bound` but uses a custom comparator
- `upper_bound(value, sort_first=false)` — returns the index of the first element greater than `value`; optional `sort_first` parameter sorts the array before searching
- `upper_bound_by(value, comp, sort_first=false)` — same as `upper_bound` but uses a custom comparator
- `transform_(func)` — applies `func` to every element in-place, replacing each with `func(element)`; returns `*this` for chaining
- `transform_to<U>(func)` — applies `func` to every element and returns a new `array<U>` of the same size; `U` is the result type

---
### Added — `include/Spiralis/containers/hash_map.hpp`

I added a few new functions to speed things up a bit, and replaced old functions with these ones 
wherever it wasn't efficient enough. Everything should still work as intended though.

#### New functions
- `get_or_insert_with(key, callable)` / `get_or_insert_with_as(key, callable)` — returns the existing value for `key` if present; otherwise invokes `callable()` exactly once to construct the value, inserts it, and returns a reference to it. Callable is never invoked on a hit.
- `merge(other)` — inserts all entries from `other` into `*this`, skipping keys that already exist. Returns the number of entries actually inserted.
- `merge_into(other)` — moves all entries from `*this` into `other`, skipping keys already present in `other`. Trivially-copyable entries are copied; non-trivial entries are move-assigned. Clears `*this` after the operation. Returns the number of entries actually moved.

#### Documentation
- `get_or_insert_with_as` (const & rvalue overloads) — `@tparam`, `@param key`, `@param callable`, `@return` tags; rvalue overload uses `@copydoc`
- `get_or_insert_with` (const & rvalue overloads) — `@param` / `@return` tags; rvalue overload uses `@copydoc`
- `merge` — `@param other`, `@return` tags
- `merge_into` — `@param other`, `@return` tags; `@note` on trivial vs non-trivial move behaviour

---


### Documentation — `include/Spiralis/containers/pair.hpp`

#### Added
- Class-level `@tparam T1`/`@tparam T2` doc
- `first`/`second` members — `///<` inline docs
- Default constructor — `@brief`
- Forwarding constructor — `@brief`, `@tparam U1`/`@tparam U2`
- `operator<<` — `@brief`, `@return`

---

### Fixes — `include/Spiralis/containers/array.hpp`

New update: as of 10/14/2026 I fixed some more issues in the array file, mainly that in some places it was calling `predicate(_data[i-1])` instead of `_data[i-1] == value'`so it should work a bit better now.
Also there was some issues with the function returning the wrong data value so I fixed those
Double check these once or twice though

#### Fixed
- `find_last` — tail loop and `#else` path called `predicate(_data[i-1])` instead of `_data[i-1] == value`; corrected to value comparison (code bug)
- `dedupe_consecutive_` — return type in signature was `array<T, _safety_level>` (value) instead of `array<T, _safety_level>&` (reference); corrected; `@return` doc updated to match
- `shrink_by` — was calling `_SP_APPLY_UNROLLED_(_size, destroy(...))` which destroyed elements from index 0 instead of from `_size - amount`; corrected to `_SP_EXPLICIT_UNROLLED_(i, _size - amount, _size, destroy(...))`; `@brief` updated to clarify it removes from the back

---

### Documentation & Changes — `include/Spiralis/math/hashes.hpp`

I added a few new hashes that seemed sensible to me and wrote the Doxygen docs for them, but I'm
still pretty new to ts and claude was used quite a bit so double check the validity of these rq.

#### Added
- `detail::bit_cast_hash` — Doxygen explaining the type-pun helper and why it avoids UB
- `basic_hash` class — expanded class-level doc listing all dispatched types and their strategies
- `basic_hash::operator()` — `@tparam`, `@param`, `@return` tags
- `basic_hash::____private_string_hash` — `@param` / `@return` tags
- `identity_hash` — class doc with `@warning` about clustered-key risk; `@param` / `@return` on `operator()`
- `fnv1a_hash` — class doc; separate `@return` on the byte-buffer overload; dispatch note on the generic overload
- `murmur3_hash` — class doc; `fmix64` private helper doc; `@return` on both `operator()` overloads
- `wyhash` — class doc; docs on all four private helpers (`_wymix`, `_wyr8`, `_wyr4`, `_wyr3`); `///<` inline docs on the four secret constants; `@return` on both `operator()` overloads

#### Fixed
- `basic_hash::operator()` — was missing `const`; added
- `basic_hash` — `bool`, `char`/`signed char`/`unsigned char`, `short`/`unsigned short` were falling through to `value=0`; now each gets a Fibonacci multiplicative hash
- `basic_hash` — `long`/`unsigned long` branch added (distinct from `long long` on MSVC)
- `basic_hash` — `float`/`double` were multiplied as floating-point values (wrong type, NaN/±0 issues); now bit-reinterpreted via `detail::bit_cast_hash` before hashing; `-0.0` canonicalised to `0`
- `basic_hash` — pointer types were falling through to `value=0`; now strip 3 low alignment bits then Fibonacci-multiply
- Added four new hash functors: `identity_hash`, `fnv1a_hash`, `murmur3_hash`, `wyhash`

---

### Documentation — `include/Spiralis/containers/array.hpp`

The `array.hpp` file had a shit ton of ai slop and blatantly wrong info that I had to go through and fix up the accuracy. 
Full disclosure I still got claude to write most of this but I did double check it so it should be fine.

#### Added
- `is_aligned` — added missing Doxygen comment documenting that it returns true when the allocator provides cache-line alignment
- `access_and_prefetch` (both overloads) — added missing Doxygen comments explaining that the prefetch is a no-op when the allocator does not provide alignment
- `D()` / `D() const` — added missing Doxygen comments identifying them as shorthand aliases for `data()`
- `operator bool` — added missing `@return` tag (`true` if non-empty, `false` otherwise)
- `sort_by` — added missing `@return` tag and `@throws` tag

#### Fixed
- `reserve_extra` — corrected vague `@brief` ("Reserve capacity for the array") to accurately describe that it extends capacity by an exact additional amount with no rounding
- `reserve_extra_rounded` — was identical to `reserve_extra`; corrected `@brief` and `@param` to describe that the additional amount is rounded up to the next power of 2
- `const begin()` / `const end()` overloads — replaced stale `// in array.hpp` inline comment with proper Doxygen `@brief` and `@return` tags
- `push_front` — `@brief` was copy-pasted from `emplace_front`; corrected to describe pushing a value by copy/move
- `clear_and_resize` — `@brief` omitted the destructive clear behaviour; corrected to describe that all existing elements are destroyed before new ones are constructed, and added `@note` about reallocation to `next_pow2(new_size)`
- `equals` (non-safety-template overload near `operator==`) — improved `@brief` to "element-wise equal" and added `@note` documenting the `memcmp` fast path for trivially-copyable types
- `erase_swap` — `@brief` was identical to `erase`; corrected to describe the swap-with-last O(1) semantics and that order is not preserved; added `@throws` tag
- `swap_elements` — `@param a` was described as "index of the mid element" (copy-paste error); corrected to "index of the first element"; added `@throws` tag
- `reverse` — `@return` contained only the return type (`array<T, _safety_level>`), not a description; corrected to "new array containing the elements of this array in reverse order"
- `reverse_` — `@brief` was identical to `reverse`; corrected to state the operation is performed in-place
- `find` — `@brief` said "Find the mid occurrence" (copy-paste error); corrected to "Find the first occurrence"
- `find_if` — `@brief` said "Find the mid element" (copy-paste error); corrected to "Find the first element that satisfies the predicate"
- `for_each` — `@warning` contained a typo ("refrenced"); corrected to "reference"
- `remove_mid` — `@brief` said "Remove the mid occurrence" (copy-paste error); corrected to "Remove the first occurrence" to match the `find()` call in the implementation
- `find_nth` — `@param n` was documented as 0-based; corrected to 1-based to match the implementation (`count` starts at 1 and matches when `count == n`)
- `find_nth_if` — same 0-based/1-based mismatch as `find_nth`; corrected to 1-based
- `stable_partition` — `@brief` contained a typo ("pivolt"); corrected to "pivot"; added `@note` describing ordering semantics and `@throws` tag

---

### Added & Documented — `include/Spiralis/core/pointer.hpp`

Also, I added the weak_ptr stuff we were talking about but mostly used claude for this so again, double check the validity
It might have made some ai slop.

#### Added
- `weak_ptr<T, Alloc>` — non-owning observer of a `shared_ptr`-managed object
  - Increments/decrements `control_block::weak_count` on construction/destruction
  - `lock()` — returns a valid `shared_ptr` if the object is still alive, otherwise null
  - `expired()` — returns `true` if the strong count has already hit zero
  - `use_count()` — returns the current strong reference count
  - `reset()` — releases the weak reference; frees the control block if both counts are zero
  - Full copy/move constructors and assignment operators
  - `operator bool`, `operator==`/`!=` against `nullptr`, `swap()`
- `make_weak(const shared_ptr<T,Alloc>&)` — convenience factory mirroring `make_shared`
- `friend class weak_ptr<T, Alloc>` added inside `shared_ptr` so `lock()` can call the private `shared_ptr(control_block*)` constructor
- Forward declaration of `weak_ptr` added alongside the existing `shared_ptr` forward declaration

#### Documentation
- `ptr<T, Alloc>` — class-level doc, all public members, both `make_ptr` overloads
- `shared_ptr<T, Alloc>` — class-level doc, `control_block` struct and its members (`strong_count`, `weak_count`, `alloc`, `object()`), all public members, both `make_shared` overloads
- `weak_ptr<T, Alloc>` — class-level doc, all public members, `make_weak`
