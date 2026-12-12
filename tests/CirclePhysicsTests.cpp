#include "CirclePhysics.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    constexpr float dt = 1.0f / 60.0f;
    Circle resting{ 100.0f, 190.0f, 10, 0.0f, 0.0f };
    for (int tick = 0; tick < 1200; ++tick) {
        updateCirclePhysics(resting, 400, 200, dt);
        assert(resting.y == 190.0f && resting.velY == 0.0f);
    }

    Circle falling{ 100.0f, 30.0f, 10, 0.0f, 0.0f };
    bool bounced = false;
    for (int tick = 0; tick < 1200; ++tick) {
        updateCirclePhysics(falling, 400, 200, dt);
        bounced = bounced || falling.velY < 0.0f;
        assert(falling.y + falling.radius <= 200.0f);
    }
    assert(bounced && falling.velY == 0.0f);
    assert(std::abs(falling.y - 190.0f) < 0.05f);

    // A one-cell-thick sand shelf must stop even a fast-moving body.
    bool shelfPresent = true;
    const TerrainCollision shelf = [&](const Circle& body) {
        if (!shelfPresent) return false;
        for (int x = 0; x < 100; ++x) {
            if (circleIntersectsCell(body, x, 40, 3)) return true;
        }
        return false;
    };
    Circle onSand{ 100.0f, 30.0f, 10, 0.0f, 6000.0f };
    for (int tick = 0; tick < 1200; ++tick) {
        updateCirclePhysics(onSand, 300, 200, dt, shelf);
        assert(!shelf(onSand));
        assert(onSand.y <= 110.05f);
    }
    assert(onSand.velY == 0.0f && std::abs(onSand.y - 110.0f) < 0.05f);
    shelfPresent = false;
    updateCirclePhysics(onSand, 300, 200, dt, shelf);
    assert(onSand.velY > 0.0f && onSand.y > 110.0f);

    Circle wall{ 10.0f, 50.0f, 10, -100.0f, 0.0f };
    updateCirclePhysics(wall, 300, 200, dt);
    assert(wall.x >= 10.0f && wall.velX > 0.0f);
    const Circle unchanged = wall;
    updateCirclePhysics(wall, 300, 200, 0.0f);
    assert(wall.x == unchanged.x && wall.y == unchanged.y);

    assert(circleIntersectsCell(Circle{ 5.0f, 5.0f, 4, 0.0f, 0.0f }, 1, 1, 3));
    assert(!circleIntersectsCell(Circle{ 5.0f, 5.0f, 4, 0.0f, 0.0f }, 5, 5, 3));
    std::cout << "Circle physics checks passed\n";
}
