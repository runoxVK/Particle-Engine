#ifndef STONE_H
#define STONE_H

#include "SDL3/SDL_pixels.h"
#include "World.h"
#include <SDL3/SDL.h>

// Stone is 3 — static, never moves, blocks everything
namespace Stone {

    inline void spawn(World& world, int x, int y){
        world.setCell(x, y, 3);
        world.setShade(x, y, SDL_rand(25) - 12);
    }

    inline SDL_Color color(int shade){
        return SDL_Color{ (Uint8)(0x80 + shade), (Uint8)(0x80 + shade),
                          (Uint8)(0x80 + shade), 255 };
    }

    inline bool isStone(World& world, int x, int y){
        return world.getCell(x, y) == 3;
    }

}
#endif
