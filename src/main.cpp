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

#include "settlement_sim.hpp"
#include "terrain_sim.hpp"

#include <algorithm>
#include <cstdio>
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

void drawBuilding(SDL_Renderer* renderer, const populous::Building& b, int tileSize) {
    const int px = b.x * tileSize;
    const int py = b.y * tileSize;
    const bool isEnemy = (b.faction == populous::Faction::Enemy);

    switch (b.type) {
        case populous::BuildingType::Tent: {
            SDL_Rect body{px + 10, py + 14, tileSize - 20, tileSize - 22};
            if (isEnemy) {
                SDL_SetRenderDrawColor(renderer, 185, 68, 68, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 217, 169, 108, 255);
            }
            SDL_RenderFillRect(renderer, &body);
            SDL_Rect roof{px + 14, py + 8, tileSize - 28, 6};
            if (isEnemy) {
                SDL_SetRenderDrawColor(renderer, 239, 68, 68, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 245, 210, 155, 255);
            }
            SDL_RenderFillRect(renderer, &roof);
            break;
        }
        case populous::BuildingType::Hut: {
            SDL_Rect body{px + 7, py + 11, tileSize - 14, tileSize - 17};
            SDL_SetRenderDrawColor(renderer, isEnemy ? 153 : 168, isEnemy ? 45 : 102, isEnemy ? 45 : 56, 255);
            SDL_RenderFillRect(renderer, &body);
            SDL_Rect roof{px + 5, py + 6, tileSize - 10, 7};
            SDL_SetRenderDrawColor(renderer, isEnemy ? 220 : 214, isEnemy ? 38 : 134, isEnemy ? 38 : 64, 255);
            SDL_RenderFillRect(renderer, &roof);
            break;
        }
        case populous::BuildingType::Farm: {
            SDL_Rect field{px + 3, py + 5, tileSize - 6, tileSize - 10};
            SDL_SetRenderDrawColor(renderer, isEnemy ? 185 : 202, isEnemy ? 92 : 168, isEnemy ? 56 : 56, 255);
            SDL_RenderFillRect(renderer, &field);
            SDL_Rect barn{px + 8, py + 9, tileSize - 16, tileSize - 18};
            SDL_SetRenderDrawColor(renderer, isEnemy ? 220 : 180, isEnemy ? 38 : 62, isEnemy ? 38 : 52, 255);
            SDL_RenderFillRect(renderer, &barn);
            break;
        }
        case populous::BuildingType::Castle: {
            SDL_Rect keep{px + 4, py + 6, tileSize - 8, tileSize - 12};
            SDL_SetRenderDrawColor(renderer, isEnemy ? 127 : 148, isEnemy ? 29 : 163, isEnemy ? 29 : 184, 255);
            SDL_RenderFillRect(renderer, &keep);
            SDL_Rect towerL{px + 3, py + 3, 9, 10};
            SDL_Rect towerR{px + tileSize - 12, py + 3, 9, 10};
            SDL_SetRenderDrawColor(renderer, isEnemy ? 220 : 203, isEnemy ? 38 : 213, isEnemy ? 38 : 225, 255);
            SDL_RenderFillRect(renderer, &towerL);
            SDL_RenderFillRect(renderer, &towerR);
            SDL_Rect gate{px + tileSize / 2 - 4, py + tileSize - 14, 8, 8};
            SDL_SetRenderDrawColor(renderer, 51, 65, 85, 255);
            SDL_RenderFillRect(renderer, &gate);
            if (b.hasArrowTower) {
                SDL_Rect spire{px + tileSize / 2 - 3, py + 1, 6, 9};
                SDL_SetRenderDrawColor(renderer, 56, 189, 248, 255);
                SDL_RenderFillRect(renderer, &spire);
                SDL_Rect slit{px + tileSize / 2 - 1, py + 3, 2, 4};
                SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
                SDL_RenderFillRect(renderer, &slit);
            }
            if (b.hasCatapult) {
                SDL_Rect base{px + tileSize - 15, py + tileSize - 16, 10, 6};
                SDL_SetRenderDrawColor(renderer, 180, 120, 60, 255);
                SDL_RenderFillRect(renderer, &base);
                SDL_Rect arm{px + tileSize - 13, py + tileSize - 22, 3, 7};
                SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
                SDL_RenderFillRect(renderer, &arm);
            }
            break;
        }
        case populous::BuildingType::None:
            break;
    }

    // Small population fill bar at bottom of tile.
    const int cap = std::max(1, populous::SettlementSim::capacityFor(b.type));
    const int barW = std::max(2, ((tileSize - 8) * b.population) / cap);
    SDL_Rect bgBar{px + 4, py + tileSize - 5, tileSize - 8, 3};
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 255);
    SDL_RenderFillRect(renderer, &bgBar);
    SDL_Rect fillBar{px + 4, py + tileSize - 5, barW, 3};
    if (isEnemy) {
        SDL_SetRenderDrawColor(renderer, 248, 113, 113, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 56, 189, 248, 255);
    }
    SDL_RenderFillRect(renderer, &fillBar);
}

void drawFollower(SDL_Renderer* renderer, const populous::Follower& f, int tileSize) {
    const int px = f.x * tileSize + tileSize / 2;
    const int py = f.y * tileSize + tileSize / 2;

    if (f.role == populous::FollowerRole::Knight) {
        SDL_Rect aura{px - 8, py - 8, 16, 16};
        SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        SDL_RenderDrawRect(renderer, &aura);

        SDL_Rect armor{px - 5, py - 5, 10, 10};
        SDL_SetRenderDrawColor(renderer, 226, 232, 240, 255);
        SDL_RenderFillRect(renderer, &armor);

        SDL_Rect plume{px - 2, py - 8, 4, 3};
        SDL_SetRenderDrawColor(renderer, f.faction == populous::Faction::Enemy ? 239 : 250,
                               f.faction == populous::Faction::Enemy ? 68 : 204,
                               f.faction == populous::Faction::Enemy ? 68 : 21, 255);
        SDL_RenderFillRect(renderer, &plume);

        SDL_Rect shield{px + 2, py - 2, 4, 6};
        SDL_SetRenderDrawColor(renderer, f.faction == populous::Faction::Enemy ? 185 : 37,
                               f.faction == populous::Faction::Enemy ? 28 : 99,
                               f.faction == populous::Faction::Enemy ? 28 : 235, 255);
        SDL_RenderFillRect(renderer, &shield);
        return;
    }

    if (f.charging) {
        SDL_Rect rushHalo{px - 7, py - 7, 14, 14};
        SDL_SetRenderDrawColor(renderer, 249, 115, 22, 255);
        SDL_RenderDrawRect(renderer, &rushHalo);
    } else if (f.whistled) {
        SDL_Rect whistleHalo{px - 6, py - 6, 12, 12};
        SDL_SetRenderDrawColor(renderer, 34, 211, 238, 255);
        SDL_RenderDrawRect(renderer, &whistleHalo);
    }

    SDL_Rect body{px - 4, py - 4, 8, 8};
    SDL_SetRenderDrawColor(renderer, 240, 249, 255, 255);
    SDL_RenderFillRect(renderer, &body);
    SDL_Rect cloak{px - 3, py - 1, 6, 5};
    if (f.faction == populous::Faction::Enemy) {
        SDL_SetRenderDrawColor(renderer, 220, 38, 38, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 37, 99, 235, 255);
    }
    SDL_RenderFillRect(renderer, &cloak);
}

void drawPapalMagnet(SDL_Renderer* renderer, const populous::PapalMagnet& magnet, int tileSize) {
    if (!magnet.active) return;
    const int px = magnet.x * tileSize + tileSize / 2;
    const int py = magnet.y * tileSize + tileSize / 2;

    SDL_Rect ring{magnet.x * tileSize + 4, magnet.y * tileSize + 4, tileSize - 8, tileSize - 8};
    SDL_SetRenderDrawColor(renderer, 251, 191, 36, 255);
    SDL_RenderDrawRect(renderer, &ring);

    SDL_Rect vBar{px - 2, py - 10, 4, 20};
    SDL_Rect hBar{px - 7, py - 4, 14, 4};
    SDL_SetRenderDrawColor(renderer, 254, 240, 138, 255);
    SDL_RenderFillRect(renderer, &vBar);
    SDL_RenderFillRect(renderer, &hBar);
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

    populous::SettlementSim settlements;
    settlements.seedInitialFollowers(terrain, 3);
    settlements.seedEnemyOutpost(terrain);

    SDL_GameController* controller = openFirstController();

    int cx = kCols / 2;
    int cy = kRows / 2;
    bool showPlateaus = true;
    int simSpeedIndex = 1; // 0=Paused, 1=1x, 2=2x, 3=4x
    constexpr float kSpeedMultipliers[4] = {0.0f, 1.0f, 2.0f, 4.0f};
    bool running = true;

    Uint32 lastFrameTick = SDL_GetTicks();
    Uint32 lastTitleTick = lastFrameTick;
    Uint32 lastMoveTick = 0;
    Uint32 lastSculptTick = 0;
    bool prevRtHeld = false;
    bool prevLtHeld = false;
    bool lbHeld = false;
    bool lbChordUsed = false;

    while (running) {
        const Uint32 now = SDL_GetTicks();
        const float dt = std::min(0.05f, static_cast<float>(now - lastFrameTick) / 1000.0f);
        lastFrameTick = now;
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
                    case SDL_CONTROLLER_BUTTON_A:
                        settlements.placeMagnet(terrain, cx, cy);
                        break;
                    case SDL_CONTROLLER_BUTTON_B:
                        if (lbHeld) {
                            settlements.promoteStrongestFollowerToKnight(cx, cy);
                            lbChordUsed = true;
                        } else {
                            settlements.cycleTribeMode();
                        }
                        break;
                    case SDL_CONTROLLER_BUTTON_X:
                        if (lbHeld) {
                            settlements.upgradeCastleArrowTower(cx, cy);
                            lbChordUsed = true;
                        } else {
                            settlements.whistleFollowers(cx, cy);
                        }
                        break;
                    case SDL_CONTROLLER_BUTTON_Y:
                        if (lbHeld) {
                            settlements.upgradeCastleCatapult(cx, cy);
                            lbChordUsed = true;
                        } else {
                            settlements.chargeNearestEnemyCastle(cx, cy);
                        }
                        break;
                    case SDL_CONTROLLER_BUTTON_BACK:
                        simSpeedIndex = (simSpeedIndex + 1) % 4;
                        break;
                    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                        lbHeld = true;
                        lbChordUsed = false;
                        break;
                    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                        terrain.setWaterline(terrain.waterline() + 1);
                        break;
                    case SDL_CONTROLLER_BUTTON_START:
                        terrain.setWaterline(0);
                        terrain.seedDefaultIsland();
                        settlements.reset();
                        settlements.seedInitialFollowers(terrain, 3);
                        settlements.seedEnemyOutpost(terrain);
                        break;
                    default:
                        break;
                }
            } else if (e.type == SDL_CONTROLLERBUTTONUP) {
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_LEFTSHOULDER) {
                    if (lbHeld && !lbChordUsed) {
                        terrain.setWaterline(terrain.waterline() - 1);
                    }
                    lbHeld = false;
                    lbChordUsed = false;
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
                    case SDLK_SPACE: settlements.placeMagnet(terrain, cx, cy); break;
                    case SDLK_m: settlements.cycleTribeMode(); break;
                    case SDLK_x: settlements.whistleFollowers(cx, cy); break;
                    case SDLK_c: settlements.chargeNearestEnemyCastle(cx, cy); break;
                    case SDLK_1: settlements.upgradeCastleArrowTower(cx, cy); break;
                    case SDLK_2: settlements.upgradeCastleCatapult(cx, cy); break;
                    case SDLK_k: settlements.promoteStrongestFollowerToKnight(cx, cy); break;
                    case SDLK_TAB: simSpeedIndex = (simSpeedIndex + 1) % 4; break;
                    case SDLK_f: terrain.erodeCoast(1); break;
                    case SDLK_p: showPlateaus = !showPlateaus; break;
                    case SDLK_LEFTBRACKET: terrain.setWaterline(terrain.waterline() - 1); break;
                    case SDLK_RIGHTBRACKET: terrain.setWaterline(terrain.waterline() + 1); break;
                    case SDLK_r:
                        terrain.setWaterline(0);
                        terrain.seedDefaultIsland();
                        settlements.reset();
                        settlements.seedInitialFollowers(terrain, 3);
                        settlements.seedEnemyOutpost(terrain);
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

        settlements.step(terrain, dt * kSpeedMultipliers[simSpeedIndex]);

        if (now - lastTitleTick >= 250) {
            lastTitleTick = now;
            const auto st = settlements.stats();
            char title[200];
            std::snprintf(
                title, sizeof(title),
                "Populous Redux | Mode:%s | Squad:%d/%d | Knights:%d | AT:%d Cat:%d | Enemy:%d | Pop:%d | Mana:%.0f | %dx",
                populous::SettlementSim::tribeModeName(settlements.tribeMode()),
                st.whistledFollowers, st.chargingFollowers, st.knights,
                st.arrowTowers, st.catapults, st.enemyBuildings,
                st.totalPopulation, st.mana, static_cast<int>(kSpeedMultipliers[simSpeedIndex]));
            SDL_SetWindowTitle(window, title);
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

        for (const auto& b : settlements.buildings()) {
            drawBuilding(renderer, b, kTileSize);
        }
        drawPapalMagnet(renderer, settlements.magnet(), kTileSize);
        for (const auto& f : settlements.followers()) {
            drawFollower(renderer, f, kTileSize);
        }

        // Mana bar HUD (top-left)
        {
            const int manaW = static_cast<int>(
                (200.0f * settlements.mana()) / populous::SettlementSim::kMaxMana);
            SDL_Rect manaBg{12, 10, 204, 12};
            SDL_SetRenderDrawColor(renderer, 15, 23, 42, 220);
            SDL_RenderFillRect(renderer, &manaBg);
            SDL_Rect manaFill{14, 12, std::clamp(manaW, 0, 200), 8};
            SDL_SetRenderDrawColor(renderer, 168, 85, 247, 255);
            SDL_RenderFillRect(renderer, &manaFill);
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
