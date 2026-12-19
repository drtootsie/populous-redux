#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#if defined(WINAPI_FAMILY) && (WINAPI_FAMILY == WINAPI_FAMILY_APP)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
int SDL_main(int argc, char* argv[]);
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    return SDL_WinRTRunApp(SDL_main, nullptr);
}
#endif

#include "terrain_sim.hpp"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace {

SDL_GameController* openFirstController() {
    const int count = SDL_NumJoysticks();
    for (int i = 0; i < count; ++i) {
        if (SDL_IsGameController(i)) {
            if (SDL_GameController* pad = SDL_GameControllerOpen(i)) {
                return pad;
            }
        }
    }
    return nullptr;
}

void setTileColor(SDL_Renderer* renderer, int h, int waterline) {
    if (h <= waterline) {
        SDL_SetRenderDrawColor(renderer, 15, 76, 129, 255);
    } else if (h == waterline + 1) {
        SDL_SetRenderDrawColor(renderer, 34, 139, 84, 255);
    } else if (h == waterline + 2) {
        SDL_SetRenderDrawColor(renderer, 74, 175, 102, 255);
    } else if (h == waterline + 3) {
        SDL_SetRenderDrawColor(renderer, 163, 140, 95, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 226, 232, 240, 255);
    }
}

} // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) return 1;

    SDL_Window* window = SDL_CreateWindow(
        "Populous Redux - Terrain God-Game",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 720, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) {
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_RenderSetLogicalSize(renderer, 1280, 720);

    constexpr int kCols = 32;
    constexpr int kRows = 18;
    constexpr int kTileSize = 40;
    constexpr int kStickDeadzone = 8000;
    constexpr int kTriggerThreshold = 16000;
    constexpr Uint32 kMoveRepeatMs = 110;
    constexpr Uint32 kSculptRepeatMs = 140;

    populous::TerrainMap terrain(kCols, kRows, 0);
    terrain.seedDefaultIsland();

    SDL_GameController* controller = openFirstController();

    int cx = kCols / 2;
    int cy = kRows / 2;
    bool showPlateaus = true;
    bool running = true;

    Uint32 lastMoveTick = 0;
    Uint32 lastSculptTick = 0;
    bool prevRtHeld = false;
    bool prevLtHeld = false;

    while (running) {
        const Uint32 now = SDL_GetTicks();
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = false;
            } else if (e.type == SDL_CONTROLLERDEVICEADDED) {
                if (!controller && SDL_IsGameController(e.cdevice.which)) {
                    controller = SDL_GameControllerOpen(e.cdevice.which);
                }
            } else if (e.type == SDL_CONTROLLERDEVICEREMOVED) {
                if (controller) {
                    SDL_Joystick* joy = SDL_GameControllerGetJoystick(controller);
                    if (joy && SDL_JoystickInstanceID(joy) == e.cdevice.which) {
                        SDL_GameControllerClose(controller);
                        controller = openFirstController();
                    }
                }
            } else if (e.type == SDL_CONTROLLERBUTTONDOWN) {
                switch (e.cbutton.button) {
                    case SDL_CONTROLLER_BUTTON_DPAD_UP:
                        if (cy > 0) --cy;
                        lastMoveTick = now;
                        break;
                    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                        if (cy < kRows - 1) ++cy;
                        lastMoveTick = now;
                        break;
                    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                        if (cx > 0) --cx;
                        lastMoveTick = now;
                        break;
                    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                        if (cx < kCols - 1) ++cx;
                        lastMoveTick = now;
                        break;
                    case SDL_CONTROLLER_BUTTON_X:
                        terrain.erodeCoast(1);
                        break;
                    case SDL_CONTROLLER_BUTTON_Y:
                        showPlateaus = !showPlateaus;
                        break;
                    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                        terrain.setWaterline(terrain.waterline() - 1);
                        break;
                    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                        terrain.setWaterline(terrain.waterline() + 1);
                        break;
                    case SDL_CONTROLLER_BUTTON_START:
                        terrain.setWaterline(0);
                        terrain.seedDefaultIsland();
                        break;
                    default:
                        break;
                }
            } else if (e.type == SDL_KEYDOWN) {
                switch (e.key.keysym.sym) {
                    case SDLK_ESCAPE: running = false; break;
                    case SDLK_w: case SDLK_UP: if (cy > 0) --cy; break;
                    case SDLK_s: case SDLK_DOWN: if (cy < kRows - 1) ++cy; break;
                    case SDLK_a: case SDLK_LEFT: if (cx > 0) --cx; break;
                    case SDLK_d: case SDLK_RIGHT: if (cx < kCols - 1) ++cx; break;
                    case SDLK_e: terrain.raiseAt(cx, cy); break;
                    case SDLK_q: terrain.lowerAt(cx, cy); break;
                    case SDLK_f: terrain.erodeCoast(1); break;
                    case SDLK_p: showPlateaus = !showPlateaus; break;
                    case SDLK_LEFTBRACKET: terrain.setWaterline(terrain.waterline() - 1); break;
                    case SDLK_RIGHTBRACKET: terrain.setWaterline(terrain.waterline() + 1); break;
                    case SDLK_r:
                        terrain.setWaterline(0);
                        terrain.seedDefaultIsland();
                        break;
                    default: break;
                }
            }
        }

        if (controller) {
            const Sint16 lx = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX);
            const Sint16 ly = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY);
            const bool dpadUp = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_UP) != 0;
            const bool dpadDown = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_DOWN) != 0;
            const bool dpadLeft = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_LEFT) != 0;
            const bool dpadRight = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) != 0;

            const int moveX = (lx > kStickDeadzone || dpadRight) ? 1 : ((lx < -kStickDeadzone || dpadLeft) ? -1 : 0);
            const int moveY = (ly > kStickDeadzone || dpadDown) ? 1 : ((ly < -kStickDeadzone || dpadUp) ? -1 : 0);

            if ((moveX != 0 || moveY != 0) && (now - lastMoveTick >= kMoveRepeatMs)) {
                cx = std::clamp(cx + moveX, 0, kCols - 1);
                cy = std::clamp(cy + moveY, 0, kRows - 1);
                lastMoveTick = now;
            }

            const Sint16 rt = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
            const Sint16 lt = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT);
            const bool rtHeld = rt > kTriggerThreshold;
            const bool ltHeld = lt > kTriggerThreshold;

            if (rtHeld && (!prevRtHeld || (now - lastSculptTick >= kSculptRepeatMs))) {
                terrain.raiseAt(cx, cy);
                lastSculptTick = now;
            } else if (ltHeld && (!prevLtHeld || (now - lastSculptTick >= kSculptRepeatMs))) {
                terrain.lowerAt(cx, cy);
                lastSculptTick = now;
            }
            prevRtHeld = rtHeld;
            prevLtHeld = ltHeld;
        }

        SDL_SetRenderDrawColor(renderer, 11, 30, 45, 255);
        SDL_RenderClear(renderer);

        for (int y = 0; y < kRows; ++y) {
            for (int x = 0; x < kCols; ++x) {
                const int h = terrain.heightAt(x, y);
                SDL_Rect tile{x * kTileSize, y * kTileSize, kTileSize - 1, kTileSize - 1};
                setTileColor(renderer, h, terrain.waterline());
                SDL_RenderFillRect(renderer, &tile);
            }
        }

        if (showPlateaus) {
            const std::vector<populous::Plateau> plateaus = terrain.detectPlateaus(2);
            SDL_SetRenderDrawColor(renderer, 253, 224, 71, 255);
            for (const auto& p : plateaus) {
                SDL_Rect rect{
                    p.x * kTileSize + 3,
                    p.y * kTileSize + 3,
                    p.size * kTileSize - 7,
                    p.size * kTileSize - 7
                };
                SDL_RenderDrawRect(renderer, &rect);
            }
        }

        SDL_Rect outerCursor{cx * kTileSize, cy * kTileSize, kTileSize, kTileSize};
        SDL_Rect innerCursor{cx * kTileSize + 2, cy * kTileSize + 2, kTileSize - 4, kTileSize - 4};
        SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        SDL_RenderDrawRect(renderer, &outerCursor);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderDrawRect(renderer, &innerCursor);

        SDL_RenderPresent(renderer);
    }

    if (controller) {
        SDL_GameControllerClose(controller);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
