#pragma once
#include <array>
#include <cstdint>
#include <fstream>
#include <string>

namespace world {

constexpr int TILE_SIZE = 16;
constexpr int COLS      = 80;
constexpr int ROWS      = 50;
constexpr int WIN_W     = COLS * TILE_SIZE;  // 1280
constexpr int WIN_H     = ROWS * TILE_SIZE;  // 800

// Positions clés (intérieur des bâtiments)
constexpr int FRIDGE_COL = 11;  constexpr int FRIDGE_ROW = 33;
constexpr int STORE_COL  = 67;  constexpr int STORE_ROW  = 33;

constexpr float FRIDGE_X = (FRIDGE_COL + 0.5f) * TILE_SIZE;
constexpr float FRIDGE_Y = (FRIDGE_ROW + 0.5f) * TILE_SIZE;
constexpr float STORE_X  = (STORE_COL  + 0.5f) * TILE_SIZE;
constexpr float STORE_Y  = (STORE_ROW  + 0.5f) * TILE_SIZE;

// Maisons : 0-1 = acheteurs (Slave), 2-3 = consommateurs (Noble)
struct HomeCell { int col, row; };
constexpr HomeCell HOMES[4] = {
    { 7, 7},   // Slave 0 — maison 1
    {22, 7},   // Slave 1 — maison 2
    {54, 7},   // Noble 0 — maison 4
    {70, 7},   // Noble 1 — maison 5
};

enum class Tile : uint8_t {
    Grass,      // .  herbe
    Wall,       // X  mur maison (terracotta)
    StoneWall,  // W  mur pierre grise (frigo/magasin)
    Bush,       // #  buisson/arbre
    Mushroom,   // M  champignon
    Path,       // :  chemin
    Floor,      // ~  parquet intérieur
    Door,       // D  porte
    Bed,        // L  lit
    Cupboard,   // C  armoire
    Table,      // T  table
};

inline float tileCost(Tile t) {
    switch (t) {
        case Tile::Grass:     return 8.0f;
        case Tile::Path:      return 1.0f;
        case Tile::Floor:     return 1.0f;
        case Tile::Door:      return 1.0f;
        case Tile::Bed:       return 3.0f;
        case Tile::Cupboard:  return 3.0f;
        case Tile::Table:     return 2.0f;
        case Tile::Mushroom:  return 8.0f;
        case Tile::Wall:
        case Tile::StoneWall:
        case Tile::Bush:      return -1.0f;
    }
    return -1.0f;
}

inline bool isWalkable(Tile t) { return tileCost(t) > 0.f; }

using Grid = std::array<std::array<Tile, COLS>, ROWS>;

inline Tile charToTile(char c) {
    switch (c) {
        case 'X': return Tile::Wall;
        case 'W': return Tile::StoneWall;
        case '#': return Tile::Bush;
        case 'M': return Tile::Mushroom;
        case ':': return Tile::Path;
        case '~': return Tile::Floor;
        case 'D': return Tile::Door;
        case 'L': return Tile::Bed;
        case 'C': return Tile::Cupboard;
        case 'T': return Tile::Table;
        case '.':
        default:  return Tile::Grass;
    }
}

// Charge la grille depuis map.txt (saute les 14 lignes d'en-tête)
inline Grid loadGrid(const std::string& path) {
    Grid g{};
    for (auto& row : g) row.fill(Tile::Grass);
    std::ifstream file(path);
    if (!file.is_open()) return g;
    std::string line;
    for (int i = 0; i < 14; ++i)
        if (!std::getline(file, line)) return g;
    int row = 0;
    while (std::getline(file, line) && row < ROWS) {
        for (int col = 0; col < COLS && col < (int)line.size(); ++col)
            g[row][col] = charToTile(line[col]);
        ++row;
    }
    return g;
}

} // namespace world
