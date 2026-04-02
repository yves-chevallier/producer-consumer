#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "World.hpp"

// ─── Tiny-Town packed tileset ─────────────────────────────────────────────────
// 16×16 px par tuile, SANS marge (packed). col*16, row*16.
namespace TT {
    static constexpr int S = 16;
    static sf::IntRect tile(int col, int row) { return {col*S, row*S, S, S}; }

    inline sf::IntRect grass()        { return tile(0, 0); }  // herbe verte
    inline sf::IntRect path()         { return tile(1, 8); }  // cobblestone
    inline sf::IntRect floor_()       { return tile(1, 1); }  // parquet orange
    inline sf::IntRect houseWall()    { return tile(5, 4); }  // terracotta brun
    inline sf::IntRect stoneWall()    { return tile(1, 4); }  // pierre grise
    inline sf::IntRect door_()        { return tile(1, 7); }  // porte sombre
    inline sf::IntRect bed_()         { return tile(9, 6); }  // lit
    inline sf::IntRect table_()       { return tile(1, 6); }  // table bois
    inline sf::IntRect cupboard_()    { return tile(0, 7); }  // armoire
    inline sf::IntRect mushroom()     { return tile(5, 2); }  // champignon rouge
    inline sf::IntRect bush()         { return tile(5, 0); }  // buisson rond
    inline sf::IntRect tallTreeTop()  { return tile(4, 0); }  // pin haut (sommet)
    inline sf::IntRect tallTreeBase() { return tile(4, 1); }  // pin haut (base)
    inline sf::IntRect starBush()     { return tile(7, 1); }  // grand buisson
    inline sf::IntRect starArm()      { return tile(6, 0); }  // feuillage
}

// ─── TileMap ──────────────────────────────────────────────────────────────────
class TileMap : public sf::Drawable {
public:
    TileMap() = default;

    bool load(const std::string& tilesetPath, const world::Grid& grid) {
        if (!tex_.loadFromFile(tilesetPath)) return false;
        tex_.setSmooth(false);
        rebuild(grid);
        return true;
    }

private:
    static bool isBush(const world::Grid& g, int c, int r) {
        return c >= 0 && c < world::COLS && r >= 0 && r < world::ROWS
            && g[r][c] == world::Tile::Bush;
    }

    static sf::IntRect srcRect(const world::Grid& grid, world::Tile t, int col, int row) {
        switch (t) {
            case world::Tile::Grass:     return TT::grass();
            case world::Tile::Wall:      return TT::houseWall();
            case world::Tile::StoneWall: return TT::stoneWall();
            case world::Tile::Path:      return TT::path();
            case world::Tile::Floor:     return TT::floor_();
            case world::Tile::Door:      return TT::door_();
            case world::Tile::Bed:       return TT::bed_();
            case world::Tile::Cupboard:  return TT::cupboard_();
            case world::Tile::Table:     return TT::table_();
            case world::Tile::Mushroom:  return TT::mushroom();
            case world::Tile::Bush: {
                bool above = isBush(grid, col, row-1);
                bool below = isBush(grid, col, row+1);
                bool left  = isBush(grid, col-1, row);
                bool right = isBush(grid, col+1, row);
                // Arbre haut : paire verticale
                if (below && !above && !left && !right) return TT::tallTreeTop();
                if (above && !below && !left && !right) return TT::tallTreeBase();
                // Grand buisson : centre étoile (4 voisins)
                if (above && below && left && right)    return TT::starBush();
                // Branche d'étoile
                if (above || below || left || right)    return TT::starArm();
                return TT::bush();
            }
        }
        return TT::grass();
    }

    void rebuild(const world::Grid& grid) {
        verts_.clear();
        verts_.setPrimitiveType(sf::Quads);
        const float DS = float(world::TILE_SIZE);
        for (int r = 0; r < world::ROWS; ++r) {
            for (int c = 0; c < world::COLS; ++c) {
                sf::IntRect src = srcRect(grid, grid[r][c], c, r);
                float px = c * DS,  py = r * DS;
                float tx = float(src.left),  ty = float(src.top);
                float tw = float(src.width), th = float(src.height);
                sf::Vertex v[4];
                v[0].position = {px,    py   }; v[0].texCoords = {tx,    ty   };
                v[1].position = {px+DS, py   }; v[1].texCoords = {tx+tw, ty   };
                v[2].position = {px+DS, py+DS}; v[2].texCoords = {tx+tw, ty+th};
                v[3].position = {px,    py+DS}; v[3].texCoords = {tx,    ty+th};
                for (auto& vtx : v) verts_.append(vtx);
            }
        }
    }

    void draw(sf::RenderTarget& target, sf::RenderStates states) const override {
        states.texture = &tex_;
        target.draw(verts_, states);
    }

    sf::Texture     tex_;
    sf::VertexArray verts_;
};
