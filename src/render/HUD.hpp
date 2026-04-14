#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "domain/Fridge.hpp"
#include "domain/Slave.hpp"
#include "domain/Noble.hpp"

// Affichage temps-reel : etat des threads, compteur semaphore, bieres tenues.
// Lu uniquement via std::atomic -- zero contact avec les mutex ou semaphores.
class HUD {
public:
    HUD(sf::Font& font, const Fridge& fridge,
        std::vector<Slave*> slaves, std::vector<Noble*> nobles,
        int windowH)
        : font_{font}, fridge_{fridge}
        , slaves_{std::move(slaves)}, nobles_{std::move(nobles)}
    {
        bg_.setFillColor({0, 0, 0, 180});
        bg_.setPosition(5.f, 5.f);

        text_.setFont(font_);
        text_.setCharacterSize(13);
        text_.setFillColor(sf::Color::White);
        text_.setPosition(12.f, 10.f);

        legend_.setFont(font_);
        legend_.setCharacterSize(11);
        legend_.setFillColor({200, 200, 200, 200});
        legend_.setString("[rouge = bloque sur semaphore]  ESC = quitter");
        legend_.setPosition(12.f, float(windowH) - 18.f);
    }

    void draw(sf::RenderWindow& window) {
        auto fridgeCount = fridge_.count();

        std::string info;
        info += "Frigo : " + std::to_string(fridgeCount) + " / 12 bieres\n";

        for (int i = 0; i < (int)slaves_.size(); ++i) {
            const Slave* s = slaves_[i];
            auto phase = s->phase_.load();
            int  beers = s->holdingBeerCount_.load();
            info += "Esclave " + std::to_string(i) + " : " + phaseStr(phase);
            if (beers > 0) info += "  [" + std::to_string(beers) + " biere(s)]";
            info += "\n";
        }

        for (int i = 0; i < (int)nobles_.size(); ++i) {
            const Noble* n = nobles_[i];
            auto phase = n->phase_.load();
            bool beer  = n->holdingBeer_.load();
            info += "Noble   " + std::to_string(i) + " : " + phaseStr(phase);
            if (beer) info += "  [biere en main]";
            info += "\n";
        }

        text_.setString(info);
        auto bounds = text_.getLocalBounds();
        bg_.setSize({bounds.width + 14.f, bounds.height + 14.f});

        window.draw(bg_);
        window.draw(text_);
        window.draw(legend_);
    }

private:
    static std::string phaseStr(Slave::Phase p) {
        switch (p) {
            case Slave::Phase::Home:          return "Maison (repos)";
            case Slave::Phase::GoingToStore:  return "-> Magasin";
            case Slave::Phase::AtStore:       return "Achete des bieres";
            case Slave::Phase::GoingToFridge: return "-> Frigo";
            case Slave::Phase::WaitingFridge: return "!!! BLOQUE sem_empty (frigo plein) !!!";
            case Slave::Phase::ReturningHome: return "-> Maison";
        }
        return "?";
    }

    static std::string phaseStr(Noble::Phase p) {
        switch (p) {
            case Noble::Phase::Home:          return "Maison (repos)";
            case Noble::Phase::Drinking:      return "Boit sa biere";
            case Noble::Phase::GoingToFridge: return "-> Frigo";
            case Noble::Phase::WaitingFridge: return "!!! BLOQUE sem_full (frigo vide) !!!";
            case Noble::Phase::GoingHome:     return "-> Maison";
        }
        return "?";
    }

    sf::Font&           font_;
    const Fridge&       fridge_;
    std::vector<Slave*> slaves_;
    std::vector<Noble*> nobles_;
    sf::RectangleShape  bg_;
    sf::Text            text_;
    sf::Text            legend_;
};
