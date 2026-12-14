#ifndef RIGIDBODY_H
#define RIGIDBODY_H

#include <vector>
#include <cmath>

// One cell that belongs to a rigid body — stores its local offset and shade
struct RBCell {
    int lx, ly;
    int shade;
};

struct RigidBody {
    float x, y;                 // world position (fractional cells)
    float vx    = 0.0f;
    float vy    = 0.0f;
    float angle = 0.0f;         // radians
    float angularVel = 0.0f;
    float mass;                 // cell count — used for future impulse math
    bool  grounded = false;

    std::vector<RBCell> cells;

    RigidBody(float startX, float startY, std::vector<RBCell> c)
        : x(startX), y(startY), mass((float)c.size()), cells(std::move(c)) {}

    // World-space grid position of a local cell at the body's current pose
    void cellWorldPos(const RBCell& c, int& wx, int& wy) const {
        float cosA = cosf(angle);
        float sinA = sinf(angle);
        wx = (int)roundf(x + c.lx * cosA - c.ly * sinA);
        wy = (int)roundf(y + c.lx * sinA + c.ly * cosA);
    }
};

#endif
