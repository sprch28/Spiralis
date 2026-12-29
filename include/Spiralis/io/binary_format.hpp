#ifndef ____SP_BINARY_FORMAT____
#define ____SP_BINARY_FORMAT____
#pragma once

#include "../setup/init.hpp"
#include "../core/type_traits.hpp"
#include <cstring>

namespace sp {

// Forward declarations for hash functors (defined in hashes.hpp)
class basic_hash;
struct identity_hash;
struct fnv1a_hash;
struct murmur3_hash;
struct wyhash;

// ─────────────────────────────────────────────────────────────────────────────
// Hash Function ID Registry
// ─────────────────────────────────────────────────────────────────────────────
/// Identifies which hash functor was used to build a serialized hash map.
/// Required for correct bucket placement on load — if the hash function
/// doesn't match, lookups will fail to find existing keys.
enum class hash_id : uint8_t {
    unknown      = 0,   ///< Uninitialized or unrecognized.
    basic_hash   = 1,   ///< sp::basic_hash (Fibonacci multiplicative + FNV-1a for strings).
    identity     = 2,   ///< sp::identity_hash (zero-overhead, key = hash).
    fnv1a        = 3,   ///< sp::fnv1a_hash (standalone FNV-1a 64-bit).
    murmur3      = 4,   ///< sp::murmur3_hash (MurmurHash3 128→64).
    wyhash       = 5,   ///< sp::wyhash (wyhash v4, fastest).
    custom       = 255  ///< User-defined hash; loader must supply matching functor.
};

namespace detail {
    /// Maps a hash functor type to its corresponding hash_id at compile time.
    /// Specializations for known Spiralis hash functors; unknown types map to custom.
    template <typename Hash> struct hash_to_id { static constexpr hash_id value = hash_id::custom; };
    template <> struct hash_to_id<sp::basic_hash>   { static constexpr hash_id value = hash_id::basic_hash; };
    template <> struct hash_to_id<sp::identity_hash>{ static constexpr hash_id value = hash_id::identity; };
    template <> struct hash_to_id<sp::fnv1a_hash>   { static constexpr hash_id value = hash_id::fnv1a; };
    template <> struct hash_to_id<sp::murmur3_hash> { static constexpr hash_id value = hash_id::murmur3; };
    template <> struct hash_to_id<sp::wyhash>       { static constexpr hash_id value = hash_id::wyhash; };

    template <typename Hash>
    static constexpr hash_id hash_to_id_v = hash_to_id<Hash>::value;
} // namespace detail

// ─────────────────────────────────────────────────────────────────────────────
// Load Result Codes
// ─────────────────────────────────────────────────────────────────────────────
/// Result codes for binary map loading operations.
/// Allows callers to distinguish between different failure modes.
enum class load_result : uint8_t {
    success              = 0,   ///< Load completed successfully.
    invalid_magic        = 1,   ///< File doesn't start with "SPMAP01".
    checksum_mismatch    = 2,   ///< Header checksum validation failed.
    hash_mismatch        = 3,   ///< File was built with a different hash functor.
    type_size_mismatch   = 4,   ///< sizeof(Key) or sizeof(Value) doesn't match.
    read_error           = 5,   ///< I/O read failed or returned fewer bytes than expected.
    allocation_failed    = 6,   ///< Memory allocation for buckets/states failed.
    threshold_mismatch   = 7    ///< Load-factor threshold differs (soft warning).
};

/// Returns a human-readable string for a load_result code.
SP_FORCEINLINE constexpr const char* load_result_to_string(load_result r) noexcept {
    switch (r) {
        case load_result::success:           return "success";
        case load_result::invalid_magic:     return "invalid magic bytes (not a Spiralis map file)";
        case load_result::checksum_mismatch: return "header checksum mismatch (file corrupted?)";
        case load_result::hash_mismatch:     return "hash function mismatch";
        case load_result::type_size_mismatch:return "key/value size mismatch";
        case load_result::read_error:        return "I/O read error";
        case load_result::allocation_failed: return "memory allocation failed";
        case load_result::threshold_mismatch:return "load-factor threshold mismatch";
        default:                             return "unknown error";
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Binary Format Header (64 bytes, cache-line aligned)
// ─────────────────────────────────────────────────────────────────────────────
/// On-disk header for a serialized sp::hash_map.
/// 
/// Layout (64 bytes total):
/// ```
/// Offset  Size  Field
/// ------  ----  -----
///   0       8   magic ("SPMAP01\0")
///   8       1   hash_func_id
///   9       1   key_size
///  10       1   value_size
///  11       1   threshold_pct
///  12       1   flags
///  13       3   reserved
///  16       8   entry_count
///  24       8   capacity
///  32       8   states_size
///  40       8   buckets_offset
///  48       8   states_offset
///  56       8   checksum
/// ```
///
/// All multi-byte fields are little-endian (Spiralis only supports LE systems).
struct alignas(64) binary_map_header {
    char     magic[8];          ///< "SPMAP01\0" — format identifier + version.
    uint8_t  hash_func_id;      ///< hash_id enum value identifying the hash functor.
    uint8_t  key_size;          ///< sizeof(Key); used to verify type compatibility.
    uint8_t  value_size;        ///< sizeof(Value); used to verify type compatibility.
    uint8_t  threshold_pct;     ///< Load-factor threshold percentage (0–100).
    uint8_t  flags;             ///< Bit 0: keys are trivially copyable.
                                ///< Bit 1: values are trivially copyable.
                                ///< Bits 2-7: reserved for future use.
    uint8_t  reserved[3];       ///< Padding for 8-byte alignment.
    uint64_t entry_count;       ///< Number of occupied entries in the map.
    uint64_t capacity;          ///< Total bucket count (always a power of 2).
    uint64_t states_size;       ///< Number of 64-bit state chunks (ceil(capacity/64)).
    uint64_t buckets_offset;    ///< Byte offset from file start to bucket array.
    uint64_t states_offset;     ///< Byte offset from file start to states array.
    uint64_t checksum;          ///< XOR checksum of all preceding header bytes.

    /// Computes the XOR checksum over all header fields except `checksum` itself.
    /// Uses a rotating XOR pattern to catch byte-swap and single-bit errors.
    SP_FORCEINLINE uint64_t compute_checksum() const noexcept {
        uint64_t sum = 0;
        const uint8_t* p = reinterpret_cast<const uint8_t*>(this);
        // XOR all bytes except the last 8 (checksum field)
        for (size_type i = 0; i < sizeof(binary_map_header) - sizeof(uint64_t); ++i) {
            sum ^= static_cast<uint64_t>(p[i]) << ((i & 7) * 8);
        }
        return sum;
    }

    /// Validates magic bytes and checksum.
    /// @return true if the header appears to be a valid Spiralis map file.
    SP_NODISCARD SP_FORCEINLINE bool is_valid() const noexcept {
        // Check magic bytes
        if (magic[0] != 'S' || magic[1] != 'P' || magic[2] != 'M' ||
            magic[3] != 'A' || magic[4] != 'P' || magic[5] != '0' ||
            magic[6] != '1' || magic[7] != '\0') {
            return false;
        }
        // Verify checksum
        return checksum == compute_checksum();
    }

    /// Initializes magic bytes and computes the checksum.
    /// Call this after filling all other fields, before writing to disk.
    SP_FORCEINLINE void finalize() noexcept {
        magic[0] = 'S'; magic[1] = 'P'; magic[2] = 'M'; magic[3] = 'A';
        magic[4] = 'P'; magic[5] = '0'; magic[6] = '1'; magic[7] = '\0';
        checksum = compute_checksum();
    }

    /// Returns the hash_id stored in this header.
    SP_NODISCARD SP_FORCEINLINE hash_id get_hash_id() const noexcept {
        return static_cast<hash_id>(hash_func_id);
    }
};

static_assert(sizeof(binary_map_header) == 64, "binary_map_header must be exactly 64 bytes");

} // namespace sp

#endif // ____SP_BINARY_FORMAT____
