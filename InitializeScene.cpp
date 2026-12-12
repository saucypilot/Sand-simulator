#include <SDL.h>
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <random>
#include <vector>

const int SCREEN_WIDTH = 1600;
const int SCREEN_HEIGHT = 800;
const int cellSize = 3;

const int gridWidth = SCREEN_WIDTH / cellSize;
const int gridHeight = SCREEN_HEIGHT / cellSize;

enum class Material : std::uint8_t {
    Empty,
    Sand,
    Water,
    Stone
};

inline int index(int x, int y) {
    return y * gridWidth + x;
}

// Main entry point
int main(int argc, char* argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL Error: " << SDL_GetError() << std::endl;
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("Grid-Based Sand Simulation",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        SDL_WINDOW_SHOWN);

    if (!window) {
        std::cerr << "Window could not be created! SDL Error: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        std::cerr << "Renderer could not be created! SDL Error: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    std::vector<Material> grid(gridWidth * gridHeight, Material::Empty);
    // Fixed seed reproduces the same physics for the same inputs on each tick.
    constexpr std::uint32_t simulationSeed = 12345;
    std::mt19937 random(simulationSeed);
    bool scanLeftToRight = true;

    bool quit = false;
    bool mouseHeld = false;
    SDL_Event event;

    constexpr double dt = 1.0 / 60.0;
    double accumulator = 0.0;
    const double performanceFrequency = static_cast<double>(SDL_GetPerformanceFrequency());
    Uint64 previousCounter = SDL_GetPerformanceCounter();

    while (!quit) {
        const Uint64 currentCounter = SDL_GetPerformanceCounter();
        const double frameTime = static_cast<double>(currentCounter - previousCounter) / performanceFrequency;
        previousCounter = currentCounter;
        accumulator += (std::min)(frameTime, 0.25);

        // --- HANDLE EVENTS ---
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                quit = true;
            }
            if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
                mouseHeld = true;
            }
            if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT) {
                mouseHeld = false;
            }
        }

        if (quit) {
            break;
        }

        int mouseX, mouseY;
        SDL_GetMouseState(&mouseX, &mouseY);

        while (accumulator >= dt) {
            // --- SPAWN SAND WHERE MOUSE IS HELD ---
            if (mouseHeld) {
                int gx = mouseX / cellSize;
                int gy = mouseY / cellSize;
                // You can spawn a "cluster" for a thicker stream of sand:
                for (int oy = -1; oy <= 1; ++oy) {
                    for (int ox = -1; ox <= 1; ++ox) {
                        int sx = gx + ox;
                        int sy = gy + oy;
                        if (sx >= 0 && sx < gridWidth && sy >= 0 && sy < gridHeight) {
                            grid[index(sx, sy)] = Material::Sand;
                        }
                    }
                }
            }

            // --- SAND PHYSICS: Bottom-up update ---
            const int startX = scanLeftToRight ? 0 : gridWidth - 1;
            const int endX = scanLeftToRight ? gridWidth : -1;
            const int stepX = scanLeftToRight ? 1 : -1;
            for (int y = gridHeight - 2; y >= 0; --y) {
                for (int x = startX; x != endX; x += stepX) {
                    if (grid[index(x, y)] == Material::Sand) {
                        // Move down if possible
                        if (grid[index(x, y + 1)] == Material::Empty) {
                            grid[index(x, y + 1)] = Material::Sand;
                            grid[index(x, y)] = Material::Empty;
                        }
                        else {
                            // Use a generator bit for a reproducible, equal preference.
                            const int firstDirection = (random() & 1u) == 0 ? -1 : 1;
                            for (int attempt = 0; attempt < 2; ++attempt) {
                                const int direction = attempt == 0 ? firstDirection : -firstDirection;
                                const int nextX = x + direction;
                                if (nextX >= 0 && nextX < gridWidth &&
                                    grid[index(nextX, y + 1)] == Material::Empty) {
                                    grid[index(nextX, y + 1)] = Material::Sand;
                                    grid[index(x, y)] = Material::Empty;
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            scanLeftToRight = !scanLeftToRight;
            accumulator -= dt;
        }

        // --- RENDERING ---
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255); // Black background
        SDL_RenderClear(renderer);

        SDL_SetRenderDrawColor(renderer, 194, 178, 128, 255); // Sand color (light brown)
        for (int y = 0; y < gridHeight; ++y) {
            for (int x = 0; x < gridWidth; ++x) {
                if (grid[index(x, y)] == Material::Sand) {
                    SDL_Rect rect = { x * cellSize, y * cellSize, cellSize, cellSize };
                    SDL_RenderFillRect(renderer, &rect);
                }
            }
        }

        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
