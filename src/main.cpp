#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#if defined(WINAPI_FAMILY) && (WINAPI_FAMILY == WINAPI_FAMILY_APP)
#include <windows.h>
int SDL_main(int argc, char* argv[]);
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    return SDL_WinRTRunApp(SDL_main, nullptr);
}
#endif

#include "terrain.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>

namespace {

constexpr int TILE_SIZE = 40;
constexpr int SCREEN_W = populous::GRID_COLS * TILE_SIZE;
constexpr int SCREEN_H = populous::GRID_ROWS * TILE_SIZE;
constexpr int TRIGGER_THRESHOLD = 16000;
constexpr int STICK_DEADZONE = 14000;
constexpr Uint32 STICK_REPEAT_MS = 140;
constexpr Uint32 EROSION_INTERVAL_MS = 4000;

struct Color {
    Uint8 r, g, b;
};

Color color_for_height(int h) noexcept {
    switch (h) {
        case 0: return {15, 76, 129};   // Waterline
        case 1: return {34, 139, 84};   // Lowland
        case 2: return {74, 175, 102};  // Highland
        case 3: return {163, 140, 95};  // Mountain
        default: return {226, 232, 240}; // Snowpeak
    }
}

void update_window_title(SDL_Window* window, const populous::TerrainMap& map) {
    char title[128];
    std::snprintf(
        title,
        sizeof(title),
        "Populous Redux | Land: %d | Plateaus (2x2+): %d | [E/RT/LMB] Raise [Q/LT/RMB] Lower [C] Erode",
        map.count_land_tiles(),
        map.count_plateau_tiles(2));
    SDL_SetWindowTitle(window, title);
}

void render_terrain(SDL_Renderer* renderer, const populous::TerrainMap& map, int cx, int cy) {
    SDL_SetRenderDrawColor(renderer, 11, 30, 45, 255);
    SDL_RenderClear(renderer);

    for (int y = 0; y < populous::GRID_ROWS; ++y) {
        for (int x = 0; x < populous::GRID_COLS; ++x) {
            const int h = map.at(x, y);
            const Color c = color_for_height(h);
            SDL_Rect tile{x * TILE_SIZE, y * TILE_SIZE, TILE_SIZE - 1, TILE_SIZE - 1};
            SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, 255);
            SDL_RenderFillRect(renderer, &tile);

            // Shoreline foam highlight on edges bordering water.
            if (map.is_coastal(x, y)) {
                SDL_SetRenderDrawColor(renderer, 186, 230, 253, 255);
                if (map.in_bounds(x, y - 1) && map.at(x, y - 1) == populous::MIN_HEIGHT) {
                    SDL_Rect edge{tile.x, tile.y, tile.w, 3};
                    SDL_RenderFillRect(renderer, &edge);
                }
                if (map.in_bounds(x, y + 1) && map.at(x, y + 1) == populous::MIN_HEIGHT) {
                    SDL_Rect edge{tile.x, tile.y + tile.h - 3, tile.w, 3};
                    SDL_RenderFillRect(renderer, &edge);
                }
                if (map.in_bounds(x - 1, y) && map.at(x - 1, y) == populous::MIN_HEIGHT) {
                    SDL_Rect edge{tile.x, tile.y, 3, tile.h};
                    SDL_RenderFillRect(renderer, &edge);
                }
                if (map.in_bounds(x + 1, y) && map.at(x + 1, y) == populous::MIN_HEIGHT) {
                    SDL_Rect edge{tile.x + tile.w - 3, tile.y, 3, tile.h};
                    SDL_RenderFillRect(renderer, &edge);
                }
            }

            // Subtle plateau marker for 2x2+ flatlands.
            const int tier = map.plateau_tier(x, y);
            if (tier >= 2) {
                SDL_SetRenderDrawColor(
                    renderer,
                    tier >= 3 ? 253 : 203,
                    tier >= 3 ? 224 : 213,
                    tier >= 3 ? 71 : 225,
                    255);
                SDL_Rect pip{tile.x + tile.w / 2 - 2, tile.y + tile.h / 2 - 2, 4, 4};
                SDL_RenderFillRect(renderer, &pip);
            }
        }
    }

    // Highlight active God cursor.
    SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
    SDL_Rect outer{cx * TILE_SIZE, cy * TILE_SIZE, TILE_SIZE, TILE_SIZE};
    SDL_Rect inner{cx * TILE_SIZE + 1, cy * TILE_SIZE + 1, TILE_SIZE - 2, TILE_SIZE - 2};
    SDL_RenderDrawRect(renderer, &outer);
    SDL_RenderDrawRect(renderer, &inner);

    SDL_RenderPresent(renderer);
}

} // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) return 1;

    SDL_Window* window = SDL_CreateWindow(
        "Populous Redux - Terrain God-Game",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        SCREEN_W, SCREEN_H, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) { SDL_Quit(); return 1; }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) { SDL_DestroyWindow(window); SDL_Quit(); return 1; }
    SDL_RenderSetLogicalSize(renderer, SCREEN_W, SCREEN_H);

    SDL_GameController* controller = nullptr;
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            controller = SDL_GameControllerOpen(i);
            if (controller) break;
        }
    }

    populous::TerrainMap terrain;
    terrain.initialize_default_island();
    update_window_title(window, terrain);

    int cx = 16;
    int cy = 9;
    bool lt_down = false;
    bool rt_down = false;
    Uint32 last_stick_move = 0;
    Uint32 last_erosion_tick = SDL_GetTicks();
    bool running = true;

    while (running) {
        bool terrain_changed = false;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = false;
            } else if (e.type == SDL_CONTROLLERDEVICEADDED && !controller) {
                if (SDL_IsGameController(e.cdevice.which)) {
                    controller = SDL_GameControllerOpen(e.cdevice.which);
                }
            } else if (e.type == SDL_CONTROLLERDEVICEREMOVED && controller) {
                if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller)) == e.cdevice.which) {
                    SDL_GameControllerClose(controller);
                    controller = nullptr;
                }
            } else if (e.type == SDL_KEYDOWN) {
                switch (e.key.keysym.sym) {
                    case SDLK_ESCAPE: running = false; break;
                    case SDLK_w: case SDLK_UP: if (cy > 0) --cy; break;
                    case SDLK_s: case SDLK_DOWN: if (cy < populous::GRID_ROWS - 1) ++cy; break;
                    case SDLK_a: case SDLK_LEFT: if (cx > 0) --cx; break;
                    case SDLK_d: case SDLK_RIGHT: if (cx < populous::GRID_COLS - 1) ++cx; break;
                    case SDLK_e: terrain_changed |= terrain.raise_tile(cx, cy); break;
                    case SDLK_q: terrain_changed |= terrain.lower_tile(cx, cy); break;
                    case SDLK_c: terrain_changed |= (terrain.apply_coastal_erosion() > 0); break;
                    default: break;
                }
            } else if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                switch (e.cbutton.button) {
                    case SDL_CONTROLLER_BUTTON_DPAD_UP: if (cy > 0) --cy; break;
                    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: if (cy < populous::GRID_ROWS - 1) ++cy; break;
                    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: if (cx > 0) --cx; break;
                    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: if (cx < populous::GRID_COLS - 1) ++cx; break;
                    case SDL_CONTROLLER_BUTTON_X:
                        terrain_changed |= (terrain.apply_coastal_erosion() > 0);
                        break;
                    default: break;
                }
            } else if (e.type == SDL_MOUSEMOTION) {
                cx = std::clamp(e.motion.x / TILE_SIZE, 0, populous::GRID_COLS - 1);
                cy = std::clamp(e.motion.y / TILE_SIZE, 0, populous::GRID_ROWS - 1);
            } else if (e.type == SDL_MOUSEBUTTONDOWN) {
                cx = std::clamp(e.button.x / TILE_SIZE, 0, populous::GRID_COLS - 1);
                cy = std::clamp(e.button.y / TILE_SIZE, 0, populous::GRID_ROWS - 1);
                if (e.button.button == SDL_BUTTON_LEFT) {
                    terrain_changed |= terrain.raise_tile(cx, cy);
                } else if (e.button.button == SDL_BUTTON_RIGHT) {
                    terrain_changed |= terrain.lower_tile(cx, cy);
                }
            }
        }

        const Uint32 now = SDL_GetTicks();
        if (controller) {
            const Sint16 lt = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT);
            const Sint16 rt = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
            if (lt > TRIGGER_THRESHOLD && !lt_down) {
                terrain_changed |= terrain.lower_tile(cx, cy);
                lt_down = true;
            } else if (lt <= TRIGGER_THRESHOLD) {
                lt_down = false;
            }

            if (rt > TRIGGER_THRESHOLD && !rt_down) {
                terrain_changed |= terrain.raise_tile(cx, cy);
                rt_down = true;
            } else if (rt <= TRIGGER_THRESHOLD) {
                rt_down = false;
            }

            if (now - last_stick_move >= STICK_REPEAT_MS) {
                const Sint16 sx = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX);
                const Sint16 sy = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY);
                bool moved = false;
                if (sx < -STICK_DEADZONE && cx > 0) { --cx; moved = true; }
                else if (sx > STICK_DEADZONE && cx < populous::GRID_COLS - 1) { ++cx; moved = true; }
                if (sy < -STICK_DEADZONE && cy > 0) { --cy; moved = true; }
                else if (sy > STICK_DEADZONE && cy < populous::GRID_ROWS - 1) { ++cy; moved = true; }
                if (moved) last_stick_move = now;
            }
        }

        if (now - last_erosion_tick >= EROSION_INTERVAL_MS) {
            if (terrain.apply_coastal_erosion() > 0) {
                terrain_changed = true;
            }
            last_erosion_tick = now;
        }

        if (terrain_changed) {
            update_window_title(window, terrain);
        }

        render_terrain(renderer, terrain, cx, cy);
    }

    if (controller) SDL_GameControllerClose(controller);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
