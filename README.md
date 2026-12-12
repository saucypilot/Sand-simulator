# SandEngine simulation editor

A fixed-step SDL2 sandbox with falling grains, flowing liquids, rising gases, heat transfer, and a moving rigid circle.

Select a material in the palette or use its keyboard shortcut. Drag on the canvas to paint. Use the radius slider to change the circular brush. Enable **Place emitters**, then click the canvas to place a source that emits the selected material and radius each tick.

**Space** toggles playback. **N** pauses and advances exactly one tick. Painting also works while paused. The diagnostics panel shows frame rate, CPU time for the last physics tick, occupied cells, awake chunks, and the material and temperature under the cursor. Adjust simulation speed and gravity in the same panel.

Scroll over the canvas to zoom around the pointer and drag with the middle mouse button to pan. Use **View > Fit world** to restore the full view. **Debug** switches between SDL accelerated and software rendering. Both renderers use the same CPU simulation.

Use **File** to select one of nine scene slots. **Save** and **Load** use SandEngine-1.sand through SandEngine-9.sand in the working directory. A snapshot includes particles and their physical state, random generator, tick, sleeping chunks, emitters, gravity, and the circle. Loading pauses playback. Reset clears the scene after confirmation.

| Key | Material | Key | Material |
| --- | --- | --- | --- |
| 1 | Sand | 7 | Wood |
| 2 | Stone | 8 | Ice |
| 3 | Water | 9 | Steam |
| 4 | Oil | 0 | Lava |
| 5 | Smoke | - | Metal |
| 6 | Fire | = | Ash |

Try drawing a stone basin and pouring oil and water into it. Water sinks beneath oil. Sand can sink through both. Lava flows once every five ticks and turns to stone as it cools. Direct lava-water contact produces stone and steam. Smoke and steam rise and spread sideways.

Heat moves between occupied cells and gradually dissipates toward 20 °C. Ice melts at 1 °C, water freezes at -1 °C and boils at 100 °C, and steam condenses at 90 °C. Wood ignites at 230 °C and oil at 180 °C. Fire heats its neighbors, releases smoke into available space above it, and leaves ash. These thresholds and rates are gameplay approximations.

Hold the right mouse button on metal to apply an electrical pulse. Connected metal cells carry the pulse and light up yellow until their charge decays. Metal also conducts heat quickly.

The circle collides with grains and solids. It displaces liquid and gas into nearby free cells when an outlet is available. The simulation runs at 60 ticks per second using seeded randomness and 32 x 32 active chunks. Material IDs, temperature, velocity, charge, and age occupy separate arrays.

## Dependencies

- **SDL2** development libraries
    - On Ubuntu: `sudo apt install libsdl2-dev`
    - On macOS: `brew install sdl2`
    - On Windows: Install via vcpkg or manually link SDL2

## Building

Dear ImGui v1.91.9b and its SDL2 backends are included in third_party/imgui with their MIT license. On Windows, build the Visual Studio project using Debug x64 and place SDL2.dll beside the executable. On systems with sdl2-config, build with:

```bash
g++ -std=c++14 $(sdl2-config --cflags) -Ithird_party/imgui InitializeScene.cpp CirclePhysics.cpp \
  third_party/imgui/*.cpp third_party/imgui/backends/*.cpp -o sim $(sdl2-config --libs)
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

Build the material interaction checks with the same compiler flags using tests/MaterialWorldTests.cpp as the only source file.
