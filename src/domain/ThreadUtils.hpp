#pragma once
#include <chrono>
#include <random>
#include <thread>

// Délai aléatoire jusqu'à maxMs millisecondes
inline std::chrono::milliseconds randomDelay(int maxMs = 800) {
    thread_local std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<int> dist{0, maxMs};
    return std::chrono::milliseconds{dist(rng)};
}

// sleep interruptible : réagit au stop_token toutes les 50ms
inline void interruptibleSleep(std::stop_token st, std::chrono::milliseconds total) {
    using namespace std::chrono;
    using namespace std::chrono_literals;
    const auto step = 50ms;
    auto remaining = total;
    while (!st.stop_requested() && remaining > 0ms) {
        auto delay = std::min(step, remaining);
        std::this_thread::sleep_for(delay);
        remaining -= delay;
    }
}
