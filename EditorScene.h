#pragma once

#include <fstream>
#include <iomanip>
#include <cstdio>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include "MaterialWorld.h"
#include "CirclePhysics.h"
#include <string>
#include <utility>

const int SCREEN_WIDTH = 1600;
const int SCREEN_HEIGHT = 800;
const int cellSize = 3;

const int gridWidth = SCREEN_WIDTH / cellSize;
const int gridHeight = SCREEN_HEIGHT / cellSize;

using World = MaterialWorld<gridWidth, gridHeight>;

// Reserve local outlets before moving any material, so a sealed pool blocks the body.
inline bool displaceFluids(World &world, const Circle &body) {
    std::vector<std::pair<int, int>> moves;
    const int left = (std::max)(0, static_cast<int>((body.x - body.radius) / cellSize));
    const int right = (std::min)(gridWidth - 1, static_cast<int>((body.x + body.radius) / cellSize));
    const int top = (std::max)(0, static_cast<int>((body.y - body.radius) / cellSize));
    const int bottom = (std::min)(gridHeight - 1, static_cast<int>((body.y + body.radius) / cellSize));
    for (int y = top; y <= bottom; ++y)
        for (int x = left; x <= right; ++x) {
            if (world.at(x, y) == Material::Empty || !circleIntersectsCell(body, x, y, cellSize))
                continue;
            bool found = false;
            for (const auto &d : std::array<std::pair<int, int>, 4>{{{0, -1}, {-1, 0}, {1, 0}, {0, 1}}}) {
                for (int distance = 1; distance <= 2 * body.radius / cellSize + 2; ++distance) {
                    int nx = x + d.first * distance, ny = y + d.second * distance;
                    if (nx < 0 || nx >= gridWidth || ny < 0 || ny >= gridHeight)
                        break;
                    auto material = world.at(nx, ny);
                    if (material != Material::Empty && properties(material).motion != Motion::Liquid &&
                        properties(material).motion != Motion::Gas)
                        break;
                    if (material != Material::Empty || circleIntersectsCell(body, nx, ny, cellSize))
                        continue;
                    int dest = ny * gridWidth + nx;
                    if (std::any_of(moves.begin(), moves.end(),
                                    [&](const std::pair<int, int> &m) { return m.second == dest; }))
                        continue;
                    moves.emplace_back(y * gridWidth + x, dest);
                    found = true;
                    break;
                }
                if (found)
                    break;
            }
            if (!found)
                return false;
        }
    for (const auto &m : moves)
        world.displace(m.first, m.second);
    return true;
}

struct Emitter {
    int x, y, radius;
    Material material;
};

struct Scene {
    World world;
    Circle circle{SCREEN_WIDTH * .5f, 100.f, 24, 120.f, 0.f};
    std::vector<Emitter> emitters;
    int gravity = 2; // Off, half, normal.
    bool save(const std::string &path) const {
        const std::string temp = path + ".tmp";
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        out << "SandEngine 1 " << gridWidth << ' ' << gridHeight << '\n'
            << std::setprecision(9) << circle.x << ' ' << circle.y << ' ' << circle.radius << ' '
            << circle.velX << ' ' << circle.velY << ' ' << gravity << ' ' << emitters.size() << '\n';
        for (auto e : emitters)
            out << e.x << ' ' << e.y << ' ' << e.radius << ' ' << int(e.material) << '\n';
        world.save(out);
        out.close();
        if (!out)
            return false;
#ifdef _WIN32
        return MoveFileExA(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) !=
               0;
#else
        return std::rename(temp.c_str(), path.c_str()) == 0;
#endif
    }
    bool load(const std::string &path) {
        Scene candidate;
        auto &c = candidate.circle;
        std::ifstream in(path, std::ios::binary);
        std::string magic;
        int version, w, h, count;
        if (!(in >> magic >> version >> w >> h) || magic != "SandEngine" || version != 1 || w != gridWidth ||
            h != gridHeight ||
            !(in >> c.x >> c.y >> c.radius >> c.velX >> c.velY >> candidate.gravity >> count) ||
            c.radius != 24 || !std::isfinite(c.x) || !std::isfinite(c.y) || !std::isfinite(c.velX) ||
            !std::isfinite(c.velY) || c.x < c.radius || c.x > SCREEN_WIDTH - c.radius || c.y < c.radius ||
            c.y > SCREEN_HEIGHT - c.radius || std::abs(c.velX) > 10000 || std::abs(c.velY) > 10000 ||
            count < 0 || count > 256 || candidate.gravity < 0 || candidate.gravity > 2)
            return false;
        for (int i = 0; i < count; ++i) {
            Emitter e{};
            int m;
            if (!(in >> e.x >> e.y >> e.radius >> m) || e.x < 0 || e.x >= w || e.y < 0 || e.y >= h ||
                e.radius < 1 || e.radius > 24 || m < 1 || m > int(Material::Ash))
                return false;
            e.material = Material(m);
            candidate.emitters.push_back(e);
        }
        if (!candidate.world.load(in) || in.peek() != EOF)
            return false;
        *this = std::move(candidate);
        return true;
    }

    void paint(const Emitter &e) {
        for (int dy = -e.radius; dy <= e.radius; ++dy)
            for (int dx = -e.radius; dx <= e.radius; ++dx) {
                if (dx * dx + dy * dy <= e.radius * e.radius &&
                    !circleIntersectsCell(circle, e.x + dx, e.y + dy, cellSize))
                    world.paint(e.x + dx, e.y + dy, e.material);
            }
    }
    void step() {
        for (auto e : emitters)
            paint(e);
        const TerrainCollision terrain = [&](const Circle &body) {
            for (int y = (std::max)(0, int((body.y - body.radius) / cellSize));
                 y <= (std::min)(gridHeight - 1, int((body.y + body.radius) / cellSize)); ++y)
                for (int x = (std::max)(0, int((body.x - body.radius) / cellSize));
                     x <= (std::min)(gridWidth - 1, int((body.x + body.radius) / cellSize)); ++x) {
                    auto m = world.at(x, y);
                    if (m != Material::Empty &&
                        (properties(m).motion == Motion::Static || properties(m).motion == Motion::Powder) &&
                        circleIntersectsCell(body, x, y, cellSize))
                        return true;
                }
            return false;
        };
        Circle old = circle;
        updateCirclePhysics(circle, SCREEN_WIDTH, SCREEN_HEIGHT, 1.f / 60, terrain, gravity * .5f);
        if (circle.x != old.x || circle.y != old.y) {
            if (!displaceFluids(world, circle)) {
                circle = old;
                circle.velX = circle.velY = 0;
            }
            world.wake(int((old.x - old.radius) / cellSize) - 1, int((old.y - old.radius) / cellSize) - 1,
                       int((old.x + old.radius) / cellSize) + 1, int((old.y + old.radius) / cellSize) + 1);
        }
        world.step([&](int x, int y) { return circleIntersectsCell(circle, x, y, cellSize); },
                   gravity == 2   ? 1
                   : gravity == 1 ? 2
                                  : 0);
    }
};
