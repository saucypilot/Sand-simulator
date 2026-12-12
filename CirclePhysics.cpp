#include "CirclePhysics.h"
#include <algorithm>
#include <cmath>

bool circleIntersectsCell(const Circle& circle, int x, int y, int cellSize) {
    const float left = static_cast<float>(x * cellSize);
    const float top = static_cast<float>(y * cellSize);
    const float closestX = (std::max)(left, (std::min)(circle.x, left + cellSize));
    const float closestY = (std::max)(top, (std::min)(circle.y, top + cellSize));
    const float dx = circle.x - closestX;
    const float dy = circle.y - closestY;
    return dx * dx + dy * dy < circle.radius * circle.radius;
}

void updateCirclePhysics(Circle& circle, int screenWidth, int screenHeight,
    float dt, const TerrainCollision& overlapsTerrain, float gravityScale) {
    if (dt <= 0.0f) return;

    constexpr float gravity = 2880.0f; // Pixels per second squared.
    constexpr float restitution = 0.65f;
    constexpr float restingSpeed = 60.0f;
    const auto blocked = [&](const Circle& proposed) {
        return proposed.x - proposed.radius < 0.0f ||
            proposed.x + proposed.radius > screenWidth ||
            proposed.y - proposed.radius < 0.0f ||
            proposed.y + proposed.radius > screenHeight ||
            (overlapsTerrain && overlapsTerrain(proposed));
    };

    // Recheck support every tick so removing sand wakes the body immediately.
    Circle supportProbe = circle;
    supportProbe.y += 0.05f;
    const bool supported = circle.velY >= 0.0f && blocked(supportProbe);
    if (supported) {
        circle.velY = 0.0f;
        circle.velX *= std::pow(0.98f, dt * 60.0f);
        if (std::abs(circle.velX) < 1.0f) circle.velX = 0.0f;
    } else {
        circle.velY += gravity * gravityScale * dt;
    }

    // At most one pixel per substep prevents tunneling through thin terrain.
    const int steps = (std::max)(1, static_cast<int>(std::ceil(
        (std::max)(std::abs(circle.velX), std::abs(circle.velY)) * dt)));
    const float stepTime = dt / steps;
    for (int step = 0; step < steps; ++step) {
        for (int axis = 0; axis < 2; ++axis) {
            float& velocity = axis == 0 ? circle.velX : circle.velY;
            if (velocity == 0.0f) continue;
            Circle proposed = circle;
            float& position = axis == 0 ? proposed.x : proposed.y;
            position += velocity * stepTime;
            if (!blocked(proposed)) {
                circle.x = proposed.x;
                circle.y = proposed.y;
                continue;
            }

            // Advance to contact rather than leaving a substep-sized air gap.
            const float origin = axis == 0 ? circle.x : circle.y;
            float low = 0.0f;
            float high = 1.0f;
            for (int iteration = 0; iteration < 16; ++iteration) {
                const float fraction = (low + high) * 0.5f;
                position = origin + velocity * stepTime * fraction;
                if (blocked(proposed)) high = fraction;
                else low = fraction;
            }
            (axis == 0 ? circle.x : circle.y) = origin + velocity * stepTime * low;
            velocity = std::abs(velocity) <= restingSpeed ? 0.0f : -velocity * restitution;
        }
    }
}
