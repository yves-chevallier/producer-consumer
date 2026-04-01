#pragma once
#include <atomic>
#include <cstdint>

struct Beer {
    std::uint32_t id;

    static Beer freshId() {
        static std::atomic<std::uint32_t> counter{0};
        return Beer{counter.fetch_add(1, std::memory_order_relaxed)};
    }
};
