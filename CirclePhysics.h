#ifndef CIRCLE_PHYSICS_H
#define CIRCLE_PHYSICS_H

#include <functional>

struct Circle {
    float x, y;       // Position
    int radius;     // Radius
    float velX, velY; // Velocity in X and Y directions
};

// Return true when the proposed circle overlaps solid terrain.
using TerrainCollision = std::function<bool(const Circle&)>;

void updateCirclePhysics(Circle& circle, int screenWidth, int screenHeight,
    float dt, const TerrainCollision& overlapsTerrain = {}, float gravityScale = 1.0f);

bool circleIntersectsCell(const Circle& circle, int x, int y, int cellSize);

#endif
