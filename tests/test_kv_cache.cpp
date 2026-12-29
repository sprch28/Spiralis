// Test file for kv_cache.hpp compilation verification
// Compile with: g++ -std=c++17 -I../include -c test_kv_cache.cpp

#include "Spiralis/containers/kv_cache.hpp"
#include <cstdio>

int main() {
    // Test page_pool_allocator
    sp::page_pool_allocator<int, 16> pool(64);
    int* p = pool.allocate(1);
    pool.deallocate(p, 1);
    
    // Test kv_cache_page
    sp::kv_cache_page<int, float, 32> page(0);
    page.insert(1, 3.14f, 0);
    page.insert(2, 2.71f, 1);
    const float* val = page.find(1);
    if (val) printf("Found: %f\n", *val);
    
    // Test kv_page_manager
    sp::kv_page_manager<int, double, 64, 128, 32> manager;
    manager.insert(100, 1.5);
    manager.insert(200, 2.5);
    manager.insert(300, 3.5);
    
    const double* result = manager.find(200);
    if (result) printf("Found: %f\n", *result);
    
    printf("Page count: %zu\n", manager.page_count());
    printf("Total entries: %zu\n", manager.total_entries());
    printf("Pool size: %zu\n", manager.pool_size());
    
    // Test eviction
    manager.evict_oldest(1);
    printf("After eviction - Total entries: %zu\n", manager.total_entries());
    
    // Test convenience aliases
    sp::token_kv_cache<float, 512> token_cache;
    token_cache.insert(42ULL, 1.0f);
    
    // Test attention cache
    sp::attention_kv_cache<float, 256, 32> attn_cache;
    attn_cache.insert(0, 1.0f, 2.0f);
    
    printf("All tests passed!\n");
    return 0;
}
