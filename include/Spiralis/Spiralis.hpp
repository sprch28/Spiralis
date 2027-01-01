#include "setup/init.hpp"

#include "core/allocators.hpp"
#include "core/atomics.hpp"
#include "core/exceptions.hpp"
#include "core/iterator.hpp"
#include "core/pointer.hpp"
#include "core/type_traits.hpp"

#include "io/console.hpp"
#include "io/IO.hpp"

#include "math/algorithm.hpp"
#include "math/bit_manip.hpp"
#include "math/hashes.hpp"
#include "math/int128.hpp"
#include "math/math.hpp"
#include "math/random.hpp"

#include "io/binary_format.hpp"

#include "containers/array.hpp"
#include "containers/bitset.hpp"
#include "containers/fixed_queue.hpp"
#include "containers/hash_map.hpp"
#include "containers/hba.hpp"
#include "containers/pair.hpp"
#include "containers/queue.hpp"
#include "containers/stack.hpp"
#include "containers/string.hpp"
#include "containers/kv_cache.hpp"
#if defined( __MACH__) && defined (__APPLE__) // mach timer only until compatibility is expanded
    #include "containers/timer.hpp"
#endif

#if defined(_POSIX_THREADS) && (_POSIX_THREADS > 0) // SIMD uses thread, so both require posix until compatibility is expanded
    #include "parallel/SIMD.hpp"
    #include "parallel/thread.hpp"
#endif

#include "net/socket.hpp"

// SPECIALIZED LIBRARIES: Optionally included

#if defined(__SP_ML__) && \
defined(_POSIX_THREADS) && (_POSIX_THREADS > 0) // Temporary until expanded compatibility
    #include "containers/tensor.hpp"
    #include "ml/tokenizer.hpp"
#endif

#if defined(__SP_BENCHMARK__)
    #include "bench/test.hpp"
#endif

#if defined(__SP_STEG__)
    #include "steg/image.hpp"
#endif