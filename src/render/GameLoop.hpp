#pragma once
#include <SFML/Graphics.hpp>
#include <memory>
#include <string>
#include <vector>
#include "world/World.hpp"
#include "world/TileMap.hpp"
#include "world/Pathfinder.hpp"
#include "render/Animator.hpp"
#include "render/HUD.hpp"
#include "domain/Fridge.hpp"
#include "domain/Slave.hpp"
#include "domain/Noble.hpp"

// ─── Sprites personnages ──────────────────────────────────────────────────────
// roguelikeChar_transparent.png : 16x16 tiles, margin 1px
static constexpr int   CHAR_STEP  = 17;
static constexpr int   CHAR_SRC   = 16;
static constexpr float CHAR_SCALE = 2.5f;
static constexpr float CHAR_HALF  = CHAR_SRC * CHAR_SCALE * 0.5f;  // 16 px

static sf::IntRect charRect(int col, int row) {
    return { col * CHAR_STEP, row * CHAR_STEP, CHAR_SRC, CHAR_SRC };
}

// ─── GameLoop ─────────────────────────────────────────────────────────────────
class GameLoop {
public:
    GameLoop(Fridge& fridge,
             std::vector<Slave*> slaves,
             std::vector<Noble*> nobles,
             const world::MapData& map)
        : window_{sf::VideoMode(map.cols * world::TILE_SIZE,
                                map.rows * world::TILE_SIZE),
                  "Producteur-Consommateur — Semaphores C++20 + A*"}
        , grid_{map.grid}
        , storeCell_{map.store}
        , fridgeCell_{map.fridge}
        , fridge_{fridge}
        , slaves_{std::move(slaves)}
        , nobles_{std::move(nobles)}
    {
        window_.setFramerateLimit(60);

        const std::string base = ASSETS_PATH;

        if (!tileMap_.load(base + "tileset.png", grid_))
            throw std::runtime_error("Impossible de charger tileset.png");

        if (!charTex_.loadFromFile(base + "characters.png"))
            throw std::runtime_error("Impossible de charger characters.png");
        charTex_.setSmooth(false);

        // ── Animateurs et sprites pour chaque esclave ────────────────────
        for (int i = 0; i < (int)slaves_.size(); ++i) {
            float sx = (slaves_[i]->homeCol + 0.5f) * world::TILE_SIZE;
            float sy = (slaves_[i]->homeRow + 0.5f) * world::TILE_SIZE;
            slaveAnims_.emplace_back(sf::Vector2f{sx, sy});

            sf::Sprite sp;
            sp.setTexture(charTex_);
            sp.setTextureRect(charRect(0, 8));   // chemise orange, travailleur
            sp.setScale(CHAR_SCALE, CHAR_SCALE);
            slaveSprites_.push_back(std::move(sp));

            prevSlavePhases_.push_back(Slave::Phase::Home);
        }

        // ── Animateurs et sprites pour chaque noble ──────────────────────
        for (int i = 0; i < (int)nobles_.size(); ++i) {
            float nx = (nobles_[i]->homeCol + 0.5f) * world::TILE_SIZE;
            float ny = (nobles_[i]->homeRow + 0.5f) * world::TILE_SIZE;
            nobleAnims_.emplace_back(sf::Vector2f{nx, ny});

            sf::Sprite sp;
            sp.setTexture(charTex_);
            sp.setTextureRect(charRect(1, 6));   // chemise bleue, noble
            sp.setScale(CHAR_SCALE, CHAR_SCALE);
            nobleSprites_.push_back(std::move(sp));

            prevNoblePhases_.push_back(Noble::Phase::Home);
        }

        // ── Formes partagees ──────────────────────────────────────────────
        beerDot_.setRadius(4.f);
        beerDot_.setFillColor({255, 200, 0});
        beerDot_.setOutlineThickness(0.5f);
        beerDot_.setOutlineColor({160, 120, 0});

        blockedRing_.setRadius(CHAR_HALF + 6.f);
        blockedRing_.setFillColor(sf::Color::Transparent);
        blockedRing_.setOutlineThickness(2.f);
        blockedRing_.setOutlineColor(sf::Color::Red);

        // ── Font + HUD ────────────────────────────────────────────────────
        loadFont();
        hud_ = std::make_unique<HUD>(
            font_, fridge_, slaves_, nobles_,
            int(map.rows * world::TILE_SIZE));

        // ── Calcul des chemins initiaux ───────────────────────────────────
        for (int i = 0; i < (int)slaves_.size(); ++i) updateSlavePath(i);
        for (int i = 0; i < (int)nobles_.size(); ++i) updateNoblePath(i);
    }

    void run() {
        sf::Clock clock;
        while (window_.isOpen()) {
            float dt = clock.restart().asSeconds();
            processEvents();
            update(dt);
            render();
        }
    }

private:
    // ── Font ─────────────────────────────────────────────────────────────────
    void loadFont() {
        const char* paths[] = {
            "/usr/share/fonts/fonts-go/Go-Regular.ttf",
            "/usr/share/fonts/fonts-go/Go-Mono.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        };
        for (const char* p : paths)
            if (font_.loadFromFile(p)) { fontLoaded_ = true; return; }
    }

    // ── Events ───────────────────────────────────────────────────────────────
    void processEvents() {
        sf::Event ev;
        while (window_.pollEvent(ev)) {
            if (ev.type == sf::Event::Closed) window_.close();
            if (ev.type == sf::Event::KeyPressed &&
                ev.key.code == sf::Keyboard::Escape) window_.close();
        }
    }

    // ── Cellule cible selon la phase ─────────────────────────────────────────
    world::Cell slaveTargetCell(int i) const {
        switch (slaves_[i]->phase_.load()) {
            case Slave::Phase::GoingToStore:
            case Slave::Phase::AtStore:
                return storeCell_;
            case Slave::Phase::GoingToFridge:
            case Slave::Phase::WaitingFridge:
                return fridgeCell_;
            default:
                return {slaves_[i]->homeCol, slaves_[i]->homeRow};
        }
    }

    world::Cell nobleTargetCell(int i) const {
        switch (nobles_[i]->phase_.load()) {
            case Noble::Phase::GoingToFridge:
            case Noble::Phase::WaitingFridge:
                return fridgeCell_;
            default:
                return {nobles_[i]->homeCol, nobles_[i]->homeRow};
        }
    }

    // ── Recalcul A* ──────────────────────────────────────────────────────────
    void updateSlavePath(int i) {
        auto start = nearestWalkable(world::pixelToCell(slaveAnims_[i].getPosition()));
        auto goal  = slaveTargetCell(i);
        auto path  = world::findPixelPath(grid_, start, goal);
        if (!path.empty()) slaveAnims_[i].setPath(std::move(path));
    }

    void updateNoblePath(int i) {
        auto start = nearestWalkable(world::pixelToCell(nobleAnims_[i].getPosition()));
        auto goal  = nobleTargetCell(i);
        auto path  = world::findPixelPath(grid_, start, goal);
        if (!path.empty()) nobleAnims_[i].setPath(std::move(path));
    }

    // Trouve la cellule marchable la plus proche (rayon 3) en cas de position invalide
    world::Cell nearestWalkable(world::Cell c) const {
        if (world::isWalkable(grid_[c.row][c.col])) return c;
        for (int radius = 1; radius <= 3; ++radius)
            for (int dr = -radius; dr <= radius; ++dr)
                for (int dc = -radius; dc <= radius; ++dc) {
                    if (std::abs(dr) != radius && std::abs(dc) != radius) continue;
                    world::Cell nb{c.col+dc, c.row+dr};
                    if (nb.col<0||nb.col>=world::COLS||nb.row<0||nb.row>=world::ROWS) continue;
                    if (world::isWalkable(grid_[nb.row][nb.col])) return nb;
                }
        return c;
    }

    // ── Update ───────────────────────────────────────────────────────────────
    void update(float dt) {
        for (int i = 0; i < (int)slaves_.size(); ++i) {
            auto phase = slaves_[i]->phase_.load();
            if (phase != prevSlavePhases_[i]) {
                prevSlavePhases_[i] = phase;
                updateSlavePath(i);
            }
            slaveAnims_[i].update(dt);
        }
        for (int i = 0; i < (int)nobles_.size(); ++i) {
            auto phase = nobles_[i]->phase_.load();
            if (phase != prevNoblePhases_[i]) {
                prevNoblePhases_[i] = phase;
                updateNoblePath(i);
            }
            nobleAnims_[i].update(dt);
        }
    }

    // ── Render ───────────────────────────────────────────────────────────────
    void render() {
        window_.clear({20, 15, 10});
        window_.draw(tileMap_);
        drawFridgeSlots();

        // Léger décalage par agent pour éviter la superposition totale
        for (int i = 0; i < (int)slaves_.size(); ++i) {
            auto pos = slaveAnims_[i].getPosition();
            float dx = float((i % 2) * 10 - 5);
            float dy = -6.f;
            float ox = pos.x + dx;
            float oy = pos.y + dy;

            bool blocked = (slaves_[i]->phase_.load() == Slave::Phase::WaitingFridge);
            if (blocked) {
                blockedRing_.setPosition(ox - CHAR_HALF - 4.f, oy - CHAR_HALF - 4.f);
                window_.draw(blockedRing_);
            }

            slaveSprites_[i].setColor(blocked ? sf::Color{255,100,100} : sf::Color::White);
            slaveSprites_[i].setPosition(ox - CHAR_HALF, oy - CHAR_HALF);
            window_.draw(slaveSprites_[i]);

            // Beer dots
            int beers = slaves_[i]->holdingBeerCount_.load();
            for (int b = 0; b < beers; ++b) {
                beerDot_.setPosition(ox - CHAR_HALF + CHAR_SCALE * CHAR_SRC + 2.f + b * 10.f,
                                     oy - CHAR_HALF);
                window_.draw(beerDot_);
            }
        }

        for (int i = 0; i < (int)nobles_.size(); ++i) {
            auto pos = nobleAnims_[i].getPosition();
            float dx = float((i % 2) * 10 - 5);
            float dy = +6.f;
            float ox = pos.x + dx;
            float oy = pos.y + dy;

            bool blocked = (nobles_[i]->phase_.load() == Noble::Phase::WaitingFridge);
            if (blocked) {
                blockedRing_.setPosition(ox - CHAR_HALF - 4.f, oy - CHAR_HALF - 4.f);
                window_.draw(blockedRing_);
            }

            nobleSprites_[i].setColor(blocked ? sf::Color{255,100,100} : sf::Color::White);
            nobleSprites_[i].setPosition(ox - CHAR_HALF, oy - CHAR_HALF);
            window_.draw(nobleSprites_[i]);

            if (nobles_[i]->holdingBeer_.load()) {
                beerDot_.setPosition(ox - CHAR_HALF + CHAR_SCALE * CHAR_SRC + 2.f,
                                     oy - CHAR_HALF);
                window_.draw(beerDot_);
            }
        }

        if (hud_) hud_->draw(window_);
        window_.display();
    }

    // ── Slots de bieres dans le frigo ─────────────────────────────────────────
    // Frigo intérieur : cols 4-19, rows 28-39 → pixel (64,448) à (320,624)
    void drawFridgeSlots() {
        auto count = fridge_.count();
        const float bx = 4.f  * world::TILE_SIZE + 10.f;
        const float by = 28.f * world::TILE_SIZE + 14.f;
        for (std::size_t i = 0; i < 12; ++i) {
            sf::RectangleShape slot({18.f, 26.f});
            float x = bx + float(i % 4) * 52.f;
            float y = by + float(i / 4) * 34.f;
            slot.setPosition(x, y);
            slot.setOutlineThickness(1.f);
            slot.setOutlineColor({0, 50, 70});
            slot.setFillColor(i < count ? sf::Color{255, 200, 50} : sf::Color{30, 70, 90});
            window_.draw(slot);
        }
    }

    // ── Membres ───────────────────────────────────────────────────────────────
    sf::RenderWindow    window_;
    world::Grid         grid_;
    world::Cell         storeCell_;
    world::Cell         fridgeCell_;
    TileMap             tileMap_;
    sf::Texture         charTex_;

    Fridge&             fridge_;
    std::vector<Slave*> slaves_;
    std::vector<Noble*> nobles_;

    std::vector<Animator>      slaveAnims_;
    std::vector<Animator>      nobleAnims_;
    std::vector<sf::Sprite>    slaveSprites_;
    std::vector<sf::Sprite>    nobleSprites_;
    std::vector<Slave::Phase>  prevSlavePhases_;
    std::vector<Noble::Phase>  prevNoblePhases_;

    sf::CircleShape     beerDot_;
    sf::CircleShape     blockedRing_;

    sf::Font            font_;
    bool                fontLoaded_{false};
    std::unique_ptr<HUD> hud_;
};
