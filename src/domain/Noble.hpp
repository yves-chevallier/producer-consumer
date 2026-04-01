#pragma once
#include <atomic>
#include <thread>
#include "Fridge.hpp"
#include "ThreadUtils.hpp"

// Le noble est le CONSOMMATEUR : il va chercher des bieres dans le frigo et les boit chez lui.
// Il sera bloque sur sem_full si le frigo est vide.
class Noble {
public:
    int homeCol, homeRow;

    enum class Phase {
        Home,           // se repose a la maison
        Drinking,       // boit sa biere
        GoingToFridge,  // voyage vers le frigo
        WaitingFridge,  // BLOQUE sur sem_full (frigo vide !)
        GoingHome       // retour a la maison (biere en main)
    };

    std::atomic<Phase> phase_{Phase::Home};
    std::atomic<bool>  holdingBeer_{false};

    explicit Noble(Fridge& fridge, int hCol, int hRow)
        : homeCol{hCol}, homeRow{hRow}
        , fridge_{fridge}
        , thread_{ [this](std::stop_token st) { run(st); } }
    {}

private:
    void run(std::stop_token st) {
        using namespace std::chrono_literals;

        while (!st.stop_requested()) {
            // -- Repos a la maison avant d'avoir soif --
            phase_.store(Phase::Home);
            interruptibleSleep(st, 5s + randomDelay());
            if (st.stop_requested()) break;

            // -- Voyage vers le frigo --
            phase_.store(Phase::GoingToFridge);
            interruptibleSleep(st, 5s + randomDelay());
            if (st.stop_requested()) break;

            // -- Attente d'une biere (peut bloquer ici si le frigo est vide !) --
            phase_.store(Phase::WaitingFridge);
            auto beer = fridge_.tryPop(st);
            if (!beer) break;
            holdingBeer_.store(true);

            // -- Retour a la maison --
            phase_.store(Phase::GoingHome);
            interruptibleSleep(st, 5s + randomDelay());
            if (st.stop_requested()) { holdingBeer_.store(false); break; }

            // -- Boire la biere --
            phase_.store(Phase::Drinking);
            holdingBeer_.store(false);
            interruptibleSleep(st, 3s + randomDelay());
        }
    }

    Fridge&      fridge_;
    std::jthread thread_;
};
