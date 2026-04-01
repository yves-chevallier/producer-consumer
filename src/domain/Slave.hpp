#pragma once
#include <atomic>
#include <thread>
#include "Fridge.hpp"
#include "ThreadUtils.hpp"

// L'esclave est le PRODUCTEUR : il achete des bieres au magasin et les depose dans le frigo.
// Il sera bloque sur sem_empty si le frigo est plein.
// Porte 2 bieres par voyage.
class Slave {
public:
    int homeCol, homeRow;

    enum class Phase {
        Home,           // attend a la maison avant de partir
        GoingToStore,   // voyage vers le magasin
        AtStore,        // achete des bieres
        GoingToFridge,  // retour vers le frigo (bieres en main)
        WaitingFridge,  // BLOQUE sur sem_empty (frigo plein !)
        ReturningHome   // retour a la maison apres depot
    };

    std::atomic<Phase> phase_{Phase::Home};
    std::atomic<int>   holdingBeerCount_{0};  // 0, 1, ou 2

    explicit Slave(Fridge& fridge, int hCol, int hRow)
        : homeCol{hCol}, homeRow{hRow}
        , fridge_{fridge}
        , thread_{ [this](std::stop_token st) { run(st); } }
    {}

private:
    void run(std::stop_token st) {
        using namespace std::chrono_literals;

        while (!st.stop_requested()) {
            // -- Attente a la maison avant de repartir --
            phase_.store(Phase::Home);
            interruptibleSleep(st, 1s + randomDelay());
            if (st.stop_requested()) break;

            // -- Voyage vers le magasin --
            phase_.store(Phase::GoingToStore);
            interruptibleSleep(st, 10s + randomDelay());
            if (st.stop_requested()) break;

            // -- Achat au magasin --
            phase_.store(Phase::AtStore);
            interruptibleSleep(st, 2s + randomDelay());
            if (st.stop_requested()) break;

            Beer beer1 = Beer::freshId();
            Beer beer2 = Beer::freshId();
            holdingBeerCount_.store(2);

            // -- Voyage vers le frigo --
            phase_.store(Phase::GoingToFridge);
            interruptibleSleep(st, 5s + randomDelay());
            if (st.stop_requested()) { holdingBeerCount_.store(0); break; }

            // -- Depot dans le frigo (peut bloquer si le frigo est plein !) --
            phase_.store(Phase::WaitingFridge);
            if (!fridge_.tryPush(std::move(beer1), st)) { holdingBeerCount_.store(0); break; }
            holdingBeerCount_.store(1);
            if (!fridge_.tryPush(std::move(beer2), st)) { holdingBeerCount_.store(0); break; }
            holdingBeerCount_.store(0);

            // -- Retour a la maison --
            phase_.store(Phase::ReturningHome);
            interruptibleSleep(st, 5s + randomDelay());
        }
        holdingBeerCount_.store(0);
    }

    Fridge&      fridge_;
    std::jthread thread_;
};
