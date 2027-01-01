#ifndef ____SP_ATOMICS____
#define ____SP_ATOMICS____
#pragma once
#include "../setup/init.hpp"
namespace sp{

template <typename T>
struct alignas(alignof(T)) atomic{
    T value;

    T load(int order) const noexcept{
        return __atomic_load_n(&value, order);
    }

    void store(T desired, int order) noexcept{
        __atomic_store_n(&value, desired, order);
    }

    bool cas_strong(T& expected, T desired, int succ, int fail) noexcept{
        return __atomic_compare_exchange_n(&value,&expected,desired,false,succ,fail);
    }
};

};
#endif