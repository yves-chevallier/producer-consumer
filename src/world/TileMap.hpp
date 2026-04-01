#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "World.hpp"

// ─── Tiny-Town packed tileset ────────────────────────────────────────────────
// Format : 16x16 px par tuile, SANS marge (packed).
// Coordonnees pixel : col*16, row*16.
namespace TT {                               // TinyTown
    static constexpr int S = 16;             // taille source en px

    static sf::IntRect tile(int col, int row) {
        return { col * S, row * S, S, S };
    }

    // ── Selection des tuiles ────────────────────────────────────────────
    inline sf::IntRect grass()     { return tile(0, 0); }  // herbe verte
    inline sf::IntRect path()      { return tile(1, 8); }  // pierre grise
    inline sf::IntRect wall()      { return tile(1, 4); }  // bloc pierre fonce
    inline sf::IntRect bush_()     { return tile(5, 0); }  // buisson vert
    inline sf::IntRect floor_()    { return tile(1, 1); }  // parquet orange
    inline sf::IntRect door_()     { return tile(1, 7); }  // porte sombre
    inline sf::IntRect bed_()      { return tile(9, 6); }  // lit
    inline sf::IntRect table_()    { return tile(1, 6); }  // table bois
    inline sf::IntRect cupboard_() { return tile(0, 7); }  // armoire
}

// ─── TileMap : rendu en un seul draw call (sf::VertexArray + sf::Texture) ────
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
    void rebuild(const world::Grid& grid) {
        verts_.clear();
        verts_.setPrimitiveType(sf::Quads);

        const float DS = float(world::TILE_SIZE);   // 8 px d'affichage

        for (int r = 0; r < world::ROWS; ++r) {
            for (int c = 0; c < world::COLS; ++c) {
                sf::IntRect src = srcRect(grid[r][c], c, r);

                float px = c * DS,  py = r * DS;
                float tx = float(src.left),  ty = float(src.top);
                float tw = float(src.width), th = float(src.height);

                sf::Vertex v[4];
                v[0].position  = {px,    py   };  v[0].texCoords = {tx,    ty   };
                v[1].position  = {px+DS, py   };  v[1].texCoords = {tx+tw, ty   };
                v[2].position  = {px+DS, py+DS};  v[2].texCoords = {tx+tw, ty+th};
                v[3].position  = {px,    py+DS};  v[3].texCoords = {tx,    ty+th};

                for (auto& vtx : v) verts_.append(vtx);
            }
        }
    }

    static sf::IntRect srcRect(world::Tile t, int /*col*/, int /*row*/) {
        switch (t) {
            case world::Tile::Grass:    return TT::grass();
            case world::Tile::Wall:     return TT::wall();
            case world::Tile::Bush:     return TT::bush_();
            case world::Tile::Path:     return TT::path();
            case world::Tile::Floor:    return TT::floor_();
            case world::Tile::Door:     return TT::door_();
            case world::Tile::Bed:      return TT::bed_();
            case world::Tile::Cupboard: return TT::cupboard_();
            case world::Tile::Table:    return TT::table_();
        }
        return TT::grass();
    }

    void draw(sf::RenderTarget& target, sf::RenderStates states) const override {
        states.texture = &tex_;
        target.draw(verts_, states);
    }

    sf::Texture     tex_;
    sf::VertexArray verts_;
};
