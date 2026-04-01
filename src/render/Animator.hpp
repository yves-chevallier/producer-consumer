#pragma once
#include <vector>
#include <cmath>
#include <SFML/System/Vector2.hpp>

// Fait suivre au sprite une séquence de waypoints pixel (centres de cellules).
// Thread-safety : appelé uniquement depuis le thread SFML.
class Animator {
public:
    explicit Animator(sf::Vector2f startPos, float speed = 120.f)
        : pos_{startPos}, speed_{speed}
    {}

    // Remplace le chemin courant et redémarre depuis la position actuelle.
    // Insère pos_ en tête pour éviter tout saut visuel.
    void setPath(std::vector<sf::Vector2f> waypoints) {
        if (!waypoints.empty() && waypoints.front() != pos_)
            waypoints.insert(waypoints.begin(), pos_);
        path_ = std::move(waypoints);
        idx_  = 0;
    }

    // Accès direct à la position (ex: initialisation / HUD)
    void setPosition(sf::Vector2f p) { pos_ = p; path_.clear(); idx_ = 0; }
    [[nodiscard]] sf::Vector2f getPosition() const { return pos_; }
    [[nodiscard]] bool isIdle() const { return idx_ >= (int)path_.size(); }

    void update(float dt) {
        while (idx_ < (int)path_.size()) {
            sf::Vector2f target = path_[idx_];
            sf::Vector2f diff   = target - pos_;
            float dist = std::sqrt(diff.x*diff.x + diff.y*diff.y);

            if (dist < 1.f) {
                pos_ = target;
                ++idx_;
                continue;   // waypoint atteint → passer au suivant immédiatement
            }

            float move = speed_ * dt;
            if (move >= dist) {
                pos_ = target;
                ++idx_;
                dt -= dist / speed_;    // temps restant pour le prochain waypoint
                if (dt <= 0.f) break;
            } else {
                pos_ += (diff / dist) * move;
                break;
            }
        }
    }

private:
    sf::Vector2f             pos_;
    float                    speed_;
    std::vector<sf::Vector2f> path_;
    int                       idx_{0};
};
