#ifndef RIGIDBODYMANAGER_H
#define RIGIDBODYMANAGER_H

#include "RigidBody.h"
#include "World.h"
#include <SDL3/SDL.h>
#include <unordered_set>
#include <vector>
#include <cmath>

class RigidBodyManager {
public:
    // 1 cell = INV_SCALE metres; Box2D likes objects in the 0.1–10 m range
    static constexpr float SCALE     = 20.0f;
    static constexpr float INV_SCALE = 1.0f / SCALE;

    // Tunable particle↔body force multipliers
    static constexpr float SAND_FORCE     = 0.05f;  // N per sand cell resting on top
    static constexpr float WATER_BUOYANCY = 0.03f;  // N per water cell adjacent to body

    b2World              b2world;
    std::vector<RigidBody> bodies;

    std::unordered_set<uint32_t> stoneKeys; // prevents double-registering stone cells

    // Creates a 1-unit-thick static wall centred at (cx, cy) with half-extents (hw, hh)
    void makeWall(float cx, float cy, float hw, float hh) {
        b2BodyDef bd;
        bd.position.Set(cx, cy);
        b2Body* wall = b2world.CreateBody(&bd);
        b2PolygonShape box;
        box.SetAsBox(hw, hh);
        wall->CreateFixture(&box, 0.0f);
    }

    RigidBodyManager() : b2world(b2Vec2(0.0f, 9.8f)) {
        // Four solid walls — one per edge so boxes can't fall out of the world.
        // Using b2PolygonShape boxes avoids chain-shape winding quirks entirely.
        float W = World::WIDTH  * INV_SCALE;
        float H = World::HEIGHT * INV_SCALE;
        float T = INV_SCALE;  // 1-cell thickness per wall

        makeWall(W * 0.5f,  -T * 0.5f, W * 0.5f, T * 0.5f); // top
        makeWall(W * 0.5f, H + T*0.5f, W * 0.5f, T * 0.5f); // bottom (floor)
        makeWall(-T * 0.5f, H * 0.5f,  T * 0.5f, H * 0.5f); // left
        makeWall(W + T*0.5f, H * 0.5f, T * 0.5f, H * 0.5f); // right
    }

    static SDL_Color cellColor(int shade) {
        return SDL_Color{ (Uint8)(0x8B + shade), (Uint8)(0x6B + shade),
                          (Uint8)(0x3A + shade), 255 };
    }

    // Grid position of a local cell using Box2D's current body pose
    void cellWorldPos(const RigidBody& rb, const RBCell& c, int& wx, int& wy) const {
        b2Vec2 local(c.lx * INV_SCALE, c.ly * INV_SCALE);
        b2Vec2 wp = rb.body->GetWorldPoint(local); // applies position + rotation
        wx = (int)roundf(wp.x * SCALE);
        wy = (int)roundf(wp.y * SCALE);
    }

    void erase(World& world, const RigidBody& rb) {
        for(const auto& c : rb.cells){
            int wx, wy;
            cellWorldPos(rb, c, wx, wy);
            if(wx < 0 || wx >= World::WIDTH || wy < 0 || wy >= World::HEIGHT) continue;
            if(world.getCell(wx, wy) == 4) world.setCell(wx, wy, 0);
        }
    }

    void stamp(World& world, const RigidBody& rb) {
        for(const auto& c : rb.cells){
            int wx, wy;
            cellWorldPos(rb, c, wx, wy);
            if(wx < 0 || wx >= World::WIDTH || wy < 0 || wy >= World::HEIGHT) continue;
            world.setCell(wx, wy, 4);
            world.setShade(wx, wy, c.shade);
        }
    }

    // Accumulate forces from adjacent sand (weight) and water (buoyancy)
    void applyParticleForces(World& world, RigidBody& rb) {
        for(const auto& c : rb.cells){
            int wx, wy;
            cellWorldPos(rb, c, wx, wy);

            // Sand resting directly on top of a cell adds weight
            if(world.getCell(wx, wy - 1) == 1)
                rb.body->ApplyForceToCenter(b2Vec2(0.0f, SAND_FORCE), true);

            // Each water neighbour contributes buoyancy
            int water = 0;
            if(world.getCell(wx + 1, wy    ) == 2) water++;
            if(world.getCell(wx - 1, wy    ) == 2) water++;
            if(world.getCell(wx,     wy + 1) == 2) water++;
            if(world.getCell(wx,     wy - 1) == 2) water++;
            if(water > 0)
                rb.body->ApplyForceToCenter(b2Vec2(0.0f, -WATER_BUOYANCY * water), true);
        }
    }

    void update(World& world) {
        for(auto& rb : bodies) erase(world, rb);
        for(auto& rb : bodies) applyParticleForces(world, rb);

        // Box2D resolves all collisions and integrates velocity/position/rotation
        b2world.Step(1.0f / 60.0f, 8, 6);

        for(auto& rb : bodies) stamp(world, rb);
    }

    // Spawn an odd-sized W×H rectangle of rigid-body cells centered at (cx, cy)
    // Odd dimensions keep cells perfectly centred on the Box2D origin
    void spawnBox(World& world, float cx, float cy, int w, int h) {
        b2BodyDef def;
        def.type           = b2_dynamicBody;
        def.position.Set(cx * INV_SCALE, cy * INV_SCALE);
        def.angularDamping = 0.05f;
        def.linearDamping  = 0.01f;
        def.bullet         = true; // enables CCD so fast boxes don't tunnel through walls
        b2Body* body = b2world.CreateBody(&def);

        b2PolygonShape shape;
        // half-extents: (w/2) cells × INV_SCALE m/cell
        shape.SetAsBox((w / 2.0f) * INV_SCALE, (h / 2.0f) * INV_SCALE);

        b2FixtureDef fix;
        fix.shape       = &shape;
        fix.density     = 1.0f;
        fix.friction    = 0.5f;
        fix.restitution = 0.3f;
        body->CreateFixture(&fix);

        // Slight random spin on spawn so bodies tumble naturally on impact
        body->SetAngularVelocity((SDL_rand(100) - 50) * 0.003f);

        std::vector<RBCell> cells;
        cells.reserve(w * h);
        for(int dy = -(h / 2); dy <= h / 2; dy++)
            for(int dx = -(w / 2); dx <= w / 2; dx++)
                cells.push_back({dx, dy, SDL_rand(25) - 12});

        bodies.emplace_back(body, std::move(cells));
        stamp(world, bodies.back());
    }

    // Register a painted stone cell as a static Box2D box so bodies collide with it
    void registerStoneCell(int x, int y) {
        uint32_t key = (uint32_t)(y * World::WIDTH + x);
        if(stoneKeys.count(key)) return; // already registered

        stoneKeys.insert(key);

        b2BodyDef def; // default = b2_staticBody
        def.position.Set((x + 0.5f) * INV_SCALE, (y + 0.5f) * INV_SCALE);
        b2Body* sBody = b2world.CreateBody(&def);

        b2PolygonShape shape;
        shape.SetAsBox(0.5f * INV_SCALE, 0.5f * INV_SCALE);
        sBody->CreateFixture(&shape, 0.0f);
    }
};

#endif
