# Circle and Sand Physics Simulation (SDL2)

This project is a graphical simulation built using **SDL2**, modeling a dynamic interaction of two elements:
- **Sand particles** that follow simple granular physics
- **Bouncing circles** affected by gravity and wall/floor collisions

It demonstrates physics concepts such as gravity, velocity damping, and collision response in a real-time interactive environment.

## Features

- Real-time simulation of falling sand particles using a grid-based approach
- A starting circle with gravity, bounce, friction, and collisions with sand and screen boundaries
- Custom circle drawing using midpoint circle algorithm
- Interactive: click and hold to spawn sand
- Built on top of SDL2 for 2D graphics rendering

## File Overview

| File | Purpose |
|------|---------|
| `InitializeScene.cpp` | Main entry point. Initializes SDL, handles the event loop, mouse input, and sand simulation logic. |
| `CirclePhysics.h / CirclePhysics.cpp` | Defines the `Circle` struct and handles physics updates (gravity, bounce, friction). |
| `CreateCircle.h / CreateCircle.cpp` | Implements the custom circle drawing routine using SDL_Renderer. |

## How It Works

- **Sand Simulation**: A contiguous grid stores byte-sized `Material` values. Sand moves bottom-up with seeded random diagonal preference and alternating horizontal traversal. Spawning and movement respect the circle's solid area.
- **Circle Physics**: A blue circle starts near the top of the scene. It collides with sand cells and screen boundaries, using small movement steps to avoid tunneling. Low-speed contacts settle, and support is checked each tick so the circle falls when sand moves away. Velocities use pixels per second.
- **Timing**: Spawning and physics run at a fixed 60 Hz, independently of rendering. Elapsed frame time is capped at 0.25 seconds.
- **Rendering**: SDL is used to draw sand particles as filled rectangles and circles as outlines using calculated points.

The current contact model treats sand as solid terrain for the circle. Sinking, pushing grains, water displacement, rotation, and collisions between multiple bodies are future extensions. Water and stone enum values are reserved; only sand can currently be painted.

## Dependencies

- **SDL2** development libraries
    - On Ubuntu: `sudo apt install libsdl2-dev`
    - On macOS: `brew install sdl2`
    - On Windows: Install via vcpkg or manually link SDL2

## Building

Compile using a C++ compiler with SDL2 linked. Example using `g++`:

```bash
g++ InitializeScene.cpp CirclePhysics.cpp CreateCircle.cpp -o sim -lSDL2
```

Then run with:
```
./sim
```

## Physics checks

The standalone checks cover floor settling, bouncing, sand support, loss of support, wall contact, and tunneling through thin terrain. From a Visual Studio developer command prompt, run:

```bat
cl /EHsc /std:c++14 /I. tests\CirclePhysicsTests.cpp CirclePhysics.cpp /Fe:CirclePhysicsTests.exe
CirclePhysicsTests.exe
```

Or with `g++`:

```bash
g++ -std=c++14 -I. tests/CirclePhysicsTests.cpp CirclePhysics.cpp -o circle-tests
./circle-tests
```
![ezgif com-video-to-gif-converter](https://github.com/user-attachments/assets/ce006b26-90b1-430d-991c-ea1b03ab97e4)
