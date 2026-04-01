#pragma once
#include <semaphore>
#include <stop_token>
#include <deque>
#include <mutex>
#include <optional>
#include "Beer.hpp"

class Fridge {
public:
    static constexpr std::ptrdiff_t kCapacity = 12;

    explicit Fridge()
        : sem_empty_{kCapacity}   // au départ : 12 slots vides
        , sem_full_{0}            // au départ : 0 bières
    {}

    // Bloquant — appelé par l'esclave (thread producteur)
    void push(Beer beer) {
        sem_empty_.acquire();
        {
            std::lock_guard lock{mutex_};
            beers_.push_back(std::move(beer));
        }
        sem_full_.release();
    }

    // Version interruptible pour arrêt propre via stop_token
    bool tryPush(Beer beer, std::stop_token st) {
        using namespace std::chrono_literals;
        while (!st.stop_requested()) {
            if (sem_empty_.try_acquire_for(100ms)) {
                {
                    std::lock_guard lock{mutex_};
                    beers_.push_back(std::move(beer));
                }
                sem_full_.release();
                return true;
            }
        }
        return false;
    }

    // Bloquant — appelé par le noble (thread consommateur)
    [[nodiscard]] Beer pop() {
        sem_full_.acquire();
        Beer beer;
        {
            std::lock_guard lock{mutex_};
            beer = std::move(beers_.front());
            beers_.pop_front();
        }
        sem_empty_.release();
        return beer;
    }

    // Version interruptible pour arrêt propre via stop_token
    [[nodiscard]] std::optional<Beer> tryPop(std::stop_token st) {
        using namespace std::chrono_literals;
        while (!st.stop_requested()) {
            if (sem_full_.try_acquire_for(100ms)) {
                Beer beer;
                {
                    std::lock_guard lock{mutex_};
                    beer = std::move(beers_.front());
                    beers_.pop_front();
                }
                sem_empty_.release();
                return beer;
            }
        }
        return std::nullopt;
    }

    // Lecture thread-safe pour le rendu SFML (main thread)
    [[nodiscard]] std::size_t count() const {
        std::lock_guard lock{mutex_};
        return beers_.size();
    }

private:
    std::counting_semaphore<kCapacity> sem_empty_;
    std::counting_semaphore<kCapacity> sem_full_;
    mutable std::mutex mutex_;
    std::deque<Beer>   beers_;
};
