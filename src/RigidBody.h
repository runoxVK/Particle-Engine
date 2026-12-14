#ifndef RIGIDBODY_H
#define RIGIDBODY_H

#include <box2d/box2d.h>
#include <vector>

struct RBCell {
    int lx, ly;  // local cell offset from body origin
    int shade;   // baked at spawn so the texture doesn't shimmer on rotation
};

// Box2D owns the physics state; we own the grid representation
struct RigidBody {
    b2Body*             body;   // non-owning pointer — destroyed with the b2World
    std::vector<RBCell> cells;

    RigidBody(b2Body* b, std::vector<RBCell> c)
        : body(b), cells(std::move(c)) {}
};

#endif
