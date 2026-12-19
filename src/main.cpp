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
#include <array>
#include <cstdint>

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) return 1;

    SDL_Window* window = SDL_CreateWindow(
        "Populous Redux - Terrain God-Game",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 720, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) { SDL_Quit(); return 1; }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) { SDL_DestroyWindow(window); SDL_Quit(); return 1; }
    SDL_RenderSetLogicalSize(renderer, 1280, 720);

    constexpr int COLS = 32, ROWS = 18;
    std::array<int, COLS * ROWS> height{};
    for (int y = 3; y < 15; ++y) {
        for (int x = 5; x < 27; ++x) {
            height[y * COLS + x] = (x > 9 && x < 22 && y > 5 && y < 12) ? 2 : 1;
        }
    }

    int cx = 16, cy = 9;
    bool running = true;

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN) {
                switch (e.key.keysym.sym) {
                    case SDLK_ESCAPE: running = false; break;
                    case SDLK_w: case SDLK_UP: if (cy > 0) --cy; break;
                    case SDLK_s: case SDLK_DOWN: if (cy < ROWS - 1) ++cy; break;
                    case SDLK_a: case SDLK_LEFT: if (cx > 0) --cx; break;
                    case SDLK_d: case SDLK_RIGHT: if (cx < COLS - 1) ++cx; break;
                    case SDLK_e: if (height[cy * COLS + cx] < 4) ++height[cy * COLS + cx]; break;
                    case SDLK_q: if (height[cy * COLS + cx] > 0) --height[cy * COLS + cx]; break;
                    default: break;
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, 11, 30, 45, 255);
        SDL_RenderClear(renderer);

        for (int y = 0; y < ROWS; ++y) {
            for (int x = 0; x < COLS; ++x) {
                int h = height[y * COLS + x];
                SDL_Rect tile{x * 40, y * 40, 39, 39};
                if (h == 0) SDL_SetRenderDrawColor(renderer, 15, 76, 129, 255);
                else if (h == 1) SDL_SetRenderDrawColor(renderer, 34, 139, 84, 255);
                else if (h == 2) SDL_SetRenderDrawColor(renderer, 74, 175, 102, 255);
                else if (h == 3) SDL_SetRenderDrawColor(renderer, 163, 140, 95, 255);
                else SDL_SetRenderDrawColor(renderer, 226, 232, 240, 255);
                SDL_RenderFillRect(renderer, &tile);
            }
        }

        SDL_Rect cursor{cx * 40, cy * 40, 40, 40};
        SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        SDL_RenderDrawRect(renderer, &cursor);
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
