#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <istream>
#include <ostream>
#include <vector>

enum class Material : std::uint8_t {
    Empty,
    Sand,
    Stone,
    Water,
    Oil,
    Smoke,
    Fire,
    Wood,
    Ice,
    Steam,
    Lava,
    Metal,
    Ash
};

enum class Motion { Static, Powder, Liquid, Gas };
struct Substance {
    const char *name;
    Motion motion;
    int density;
    float initialHeat, conductivity, cooling;
    std::uint8_t r, g, b;
};
inline const Substance &properties(Material m) {
    using M = Motion;
    static const Substance table[] = {{"Empty", M::Static, 0, 20, 0, 0, 0, 0, 0},
                                      {"Sand", M::Powder, 6, 20, .035f, .006f, 194, 178, 128},
                                      {"Stone", M::Static, 9, 20, .05f, .003f, 115, 117, 121},
                                      {"Water", M::Liquid, 4, 20, .07f, .004f, 52, 132, 238},
                                      {"Oil", M::Liquid, 3, 20, .04f, .005f, 161, 137, 53},
                                      {"Smoke", M::Gas, 1, 80, .03f, .018f, 136, 132, 144},
                                      {"Fire", M::Static, 1, 650, .16f, .01f, 255, 130, 35},
                                      {"Wood", M::Static, 5, 20, .04f, .004f, 151, 92, 52},
                                      {"Ice", M::Static, 4, -30, .08f, .001f, 168, 232, 255},
                                      {"Steam", M::Gas, 2, 135, .05f, .009f, 222, 234, 242},
                                      {"Lava", M::Liquid, 7, 1000, .09f, .002f, 244, 66, 22},
                                      {"Metal", M::Static, 10, 20, .22f, .002f, 167, 180, 197},
                                      {"Ash", M::Powder, 3, 20, .03f, .008f, 88, 83, 82}};
    return table[static_cast<unsigned>(m)];
}

template <int W, int H> class MaterialWorld {
    static constexpr int side = 32;
    static constexpr int columns = (W + side - 1) / side;
    using Flags = std::array<bool, columns *((H + side - 1) / side)>;
    Flags active{}, next{};
    std::vector<Material> cells;
    std::vector<float> heat;
    // Signed cell velocities per tick, used for lateral flow persistence.
    std::vector<std::int8_t> vx, vy;
    std::vector<std::uint8_t> age, charge;
    std::vector<std::uint64_t> processed;
    std::uint64_t tick = 0;
    std::mt19937 rng{12345};
    static bool inside(int x, int y) { return x >= 0 && x < W && y >= 0 && y < H; }
    void changed(int x, int y) {
        mark(active, x - 1, y - 1, x + 1, y + 1);
        mark(next, x - 1, y - 1, x + 1, y + 1);
    }
    static void mark(Flags &flags, int left, int top, int right, int bottom) {
        for (int row = (std::max)(0, top) / side; row <= (std::min)(H - 1, bottom) / side; ++row) {
            for (int col = (std::max)(0, left) / side; col <= (std::min)(W - 1, right) / side; ++col) {
                flags[row * columns + col] = true;
            }
        }
    }
    void set(int i, Material m, float t) {
        cells[i] = m;
        heat[i] = t;
        age[i] = 0;
        charge[i] = 0;
        vx[i] = vy[i] = 0;
        changed(i % W, i / W);
    }
    void exchange(int a, int b) {
        std::swap(cells[a], cells[b]);
        std::swap(heat[a], heat[b]);
        std::swap(vx[a], vx[b]);
        std::swap(vy[a], vy[b]);
        std::swap(age[a], age[b]);
        std::swap(charge[a], charge[b]);
        changed(a % W, a / W);
        changed(b % W, b / W);
    }

  public:
    MaterialWorld()
        : cells(W * H), heat(W * H, 20), vx(W * H), vy(W * H), age(W * H), charge(W * H), processed(W * H) {}
    int activeChunks() const { return static_cast<int>(std::count(active.begin(),active.end(),true)); }
    int chunkCount() const { return static_cast<int>(active.size()); }
    std::uint64_t ticks() const { return tick; }

    // The enclosing scene header identifies the binary layout and grid dimensions.
    bool save(std::ostream& out) const {
        out << tick << ' ' << rng << '\n';
        for(bool flag:active) out.put(flag ? 1 : 0);
        auto write=[&](const auto& v){out.write(reinterpret_cast<const char*>(v.data()),v.size()*sizeof(v[0]));};
        write(cells); write(heat); write(vx); write(vy); write(age); write(charge);
        return bool(out);
    }
    bool load(std::istream& in) {
        if (!(in >> tick >> rng) || in.get()!='\n' || tick==UINT64_MAX) return false;
        for(auto& flag:active) {int value=in.get(); if(value!=0 && value!=1)return false; flag=value!=0;}
        auto read=[&](auto& v){in.read(reinterpret_cast<char*>(v.data()),v.size()*sizeof(v[0]));};
        read(cells); read(heat); read(vx); read(vy); read(age); read(charge);
        if(!in) return false;
        for(size_t i=0;i<cells.size();++i)
            if(cells[i]>Material::Ash || !std::isfinite(heat[i]) || std::abs(heat[i])>10000 ||
               std::abs(vx[i])>1 || std::abs(vy[i])>1) return false;
        std::fill(processed.begin(),processed.end(),0);
        return true;
    }
    Material at(int x, int y) const { return cells[y * W + x]; }
    float temperature(int x, int y) const { return heat[y * W + x]; }
    bool energized(int x, int y) const { return charge[y * W + x] != 0; }
    void power(int x, int y) {
        if (inside(x, y) && at(x, y) == Material::Metal) {
            charge[y * W + x] = 64;
            changed(x, y);
        }
    }
    void paint(int x, int y, Material m) {
        if (inside(x, y) && at(x, y) == Material::Empty)
            set(y * W + x, m, properties(m).initialHeat);
    }
    void wake(int l, int t, int r, int b) { mark(active, l, t, r, b); }
    void displace(int a, int b) { exchange(a, b); }

    template <class Blocked> void step(Blocked blocked, int fallPeriod = 1) {
        using M = Material;
        ++tick;
        next.fill(false);
        const bool forward = (tick % 2) == 1;
        for (int y = H - 1; y >= 0; --y)
            for (int n = 0; n < columns; ++n) {
                const int c = forward ? n : columns - 1 - n;
                if (!active[(y / side) * columns + c])
                    continue;
                const int left = c * side, right = (std::min)(W, left + side);
                for (int offset = 0; offset < right - left; ++offset) {
                    const int x = forward ? left + offset : right - 1 - offset;
                    const int i = y * W + x;
                    M m = cells[i];
                    if (m == M::Empty || processed[i] == tick)
                        continue;
                    processed[i] = tick;
                    const auto &p = properties(m);
                    // Exchange heat once per edge (right and down). Transfers are equal and opposite.
                    for (int axis = 0; axis < 2; ++axis) {
                        int nx = x + (axis == 0), ny = y + (axis == 1);
                        if (!inside(nx, ny))
                            continue;
                        int j = ny * W + nx;
                        if (cells[j] == M::Empty)
                            continue;
                        if ((m == M::Lava && cells[j] == M::Water) ||
                            (m == M::Water && cells[j] == M::Lava)) {
                            int lava = m == M::Lava ? i : j, water = lava == i ? j : i;
                            set(lava, M::Stone, 180);
                            set(water, M::Steam, 150);
                            break;
                        }
                        float transfer =
                            (heat[i] - heat[j]) * (p.conductivity + properties(cells[j]).conductivity) * .5f;
                        if (std::abs(transfer) > .005f) {
                            heat[i] -= transfer;
                            heat[j] += transfer;
                            changed(nx, ny);
                        }
                        if (m == M::Metal && cells[j] == M::Metal) {
                            int high = charge[i] > charge[j] ? i : j, low = high == i ? j : i;
                            if (charge[high] > charge[low] + 2) {
                                charge[low] = charge[high] - 2;
                                changed(low % W, low / W);
                            }
                        }
                    }
                    if (cells[i] != m)
                        continue;
                    if (charge[i]) {
                        --charge[i];
                        changed(x, y);
                    }
                    float &t = heat[i];
                    if (std::abs(t - 20) > .05f) {
                        t += (20 - t) * p.cooling;
                        changed(x, y);
                    } else
                        t = 20;
                    if (m == M::Fire) {
                        t = 650;
                        changed(x, y);
                        // Emit smoke into free space; leave ash when the fuel is spent.
                        if (++age[i] % 12 == 0 && y > 0 && cells[i - W] == M::Empty && !blocked(x, y - 1))
                            set(i - W, M::Smoke, 100);
                        if (age[i] >= 90)
                            set(i, M::Ash, 160);
                        continue;
                    }
                    if ((m == M::Wood && t >= 230) || (m == M::Oil && t >= 180)) {
                        set(i, M::Fire, 650);
                        continue;
                    }
                    if (m == M::Ice && t >= 1) {
                        set(i, M::Water, 1);
                        continue;
                    }
                    if (m == M::Water && t <= -1) {
                        set(i, M::Ice, -1);
                        continue;
                    }
                    if (m == M::Water && t >= 100) {
                        set(i, M::Steam, t);
                        continue;
                    }
                    if (m == M::Steam && t <= 90) {
                        set(i, M::Water, t);
                        continue;
                    }
                    if (m == M::Lava && t < 500) {
                        set(i, M::Stone, t);
                        continue;
                    }
                    if (m == M::Smoke) {
                        changed(x, y);
                        if (++age[i] >= 160) {
                            set(i, M::Empty, 20);
                            continue;
                        }
                    }
                    if (p.motion == Motion::Static)
                        continue;
                    if (m == M::Lava && tick % 5 != 0)
                        continue;
                    const int dy = p.motion == Motion::Gas ? -1 : 1;
                    int dir = p.motion == Motion::Powder ? 0 : vx[i];
                    if (!dir || rng() % 8 == 0)
                        dir = (rng() & 1u) ? 1 : -1;
                    auto move = [&](int dx, int vertical) {
                        int nx = x + dx, ny = y + vertical;
                        if (!inside(nx, ny) || blocked(nx, ny))
                            return false;
                        int j = ny * W + nx;
                        if (cells[j] != M::Empty) {
                            const auto &q = properties(cells[j]);
                            if (!vertical || q.motion == Motion::Static || q.motion == Motion::Powder ||
                                (vertical > 0 ? p.density <= q.density : p.density >= q.density))
                                return false;
                        }
                        exchange(i, j);
                        vx[j] = static_cast<std::int8_t>(dx);
                        vy[j] = static_cast<std::int8_t>(vertical);
                        if (cells[i] != M::Empty) {
                            vx[i] = -vx[j];
                            vy[i] = -vy[j];
                        }
                        processed[j] = tick;
                        return true;
                    };
                    if (dy>0 && (fallPeriod==0 || tick%fallPeriod!=0)) {
                        if(fallPeriod>1) mark(next,x,y,x,y);
                        if(p.motion==Motion::Liquid) { if (!move(dir,0)) move(-dir,0); }
                        continue;
                    }
                    if (move(0, dy) || move(dir, dy) || move(-dir, dy))
                        continue;
                    if (p.motion != Motion::Powder && (move(dir, 0) || move(-dir, 0)))
                        continue;
                    vx[i] = vy[i] = 0;
                }
            }
        active = next;
    }
};
