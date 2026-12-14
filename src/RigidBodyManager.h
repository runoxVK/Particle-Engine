#ifndef RIGIDBODYMANAGER_H
#define RIGIDBODYMANAGER_H

#include "RigidBody.h"
#include "World.h"
#include <SDL3/SDL.h>
#include <vector>
#include <cmath>

// Rigid body cell type = 4
namespace RBManager {

    inline constexpr float GRAVITY     = 0.2f;
    inline constexpr float RESTITUTION = 0.3f;  // bounciness on impact
    inline constexpr float FRICTION    = 0.80f;  // applied to vx while grounded
    inline constexpr float ANG_DAMP    = 0.97f;  // angular drag per frame
    inline constexpr float LIN_DAMP    = 0.999f; // air resistance

    inline SDL_Color cellColor(int shade){
        return SDL_Color{ (Uint8)(0x8B + shade), (Uint8)(0x6B + shade),
                          (Uint8)(0x3A + shade), 255 };
    }

    // Clear this body's grid cells — called before each physics step
    inline void erase(World& world, const RigidBody& rb){
        for(const auto& c : rb.cells){
            int wx, wy;
            rb.cellWorldPos(c, wx, wy);
            if(world.getCell(wx, wy) == 4) world.setCell(wx, wy, 0);
        }
    }

    // Write the body back into the grid at its current pose
    inline void stamp(World& world, const RigidBody& rb){
        for(const auto& c : rb.cells){
            int wx, wy;
            rb.cellWorldPos(c, wx, wy);
            world.setCell(wx, wy, 4);
            world.setShade(wx, wy, c.shade);
        }
    }

    // Returns true if the body at testX/testY/testAngle would overlap any solid
    // Sand (1) and water (2) are NOT solid — the body displaces them
    inline bool overlaps(const World& world, const RigidBody& rb,
                         float testX, float testY, float testAngle){
        float cosA = cosf(testAngle);
        float sinA = sinf(testAngle);
        for(const auto& c : rb.cells){
            int gx = (int)roundf(testX + c.lx * cosA - c.ly * sinA);
            int gy = (int)roundf(testY + c.lx * sinA + c.ly * cosA);
            int cell = world.getCell(gx, gy);
            // Stone, other rigid bodies, and the out-of-bounds sentinel are solid
            if(cell == 3 || cell == 4 || cell == 100) return true;
        }
        return false;
    }

    inline void update(World& world, std::vector<RigidBody>& bodies){
        for(auto& rb : bodies){
            erase(world, rb);

            rb.vy += GRAVITY;
            rb.grounded = false;

            // X axis — try full step, bounce if blocked
            if(!overlaps(world, rb, rb.x + rb.vx, rb.y, rb.angle)){
                rb.x += rb.vx;
            } else {
                rb.vx = -rb.vx * RESTITUTION;
            }

            // Y axis — test with updated x so the body slides along surfaces
            if(!overlaps(world, rb, rb.x, rb.y + rb.vy, rb.angle)){
                rb.y += rb.vy;
            } else {
                if(rb.vy > 0) rb.grounded = true; // moving downward = hitting floor
                rb.vy = -rb.vy * RESTITUTION;
            }

            // Rotation — only if the new angle doesn't clip into something
            float newAngle = rb.angle + rb.angularVel;
            if(!overlaps(world, rb, rb.x, rb.y, newAngle)){
                rb.angle = newAngle;
            } else {
                rb.angularVel = -rb.angularVel * RESTITUTION;
            }

            if(rb.grounded) rb.vx *= FRICTION;
            rb.angularVel *= ANG_DAMP;
            rb.vx *= LIN_DAMP;

            // Kill tiny velocities so resting bodies don't jitter forever
            if(fabsf(rb.vx) < 0.005f)                rb.vx = 0.0f;
            if(rb.grounded && fabsf(rb.vy) < 0.1f)   rb.vy = 0.0f;
            if(fabsf(rb.angularVel) < 0.0001f)        rb.angularVel = 0.0f;

            stamp(world, rb);
        }
    }

    // Spawn a W x H solid rectangle centered at (cx, cy) with a small random spin
    inline void spawnBox(World& world, std::vector<RigidBody>& bodies,
                         float cx, float cy, int w, int h){
        std::vector<RBCell> cells;
        cells.reserve(w * h);
        for(int dy = 0; dy < h; dy++){
            for(int dx = 0; dx < w; dx++){
                int lx = dx - w / 2;
                int ly = dy - h / 2;
                int shade = SDL_rand(25) - 12;
                cells.push_back({lx, ly, shade});
            }
        }
        RigidBody rb(cx, cy, std::move(cells));
        rb.angularVel = (SDL_rand(100) - 50) * 0.0005f; // slight tumble on spawn
        bodies.push_back(std::move(rb));
        stamp(world, bodies.back());
    }

}

#endif
