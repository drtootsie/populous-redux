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

namespace {

constexpr int kTileSize = 40;
constexpr int kScreenWidth = populous::kGridCols * kTileSize;
constexpr int kScreenHeight = populous::kGridRows * kTileSize;
constexpr Sint16 kTriggerThreshold = 16000;
constexpr Sint16 kStickDeadzone = 12000;
constexpr Uint32 kStickRepeatMs = 130;

SDL_Color color_for_height(int h) {
    switch (h) {
        case 0: return {15, 76, 129, 255};   // Deep water
        case 1: return {34, 139, 84, 255};   // Lowlands
        case 2: return {74, 175, 102, 255};  // Highlands
        case 3: return {163, 140, 95, 255};  // Rocky hills
        default: return {226, 232, 240, 255}; // Peaks
    }
}

void move_cursor(int& cx, int& cy, int dx, int dy) {
    cx = std::clamp(cx + dx, 0, populous::kGridCols - 1);
    cy = std::clamp(cy + dy, 0, populous::kGridRows - 1);
}

}  // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) return 1;

    SDL_Window* window = SDL_CreateWindow(
        "Populous Redux - Terrain God-Game",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        kScreenWidth, kScreenHeight, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) { SDL_Quit(); return 1; }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) { SDL_DestroyWindow(window); SDL_Quit(); return 1; }
    SDL_RenderSetLogicalSize(renderer, kScreenWidth, kScreenHeight);

    SDL_GameController* controller = nullptr;
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            controller = SDL_GameControllerOpen(i);
            if (controller) break;
        }
    }

    populous::TerrainMap terrain;
    int cx = populous::kGridCols / 2;
    int cy = populous::kGridRows / 2;
    bool running = true;
    bool lt_down = false;
    bool rt_down = false;
    Uint32 last_stick_move = 0;

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = false;
            } else if (e.type == SDL_CONTROLLERDEVICEADDED && !controller) {
                if (SDL_IsGameController(e.cdevice.which)) {
                    controller = SDL_GameControllerOpen(e.cdevice.which);
                }
            } else if (e.type == SDL_CONTROLLERDEVICEREMOVED && controller) {
                SDL_Joystick* joy = SDL_GameControllerGetJoystick(controller);
                if (joy && SDL_JoystickInstanceID(joy) == e.cdevice.which) {
                    SDL_GameControllerClose(controller);
                    controller = nullptr;
                }
            } else if (e.type == SDL_MOUSEMOTION) {
                cx = std::clamp(e.motion.x / kTileSize, 0, populous::kGridCols - 1);
                cy = std::clamp(e.motion.y / kTileSize, 0, populous::kGridRows - 1);
            } else if (e.type == SDL_MOUSEBUTTONDOWN) {
                cx = std::clamp(e.button.x / kTileSize, 0, populous::kGridCols - 1);
                cy = std::clamp(e.button.y / kTileSize, 0, populous::kGridRows - 1);
                if (e.button.button == SDL_BUTTON_LEFT) {
                    terrain.raise(cx, cy);
                } else if (e.button.button == SDL_BUTTON_RIGHT) {
                    terrain.lower(cx, cy);
                }
            } else if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                switch (e.cbutton.button) {
                    case SDL_CONTROLLER_BUTTON_DPAD_UP: move_cursor(cx, cy, 0, -1); break;
                    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: move_cursor(cx, cy, 0, 1); break;
                    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: move_cursor(cx, cy, -1, 0); break;
                    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: move_cursor(cx, cy, 1, 0); break;
                    case SDL_CONTROLLER_BUTTON_Y: terrain.erode_coast(); break;
                    case SDL_CONTROLLER_BUTTON_BACK: terrain.reset_default_island(); break;
                    default: break;
                }
            } else if (e.type == SDL_CONTROLLERAXISMOTION) {
                if (e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) {
                    const bool pressed = e.caxis.value > kTriggerThreshold;
                    if (pressed && !rt_down) terrain.raise(cx, cy);
                    rt_down = pressed;
                } else if (e.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT) {
                    const bool pressed = e.caxis.value > kTriggerThreshold;
                    if (pressed && !lt_down) terrain.lower(cx, cy);
                    lt_down = pressed;
                }
            } else if (e.type == SDL_KEYDOWN) {
                switch (e.key.keysym.sym) {
                    case SDLK_ESCAPE: running = false; break;
                    case SDLK_w: case SDLK_UP: move_cursor(cx, cy, 0, -1); break;
                    case SDLK_s: case SDLK_DOWN: move_cursor(cx, cy, 0, 1); break;
                    case SDLK_a: case SDLK_LEFT: move_cursor(cx, cy, -1, 0); break;
                    case SDLK_d: case SDLK_RIGHT: move_cursor(cx, cy, 1, 0); break;
                    case SDLK_e: terrain.raise(cx, cy); break;
                    case SDLK_q: terrain.lower(cx, cy); break;
                    case SDLK_c: terrain.erode_coast(); break;
                    case SDLK_r: terrain.reset_default_island(); break;
                    default: break;
                }
            }
        }

        if (controller) {
            const Uint32 now = SDL_GetTicks();
            if (now - last_stick_move >= kStickRepeatMs) {
                const Sint16 lx = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX);
                const Sint16 ly = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY);
                int dx = 0;
                int dy = 0;
                if (lx > kStickDeadzone) dx = 1;
                else if (lx < -kStickDeadzone) dx = -1;
                if (ly > kStickDeadzone) dy = 1;
                else if (ly < -kStickDeadzone) dy = -1;
                if (dx != 0 || dy != 0) {
                    move_cursor(cx, cy, dx, dy);
                    last_stick_move = now;
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, 11, 30, 45, 255);
        SDL_RenderClear(renderer);

        for (int y = 0; y < populous::kGridRows; ++y) {
            for (int x = 0; x < populous::kGridCols; ++x) {
                const int h = terrain.get_height(x, y);
                const SDL_Color col = color_for_height(h);
                SDL_Rect tile{x * kTileSize, y * kTileSize, kTileSize - 1, kTileSize - 1};
                SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, col.a);
                SDL_RenderFillRect(renderer, &tile);

                // Shoreline highlight for coastal land tiles
                if (h == 1 && terrain.adjacent_water_count(x, y) > 0) {
                    SDL_SetRenderDrawColor(renderer, 214, 198, 134, 160);
                    SDL_RenderDrawRect(renderer, &tile);
                }

                // Subtle marker on flatland tiles suitable for settlements
                if (terrain.is_flat_tile(x, y)) {
                    SDL_Rect marker{x * kTileSize + 17, y * kTileSize + 17, 5, 5};
                    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 110);
                    SDL_RenderFillRect(renderer, &marker);
                }
            }
        }

        SDL_Rect cursor{cx * kTileSize, cy * kTileSize, kTileSize, kTileSize};
        SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        SDL_RenderDrawRect(renderer, &cursor);
        SDL_RenderPresent(renderer);
    }

    if (controller) SDL_GameControllerClose(controller);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
