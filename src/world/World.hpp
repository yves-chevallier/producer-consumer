#pragma once
#include <array>
#include <cstdint>
#include <fstream>
#include <string>

namespace world {

constexpr int TILE_SIZE = 16;
constexpr int COLS      = 80;
constexpr int ROWS      = 50;

// Positions clés (intérieur des bâtiments) - fallback par défaut
constexpr int DEFAULT_FRIDGE_COL = 11;  constexpr int DEFAULT_FRIDGE_ROW = 33;
constexpr int DEFAULT_STORE_COL  = 67;  constexpr int DEFAULT_STORE_ROW  = 33;

// Maisons : 0-1 = acheteurs (Slave), 2-3 = consommateurs (Noble) - fallback
struct HomeCell { int col, row; };
constexpr HomeCell DEFAULT_HOMES[4] = {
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

struct Cell {
    int col{}, row{};
    bool operator==(const Cell& o) const noexcept { return col == o.col && row == o.row; }
    bool operator< (const Cell& o) const noexcept {
        return row != o.row ? row < o.row : col < o.col;
    }
};

struct MapData {
    Grid grid{};
    std::array<HomeCell, 4> homes{DEFAULT_HOMES[0], DEFAULT_HOMES[1],
                                  DEFAULT_HOMES[2], DEFAULT_HOMES[3]};
    Cell fridge{DEFAULT_FRIDGE_COL, DEFAULT_FRIDGE_ROW};
    Cell store{DEFAULT_STORE_COL, DEFAULT_STORE_ROW};
    int cols{COLS};
    int rows{ROWS};
};

// Charge la grille depuis map.txt (saute les 14 lignes d'en-tête)
// Marqueurs:
// - '0'..'3' = maisons (0-1 esclaves, 2-3 nobles)
// - '?' = magasin (achat)
// - '!' = frigo (consommation)
inline MapData loadMap(const std::string& path) {
    MapData out;
    for (auto& row : out.grid) row.fill(Tile::Grass);

    std::ifstream file(path);
    if (!file.is_open()) return out;

    std::string line;
    bool started = false;
    int row = 0;
    int maxCols = 0;
    while (std::getline(file, line)) {
        if (!started) {
            if (line.find_first_of(".#XW:~LCTDM0123?!") == std::string::npos) {
                continue; // entête
            }
            started = true;
        }
        if (row >= ROWS) break;
        if ((int)line.size() > maxCols) maxCols = (int)line.size();
        for (int col = 0; col < COLS && col < (int)line.size(); ++col) {
            char c = line[col];
            if (c >= '0' && c <= '3') {
                int idx = c - '0';
                out.homes[idx] = {col, row};
                out.grid[row][col] = Tile::Floor;
            } else if (c >= '1' && c <= '4') {
                int idx = (c - '1');
                out.homes[idx] = {col, row};
                out.grid[row][col] = Tile::Floor;
            } else if (c == '?') {
                out.store = {col, row};
                out.grid[row][col] = Tile::Floor;
            } else if (c == '!') {
                out.fridge = {col, row};
                out.grid[row][col] = Tile::Floor;
            } else {
                out.grid[row][col] = charToTile(c);
            }
        }
        ++row;
    }
    out.rows = row;
    out.cols = std::max(1, std::min(COLS, maxCols));
    return out;
}

} // namespace world
