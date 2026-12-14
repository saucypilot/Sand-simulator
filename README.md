# SandEngine — Falling Sand Simulation Editor

SandEngine is an interactive, real-time 2D falling-sand sandbox built in **C++14, SDL2, and Dear ImGui**. It models granular materials, liquids, gases, heat transfer, combustion, and electrical conduction using a grid-based particle simulation coupled to a moving rigid circle.

The project has evolved from a basic sand simulation into a desktop simulation editor with material painting, emitters, camera controls, scene persistence, and real-time diagnostics.

## Demo

![SandEngine simulation demo](https://github.com/user-attachments/assets/ce006b26-90b1-430d-991c-ea1b03ab97e4)

## Features

- **12 interactive materials:** sand, stone, water, oil, smoke, fire, wood, ice, steam, lava, metal, and ash.
- **Material physics:** gravity, density-based displacement, lateral liquid flow, and rising gases.
- **Thermal reactions:** heat conduction, cooling, melting, freezing, boiling, condensation, ignition, and lava-water reactions.
- **Electrical conduction:** apply a pulse to metal and watch charge propagate through connected cells before decaying.
- **Rigid-body interaction:** a bouncing circle collides with solid terrain and grains, displaces liquids and gases when outlets are available, and reacts to changes in its support.
- **Simulation editor:** material palette, adjustable circular brush (1–24 cells), up to 256 continuous material emitters, pause/play, single-tick stepping, reset, and adjustable gravity and simulation speed (0.25–4×).
- **Camera and diagnostics:** pointer-centered zoom (1–8×), panning, fit-to-world, FPS, CPU tick time, occupied cells, active chunks, emitter count, tick count, and a material/temperature inspector.
- **Scene persistence:** nine local save slots that preserve the world state, random generator, tick, active chunks, emitters, gravity, and circle state.

## Controls

| Input | Action |
| --- | --- |
| Left mouse / drag | Paint selected material |
| Left click with Place emitters enabled | Place a continuous material source |
| Right mouse on metal | Apply an electrical pulse |
| Mouse wheel | Zoom around the pointer |
| Middle mouse drag | Pan the world |
| Space | Play / pause |
| N | Pause and advance exactly one simulation tick |
| View → Fit world | Restore full-world view |

| Key | Material | Key | Material |
| --- | --- | --- | --- |
| 1 | Sand | 7 | Wood |
| 2 | Stone | 8 | Ice |
| 3 | Water | 9 | Steam |
| 4 | Oil | 0 | Lava |
| 5 | Smoke | - | Metal |
| 6 | Fire | = | Ash |

Painting works even while paused. Use the diagnostics panel to set gravity to Off, Half, or Normal. The File menu selects a save slot; Save and Load use `SandEngine-1.sand` through `SandEngine-9.sand` in the working directory. Loading and resetting pause the simulation; reset requires confirmation.

## Material interactions

| Interaction | Behavior |
| --- | --- |
| Sand, water, oil | Sand can sink through both liquids; water settles beneath oil. |
| Lava + water | Direct contact produces stone and steam. Lava also turns to stone as it cools and flows once every five ticks. |
| Smoke and steam | Rise and spread sideways. |
| Ice / water / steam | Ice melts at 1°C, water freezes at -1°C and boils at 100°C, and steam condenses at 90°C. |
| Fire, wood, oil | Wood ignites at 230°C and oil at 180°C. Fire heats neighbors, produces smoke, and leaves ash. |
| Metal | Conducts heat quickly and propagates electrical charge. |

Heat gradually dissipates toward an ambient temperature of 20°C. These thresholds and rates are gameplay approximations, not a scientific fluid or thermodynamics solver.

## Engine architecture

| Component | Responsibility |
| --- | --- |
| [MaterialWorld.h](MaterialWorld.h) | Material properties, particle state, movement, thermal reactions, charge propagation, chunk scheduling, and world serialization. |
| [CirclePhysics.h](CirclePhysics.h) / [CirclePhysics.cpp](CirclePhysics.cpp) | Circle collision detection, gravity, restitution, support checks, and collision substeps. |
| [EditorScene.h](EditorScene.h) | World and rigid-body coordination, emitters, brush painting, fluid displacement, gravity, and scene save/load. |
| [InitializeScene.cpp](InitializeScene.cpp) | SDL2 window, ImGui interface, input handling, camera, fixed-step accumulator, diagnostics, and rendering. |
| [tests/](tests/) | Standalone material and circle physics regression checks. |

### Simulation and performance

- **Fixed timestep:** physics advances in 1/60-second ticks at normal speed, independently of the render frame rate.
- **Data-oriented storage:** a 533 × 266 cell grid (141,778 cells) stores material IDs, temperature, velocity, age, charge, and processing state in separate contiguous arrays.
- **Active chunks:** 32 × 32 cell regions can sleep when inactive; interactions wake affected and neighboring chunks, avoiding unnecessary updates in settled regions.
- **Reduced directional bias:** alternating horizontal traversal and seeded randomness help avoid systematic movement bias.
- **Collision handling:** small movement substeps help prevent the circle from tunneling through thin terrain; support checks let it fall when supporting material is removed.
- **Rendering:** a CPU-generated pixel buffer is uploaded to an SDL streaming texture. The Debug menu switches between accelerated and software rendering. Both modes run the same CPU physics; accelerated rendering is not GPU-based physics simulation.

## Build and run

### Dependencies

- C++14-compatible compiler
- SDL2 development libraries
- Dear ImGui v1.91.9b (vendored in `third_party/imgui`, including SDL2 backends and its MIT license)

Clone the repository:

```bash
git clone https://github.com/saucypilot/Sand-simulator.git
cd Sand-simulator
```

### Windows (Visual Studio)

1. Install Visual Studio with the Desktop development with C++ workload and SDL2 development libraries for x64.
2. Open `Particle simulation.sln` and select **Debug | x64**.
3. Update the SDL2 include/library paths in the project properties to match your installation (the current project references a local SDL2 2.30.10 installation).
4. Build and run. The project copies the bundled `SDL2.dll` to the x64 output directory after building; use a matching runtime if your SDL2 installation differs.

### Linux / macOS

Install SDL2:

```bash
# Ubuntu / Debian
sudo apt install g++ libsdl2-dev

# macOS (with command line developer tools and Homebrew)
brew install sdl2
```

Build on systems with `sdl2-config`:

```bash
g++ -std=c++14 $(sdl2-config --cflags) -Ithird_party/imgui InitializeScene.cpp CirclePhysics.cpp \
  third_party/imgui/*.cpp third_party/imgui/backends/*.cpp -o sim $(sdl2-config --libs)
./sim
```

## Physics regression checks

Circle checks cover settling, bouncing, sand support, loss of support, wall contact, and tunneling. Material checks cover density layering, lava-water reactions, condensation, freezing and melting, combustion, electrical and thermal conduction across chunk boundaries, and rising smoke.

From the repository root on Linux/macOS:

```bash
g++ -std=c++14 -I. tests/CirclePhysicsTests.cpp CirclePhysics.cpp -o circle-tests
./circle-tests

g++ -std=c++14 -I. tests/MaterialWorldTests.cpp -o material-tests
./material-tests
```

From a Visual Studio developer command prompt:

```bat
cl /EHsc /std:c++14 /I. tests\CirclePhysicsTests.cpp CirclePhysics.cpp /Fe:CirclePhysicsTests.exe
CirclePhysicsTests.exe

cl /EHsc /std:c++14 /I. tests\MaterialWorldTests.cpp /Fe:MaterialWorldTests.exe
MaterialWorldTests.exe
```
