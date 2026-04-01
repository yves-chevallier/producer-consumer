#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>
#include <unordered_map>
#include <vector>
#include <SFML/System/Vector2.hpp>
#include "World.hpp"

namespace world {

// ─── Cellule de grille ───────────────────────────────────────────────────────
struct Cell {
    int col{}, row{};
    bool operator==(const Cell& o) const noexcept { return col == o.col && row == o.row; }
    bool operator< (const Cell& o) const noexcept {
        return row != o.row ? row < o.row : col < o.col;
    }
};

struct CellHash {
    std::size_t operator()(const Cell& c) const noexcept {
        std::size_t h1 = std::hash<int>{}(c.col);
        std::size_t h2 = std::hash<int>{}(c.row);
        return h1 ^ (h2 * 2654435761u);
    }
};

// ─── Conversions cellule ↔ pixel ─────────────────────────────────────────────
inline sf::Vector2f cellCenter(Cell c) {
    return { (c.col + 0.5f) * TILE_SIZE, (c.row + 0.5f) * TILE_SIZE };
}

inline Cell pixelToCell(sf::Vector2f pos) {
    int col = static_cast<int>(pos.x / TILE_SIZE);
    int row = static_cast<int>(pos.y / TILE_SIZE);
    col = std::max(0, std::min(COLS - 1, col));
    row = std::max(0, std::min(ROWS - 1, row));
    return {col, row};
}

// ─── A* — 8 directions ───────────────────────────────────────────────────────
// Retourne le chemin de start à goal (inclus, ou vide si impossible).
// Coût diagonal = 1.414 × tileCost.  Heuristique : distance euclidienne.
// Les cases dont tileCost < 0 sont impassables.
// Le blocage de coin est activé : un pas diagonal est refusé si l'un des deux
// voisins cardinaux adjacents est impassable (évite le clipping dans les angles).
inline std::vector<Cell> findPath(const Grid& grid, Cell start, Cell goal) {
    auto inBounds = [](Cell c) {
        return c.col >= 0 && c.col < COLS && c.row >= 0 && c.row < ROWS;
    };

    if (!inBounds(start) || !inBounds(goal))                      return {};
    if (!isWalkable(grid[start.row][start.col]))                   return {};
    if (!isWalkable(grid[goal.row][goal.col]))                     return {};
    if (start == goal)                                             return {start};

    using Score = std::unordered_map<Cell, float, CellHash>;
    using Parent = std::unordered_map<Cell, Cell, CellHash>;

    Score  g;
    Parent parent;

    // File de priorité : (f-score, cellule) — min-heap
    using Entry = std::pair<float, Cell>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open;

    auto h = [&](Cell c) {
        float dx = float(c.col - goal.col), dy = float(c.row - goal.row);
        return std::sqrt(dx*dx + dy*dy);   // admissible : coût min = 1
    };

    g[start] = 0.f;
    open.push({h(start), start});

    // 8 directions : 4 cardinales puis 4 diagonales
    constexpr std::array<int,8> DC = {0, 0, 1, -1,  1,-1, 1,-1};
    constexpr std::array<int,8> DR = {1,-1, 0,  0,  1, 1,-1,-1};

    while (!open.empty()) {
        auto [f_cur, cur] = open.top();  open.pop();

        if (cur == goal) {
            // Reconstruction du chemin
            std::vector<Cell> path;
            for (Cell c = goal; !(c == start); ) {
                path.push_back(c);
                c = parent[c];
            }
            path.push_back(start);
            std::reverse(path.begin(), path.end());
            return path;
        }

        float g_cur = g.count(cur) ? g.at(cur) : std::numeric_limits<float>::infinity();
        // Entrée périmée dans la file (lazy deletion)
        if (f_cur > g_cur + h(cur) + 1e-4f) continue;

        for (int i = 0; i < 8; ++i) {
            Cell next{cur.col + DC[i], cur.row + DR[i]};
            if (!inBounds(next)) continue;

            float cost = tileCost(grid[next.row][next.col]);
            if (cost < 0.f) continue;   // impassable

            bool diagonal = (DC[i] != 0 && DR[i] != 0);
            if (diagonal) {
                // Blocage de coin : les deux voisins cardinaux doivent être franchissables
                if (tileCost(grid[cur.row][next.col]) < 0.f) continue;
                if (tileCost(grid[next.row][cur.col]) < 0.f) continue;
            }

            float step   = diagonal ? 1.41421356f * cost : cost;
            float g_new  = g_cur + step;

            auto it = g.find(next);
            if (it == g.end() || g_new < it->second) {
                g[next]      = g_new;
                parent[next] = cur;
                open.push({g_new + h(next), next});
            }
        }
    }
    return {};  // aucun chemin
}

// ─── Chemin sous forme de positions pixel (centres des cellules) ─────────────
inline std::vector<sf::Vector2f> findPixelPath(const Grid& grid, Cell start, Cell goal) {
    auto cells = findPath(grid, start, goal);
    std::vector<sf::Vector2f> pts;
    pts.reserve(cells.size());
    for (auto& c : cells) pts.push_back(cellCenter(c));
    return pts;
}

} // namespace world
