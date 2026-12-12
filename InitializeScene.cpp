#include <SDL.h>
#include <iostream>
#include "EditorScene.h"
#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_sdlrenderer2.h"

struct Display {
    SDL_Window *window;
    SDL_Renderer *renderer = nullptr;
    SDL_Texture *texture = nullptr;
    bool accelerated = false;

    bool open(bool gpu) {
        renderer = SDL_CreateRenderer(
            window, -1, gpu ? SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC : SDL_RENDERER_SOFTWARE);
        if (!renderer)
            return false;
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
                                    gridWidth, gridHeight);
        if (!texture) {
            SDL_DestroyRenderer(renderer);
            renderer = nullptr;
            return false;
        }
        accelerated = gpu;
        ImGui_ImplSDL2_InitForSDLRenderer(window, renderer);
        ImGui_ImplSDLRenderer2_Init(renderer);
        return true;
    }
    void close() {
        ImGui_ImplSDLRenderer2_Shutdown();
        ImGui_ImplSDL2_Shutdown();
        SDL_DestroyTexture(texture);
        SDL_DestroyRenderer(renderer);
        texture = nullptr;
        renderer = nullptr;
    }
};

int main(int, char **) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
        return 1;
    SDL_Window *window = SDL_CreateWindow("SandEngine", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1240,
                                          760, SDL_WINDOW_RESIZABLE);
    if (!window) {
        SDL_Quit();
        return 1;
    }
    SDL_SetWindowMinimumSize(window, 900, 620);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;
    ImGui::StyleColorsDark();
    auto &style = ImGui::GetStyle();
    style.FrameRounding = 4;
    style.ChildRounding = 6;
    style.WindowPadding = {14, 12};
    style.FramePadding = {8, 5};
    style.ItemSpacing = {7, 6};
    style.Colors[ImGuiCol_Header] = {.12f, .34f, .33f, 1};
    style.Colors[ImGuiCol_CheckMark] = {.4f, .88f, .74f, 1};
    Display display{window};
    if (!display.open(true) && !display.open(false)) {
        SDL_Log("Renderer: %s", SDL_GetError());
        ImGui::DestroyContext();
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    Scene scene;
    Material brush = Material::Sand;
    int radius = 2, slot = 1;
    bool paused = false, emit = false, diagnostics = true, markers = true, running = true;
    float speed = 1, zoom = 1, cameraX = .5f, cameraY = .5f;
    double accumulator = 0, lastTickMs = 0;
    const double frequency = static_cast<double>(SDL_GetPerformanceFrequency());
    Uint64 previous = SDL_GetPerformanceCounter();
    std::string status;
    auto file = [&] { return "SandEngine-" + std::to_string(slot) + ".sand"; };
    auto save = [&] { status = scene.save(file()) ? "Saved " + file() : "Save failed: " + file(); };
    auto load = [&] {
        if (scene.load(file())) {
            status = "Loaded " + file();
            paused = true;
            accumulator = 0;
        } else
            status = "Cannot load " + file();
    };
    auto reset = [&] {
        scene = Scene{};
        paused = true;
        accumulator = 0;
        status = "Scene reset";
    };
    std::vector<Uint32> pixels(gridWidth * gridHeight);
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT)
                running = false;
        }
        if (!running)
            break;
        auto now = SDL_GetPerformanceCounter();
        double elapsed = (std::min)(.25, (now - previous) / frequency);
        previous = now;
        ImGui_ImplSDLRenderer2_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();
        bool step = false, switchRenderer = false;
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("SandEngine", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoMove);
        if (ImGui::BeginMenuBar()) {
            ImGui::TextColored({.45f, .92f, .77f, 1}, "SandEngine");
            ImGui::Separator();
            if (ImGui::BeginMenu("File")) {
                ImGui::SliderInt("Scene slot", &slot, 1, 9);
                if (ImGui::MenuItem("Save scene"))
                    save();
                if (ImGui::MenuItem("Load scene"))
                    load();
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Simulation")) {
                if (ImGui::MenuItem(paused ? "Play" : "Pause", "Space"))
                    paused = !paused;
                if (ImGui::MenuItem("Single step", "N"))
                    step = true;
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("View")) {
                ImGui::MenuItem("Diagnostics", nullptr, &diagnostics);
                ImGui::MenuItem("Emitter markers", nullptr, &markers);
                if (ImGui::MenuItem("Fit world")) {
                    zoom = 1;
                    cameraX = cameraY = .5f;
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Debug")) {
                if (ImGui::MenuItem(display.accelerated ? "Use software renderer"
                                                        : "Use accelerated renderer"))
                    switchRenderer = true;
                ImGui::EndMenu();
            }
            ImGui::EndMenuBar();
        }
        if (!io.WantTextInput && !ImGui::IsAnyItemActive()) {
            if (ImGui::IsKeyPressed(ImGuiKey_Space, false))
                paused = !paused;
            if (ImGui::IsKeyPressed(ImGuiKey_N, false))
                step = true;
            for (int i = 1; i <= 9; ++i)
                if (ImGui::IsKeyPressed(ImGuiKey(ImGuiKey_0 + i)))
                    brush = Material(i);
            if (ImGui::IsKeyPressed(ImGuiKey_0))
                brush = Material::Lava;
            if (ImGui::IsKeyPressed(ImGuiKey_Minus))
                brush = Material::Metal;
            if (ImGui::IsKeyPressed(ImGuiKey_Equal))
                brush = Material::Ash;
        }
        if (ImGui::Button(paused ? "Play" : "Pause"))
            paused = !paused;
        ImGui::SameLine();
        if (ImGui::Button("Step"))
            step = true;
        ImGui::SameLine();
        if (ImGui::Button("Reset"))
            ImGui::OpenPopup("Reset scene?");
        if (ImGui::BeginPopupModal("Reset scene?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextUnformatted("Clear the world and all emitters?");
            if (ImGui::Button("Clear scene")) {
                reset();
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel"))
                ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Save"))
            save();
        ImGui::SameLine();
        if (ImGui::Button("Load"))
            load();
        ImGui::SameLine();
        ImGui::TextDisabled("%s  |  %s", paused ? "Paused" : "Running", file().c_str());
        ImGui::Separator();
        ImGui::BeginChild("Palette", {168, -26}, ImGuiChildFlags_Borders);
        ImGui::SeparatorText("Materials");
        for (int i = 1; i <= int(Material::Ash); ++i) {
            auto m = Material(i);
            const auto &p = properties(m);
            ImGui::PushID(i);
            if (ImGui::ColorButton("##swatch", {p.r / 255.f, p.g / 255.f, p.b / 255.f, 1},
                                   ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoDragDrop, {13, 13}))
                brush = m;
            ImGui::SameLine();
            if (ImGui::Selectable(p.name, m == brush))
                brush = m;
            ImGui::PopID();
        }
        ImGui::SeparatorText("Brush");
        ImGui::SetNextItemWidth(-1);
        ImGui::SliderInt("##radius", &radius, 1, 24, "Radius %d");
        ImGui::Checkbox("Place emitters", &emit);
        if (ImGui::Button("Clear emitters"))
            scene.emitters.clear();
        ImGui::EndChild();
        ImGui::SameLine();

        float width = ImGui::GetContentRegionAvail().x - (diagnostics ? 218.f : 0.f);
        ImGui::BeginChild("World", {width, -26}, ImGuiChildFlags_Borders);
        ImGui::SeparatorText("Simulation world");
        ImVec2 origin = ImGui::GetCursorScreenPos(), avail = ImGui::GetContentRegionAvail();
        float fit = (std::min)(avail.x / SCREEN_WIDTH, avail.y / SCREEN_HEIGHT);
        ImVec2 size{SCREEN_WIDTH * fit, SCREEN_HEIGHT * fit};
        origin.x += (avail.x - size.x) / 2;
        origin.y += (avail.y - size.y) / 2;
        ImGui::SetCursorScreenPos(origin);
        ImGui::InvisibleButton("Canvas", size,
                               ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
        bool hover = ImGui::IsItemHovered();
        float u = (io.MousePos.x - origin.x) / size.x, v = (io.MousePos.y - origin.y) / size.y;
        if (hover && io.MouseWheel) {
            float before = zoom;
            zoom = (std::max)(1.f, (std::min)(8.f, zoom * std::pow(1.25f, io.MouseWheel)));
            cameraX += (u - .5f) * (1 / before - 1 / zoom);
            cameraY += (v - .5f) * (1 / before - 1 / zoom);
        }
        if (hover && ImGui::IsMouseDown(ImGuiMouseButton_Middle)) {
            cameraX -= io.MouseDelta.x / (size.x * zoom);
            cameraY -= io.MouseDelta.y / (size.y * zoom);
        }
        float half = .5f / zoom;
        cameraX = (std::max)(half, (std::min)(1 - half, cameraX));
        cameraY = (std::max)(half, (std::min)(1 - half, cameraY));
        float left = cameraX - half, top = cameraY - half;
        int gx = int((left + u / zoom) * SCREEN_WIDTH / cellSize),
            gy = int((top + v / zoom) * SCREEN_HEIGHT / cellSize);
        bool inspect = hover && gx >= 0 && gy >= 0 && gx < gridWidth && gy < gridHeight;
        Emitter stamp{gx, gy, radius, brush};
        bool painting =
            inspect && ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left) && !emit;
        if (inspect && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            if (emit && scene.emitters.size() < 256)
                scene.emitters.push_back(stamp);
            else if (!emit)
                scene.paint(stamp);
        }
        if (paused && painting)
            scene.paint(stamp);
        if (inspect && ImGui::IsMouseDown(ImGuiMouseButton_Right))
            scene.world.power(gx, gy);
        if (step) {
            paused = true;
            accumulator = 1. / 60;
        } else if (paused)
            accumulator = 0;
        else
            accumulator += elapsed * speed;
        while (accumulator >= 1. / 60) {
            auto start = SDL_GetPerformanceCounter();
            if (painting)
                scene.paint(stamp);
            scene.step();
            lastTickMs = (SDL_GetPerformanceCounter() - start) * 1000. / frequency;
            accumulator -= 1. / 60;
        }
        int occupied = 0;
        for (int y = 0; y < gridHeight; ++y)
            for (int x = 0; x < gridWidth; ++x) {
                auto m = scene.world.at(x, y);
                auto &p = properties(m);
                occupied += m != Material::Empty;
                pixels[y * gridWidth + x] =
                    m == Material::Empty ? 0xff10171c
                    : scene.world.energized(x, y)
                        ? 0xffffee4e
                        : 0xff000000u | (Uint32(p.r) << 16) | (Uint32(p.g) << 8) | p.b;
            }
        SDL_UpdateTexture(display.texture, nullptr, pixels.data(), gridWidth * sizeof(Uint32));
        auto *draw = ImGui::GetWindowDrawList();
        ImVec2 end{origin.x + size.x, origin.y + size.y};
        draw->PushClipRect(origin, end, true);
        // Stretch only the actual cell area; the last screen pixels are outside the grid.
        float gridU = float(SCREEN_WIDTH) / (gridWidth * cellSize),
              gridV = float(SCREEN_HEIGHT) / (gridHeight * cellSize);
        draw->AddRectFilled(origin, end, IM_COL32(16, 23, 28, 255));
        ImVec2 imgEnd{origin.x + (1 / gridU - left) * zoom * size.x,
                      origin.y + (1 / gridV - top) * zoom * size.y};
        draw->AddImage((ImTextureID)(intptr_t)display.texture, origin, imgEnd, {left * gridU, top * gridV},
                       {1, 1});
        auto screen = [&](float x, float y) {
            return ImVec2(origin.x + (x / SCREEN_WIDTH - left) * zoom * size.x,
                          origin.y + (y / SCREEN_HEIGHT - top) * zoom * size.y);
        };
        draw->AddCircle(screen(scene.circle.x, scene.circle.y), scene.circle.radius * fit * zoom,
                        IM_COL32(110, 190, 240, 255), 40, 2);
        if (markers)
            for (auto e : scene.emitters)
                draw->AddCircle(screen((e.x + .5f) * cellSize, (e.y + .5f) * cellSize), 4,
                                IM_COL32(255, 218, 125, 255), 12, 2);
        if (inspect)
            draw->AddCircle(io.MousePos, (radius + .5f) * cellSize * fit * zoom, IM_COL32(240, 250, 245, 190),
                            32);
        draw->PopClipRect();
        ImGui::EndChild();
        if (diagnostics) {
            ImGui::SameLine();
            ImGui::BeginChild("Inspector", {0, -26}, ImGuiChildFlags_Borders);
            ImGui::SeparatorText("Diagnostics");
            ImGui::Text("%.1f FPS", io.Framerate);
            ImGui::Text("CPU tick   %.2f ms", lastTickMs);
            ImGui::Text("Cells      %d", gridWidth * gridHeight);
            ImGui::Text("Occupied   %d", occupied);
            ImGui::Text("Chunks     %d / %d", scene.world.activeChunks(), scene.world.chunkCount());
            ImGui::Text("Tick       %llu", (unsigned long long)scene.world.ticks());
            ImGui::Text("Emitters   %d", (int)scene.emitters.size());
            ImGui::Text("Renderer   %s", display.accelerated ? "GPU" : "Software");
            ImGui::SeparatorText("Simulation");
            ImGui::TextUnformatted("Speed");
            ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("##speed", &speed, .25f, 4.f, "%.2fx");
            ImGui::TextUnformatted("Gravity");
            ImGui::SetNextItemWidth(-1);
            if (ImGui::Combo("##gravity", &scene.gravity, "Off\0Half\0Normal\0"))
                scene.world.wake(0, 0, gridWidth - 1, gridHeight - 1);
            ImGui::SeparatorText("Cell inspector");
            if (inspect) {
                ImGui::Text("%s   (%d, %d)", properties(scene.world.at(gx, gy)).name, gx, gy);
                ImGui::Text("%.1f C", scene.world.temperature(gx, gy));
            } else
                ImGui::TextDisabled("Hover over the world");
            ImGui::SeparatorText("Camera");
            ImGui::Text("Zoom   %.2fx", zoom);
            if (ImGui::Button("Fit world")) {
                zoom = 1;
                cameraX = cameraY = .5f;
            }
            ImGui::EndChild();
        }
        ImGui::TextDisabled("%s", status.empty()
                                      ? "Left: paint   Right: power metal   Wheel: zoom   Middle drag: pan"
                                      : status.c_str());
        ImGui::End();
        ImGui::Render();
        SDL_SetRenderDrawColor(display.renderer, 17, 21, 25, 255);
        SDL_RenderClear(display.renderer);
        ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), display.renderer);
        SDL_RenderPresent(display.renderer);
        if (switchRenderer) {
            bool gpu = !display.accelerated;
            display.close();
            if (!display.open(gpu)) {
                status = "Requested renderer unavailable";
                if (!display.open(!gpu)) {
                    SDL_Log("Renderer: %s", SDL_GetError());
                    running = false;
                }
            }
            previous = SDL_GetPerformanceCounter();
        }
    }
    if (display.renderer)
        display.close();
    ImGui::DestroyContext();
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
