#pragma once
#include <array>
#include <cstdint>
#include <fstream>
#include <string>

namespace world {

constexpr int TILE_SIZE = 8;
constexpr int COLS      = 160;
constexpr int ROWS      = 100;
constexpr int WIN_W     = COLS * TILE_SIZE;  // 1280
constexpr int WIN_H     = ROWS * TILE_SIZE;  // 800

// Key cell positions
constexpr int FRIDGE_COL = 53;  constexpr int FRIDGE_ROW = 60;
constexpr int STORE_COL  =  9;  constexpr int STORE_ROW  = 74;

// Home positions (index 0-1 = buyers/slaves, 2-3 = consumers/nobles)
struct HomeCell { int col, row; };
constexpr HomeCell HOMES[4] = {
    { 8, 7},   // Slave 0
    {47, 7},   // Slave 1
    {89, 8},   // Noble 0
    {132, 8},  // Noble 1
};

// Pixel centers
constexpr float FRIDGE_X = (FRIDGE_COL + 0.5f) * TILE_SIZE;
constexpr float FRIDGE_Y = (FRIDGE_ROW + 0.5f) * TILE_SIZE;
constexpr float STORE_X  = (STORE_COL  + 0.5f) * TILE_SIZE;
constexpr float STORE_Y  = (STORE_ROW  + 0.5f) * TILE_SIZE;

enum class Tile : uint8_t {
    Grass,     // .
    Wall,      // X
    Bush,      // #
    Path,      // :
    Floor,     // ~
    Door,      // D
    Bed,       // L
    Cupboard,  // C
    Table,     // T
};

inline float tileCost(Tile t) {
    switch (t) {
        case Tile::Grass:    return 8.0f;
        case Tile::Path:     return 1.0f;
        case Tile::Floor:    return 1.0f;
        case Tile::Door:     return 1.0f;
        case Tile::Bed:      return 3.0f;
        case Tile::Cupboard: return 3.0f;
        case Tile::Table:    return 2.0f;
        case Tile::Wall:
        case Tile::Bush:     return -1.0f;
    }
    return -1.0f;
}

inline bool isWalkable(Tile t) { return tileCost(t) > 0.f; }

using Grid = std::array<std::array<Tile, COLS>, ROWS>;

inline Tile charToTile(char c) {
    switch (c) {
        case '#': return Tile::Bush;
        case 'X': return Tile::Wall;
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

// Load 160x100 grid from map.txt (skipping 14-line header)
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
