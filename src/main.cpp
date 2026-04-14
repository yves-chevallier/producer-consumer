#include "domain/Fridge.hpp"
#include "domain/Slave.hpp"
#include "domain/Noble.hpp"
#include "render/GameLoop.hpp"
#include "world/World.hpp"

int main() {
    const auto map = world::loadMap(std::string(MAPS_PATH) + "map.txt");
    Fridge fridge;
    Slave slave0{fridge, map.homes[0].col, map.homes[0].row};
    Slave slave1{fridge, map.homes[1].col, map.homes[1].row};
    Noble noble0{fridge, map.homes[2].col, map.homes[2].row};
    Noble noble1{fridge, map.homes[3].col, map.homes[3].row};
    GameLoop loop{fridge, {&slave0, &slave1}, {&noble0, &noble1}, map};
    loop.run();
    return 0;
}
