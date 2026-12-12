#include "MaterialWorld.h"
#include <cassert>
#include <iostream>

using M = Material;
const auto open = [](int, int) { return false; };

int main() {
    MaterialWorld<1, 2> layers;
    layers.paint(0, 0, M::Water);
    layers.paint(0, 1, M::Oil);
    layers.step(open);
    assert(layers.at(0, 0) == M::Oil && layers.at(0, 1) == M::Water);

    MaterialWorld<1, 2> quench;
    quench.paint(0, 1, M::Lava);
    quench.paint(0, 0, M::Water);
    quench.step(open);
    assert(quench.at(0, 0) == M::Steam && quench.at(0, 1) == M::Stone);
    for (int i = 0; i < 2000; ++i)
        quench.step(open);
    assert(quench.at(0, 0) == M::Water);

    MaterialWorld<1, 3> cold;
    cold.paint(0, 0, M::Ice);
    cold.paint(0, 1, M::Water);
    cold.paint(0, 2, M::Ice);
    bool froze = false;
    for (int i = 0; i < 6000; ++i) {
        cold.step(open);
        froze |= cold.at(0, 1) == M::Ice;
    }
    assert(froze && cold.at(0, 1) == M::Water);

    MaterialWorld<1, 3> burn;
    burn.paint(0, 2, M::Fire);
    burn.paint(0, 1, M::Wood);
    bool lit = false, smoked = false;
    for (int i = 0; i < 300; ++i) {
        burn.step(open);
        lit |= burn.at(0, 1) == M::Fire;
        smoked |= burn.at(0, 0) == M::Smoke;
    }
    assert(lit && smoked && burn.at(0, 2) == M::Ash);

    MaterialWorld<36, 1> wire;
    for (int x = 28; x <= 34; ++x)
        wire.paint(x, 0, M::Metal);
    wire.paint(27, 0, M::Fire);
    wire.power(28, 0);
    for (int i = 0; i < 10; ++i)
        wire.step(open);
    assert(wire.energized(33, 0) && wire.temperature(32, 0) > 20);
    for (int i = 0; i < 100; ++i)
        wire.step(open);
    assert(!wire.energized(33, 0));

    MaterialWorld<1, 8> gas;
    gas.paint(0, 7, M::Smoke);
    gas.step(open);
    assert(gas.at(0, 6) == M::Smoke);
    std::cout << "Material checks passed\n";
}
