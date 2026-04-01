#include "domain/Fridge.hpp"
#include "domain/Slave.hpp"
#include "domain/Noble.hpp"
#include "render/GameLoop.hpp"
#include "world/World.hpp"

int main() {
    Fridge fridge;
    Slave slave0{fridge, world::HOMES[0].col, world::HOMES[0].row};
    Slave slave1{fridge, world::HOMES[1].col, world::HOMES[1].row};
    Noble noble0{fridge, world::HOMES[2].col, world::HOMES[2].row};
    Noble noble1{fridge, world::HOMES[3].col, world::HOMES[3].row};
    GameLoop loop{fridge, {&slave0, &slave1}, {&noble0, &noble1}};
    loop.run();
    return 0;
}
