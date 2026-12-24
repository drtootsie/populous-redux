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
#include "xbox_cert.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdint>
#include <string>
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

void setTileColor(SDL_Renderer* renderer, int h, int waterline, bool isLava, bool isFertile) {
    if (isLava) {
        SDL_SetRenderDrawColor(renderer, 68, 28, 20, 255);
    } else if (h <= waterline) {
        SDL_SetRenderDrawColor(renderer, 15, 76, 129, 255);
    } else if (isFertile) {
        if (h == waterline + 1) {
            SDL_SetRenderDrawColor(renderer, 36, 165, 96, 255);
        } else {
            SDL_SetRenderDrawColor(renderer, 86, 196, 104, 255);
        }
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

void drawTerrainFeature(SDL_Renderer* renderer, int x, int y, int tileSize,
                        bool isLava, bool isFertile, Uint32 now) {
    const int px = x * tileSize;
    const int py = y * tileSize;
    if (isLava) {
        const int pulse = static_cast<int>((now / 150u) % 2u);
        SDL_Rect crust{px + 5, py + 5, tileSize - 10, tileSize - 10};
        SDL_SetRenderDrawColor(renderer, 185, 55, 24, 255);
        SDL_RenderFillRect(renderer, &crust);
        SDL_Rect core{px + 11 - pulse, py + 11 - pulse, tileSize - 22 + pulse * 2, tileSize - 22 + pulse * 2};
        SDL_SetRenderDrawColor(renderer, 251, 146, 60, 255);
        SDL_RenderFillRect(renderer, &core);
    } else if (isFertile) {
        SDL_Rect border{px + 2, py + 2, tileSize - 5, tileSize - 5};
        SDL_SetRenderDrawColor(renderer, 163, 230, 53, 255);
        SDL_RenderDrawRect(renderer, &border);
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

    if (b.shieldTimer > 0.0f && b.shieldHp > 0) {
        SDL_Rect shieldBox{px + 1, py + 1, tileSize - 2, tileSize - 2};
        SDL_SetRenderDrawColor(renderer, 56, 189, 248, 255);
        SDL_RenderDrawRect(renderer, &shieldBox);
    }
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

    if (f.shieldTimer > 0.0f && f.shieldHp > 0) {
        SDL_Rect shieldAura{px - 9, py - 9, 18, 18};
        SDL_SetRenderDrawColor(renderer, 56, 189, 248, 255);
        SDL_RenderDrawRect(renderer, &shieldAura);
    }
    if (f.speedTimer > 0.0f) {
        SDL_Rect speedAura{px - 7, py - 7, 14, 14};
        SDL_SetRenderDrawColor(renderer, 163, 230, 53, 255);
        SDL_RenderDrawRect(renderer, &speedAura);
    }

    SDL_Rect body{px - 4, py - 4, 8, 8};
    SDL_SetRenderDrawColor(renderer, 240, 249, 255, 255);
    SDL_RenderFillRect(renderer, &body);
    SDL_Rect cloak{px - 3, py - 1, 6, 5};
    if (f.faction == populous::Faction::Enemy) {
        SDL_SetRenderDrawColor(renderer, 220, 38, 38, 255);
    } else if (f.faction == populous::Faction::Wild) {
        SDL_SetRenderDrawColor(renderer, 20, 184, 166, 255);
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

void drawSwampTrap(SDL_Renderer* renderer, const populous::SwampTrap& s, int tileSize) {
    const int px = s.x * tileSize;
    const int py = s.y * tileSize;
    SDL_Rect bog{px + 3, py + 3, tileSize - 6, tileSize - 6};
    SDL_SetRenderDrawColor(renderer, 74, 85, 58, 255);
    SDL_RenderFillRect(renderer, &bog);

    SDL_Rect pool{px + 9, py + 11, tileSize - 18, tileSize - 20};
    SDL_SetRenderDrawColor(renderer, 132, 204, 22, 255);
    SDL_RenderDrawRect(renderer, &pool);

    SDL_Rect bubbleA{px + 12, py + 14, 4, 4};
    SDL_Rect bubbleB{px + tileSize - 16, py + tileSize - 16, 4, 4};
    SDL_SetRenderDrawColor(renderer, 190, 242, 100, 255);
    SDL_RenderFillRect(renderer, &bubbleA);
    SDL_RenderFillRect(renderer, &bubbleB);
}

void drawWhirlwind(SDL_Renderer* renderer, const populous::Whirlwind& w, int tileSize, Uint32 now) {
    const int px = w.x * tileSize + tileSize / 2;
    const int py = w.y * tileSize + tileSize / 2;
    const int phase = static_cast<int>((now / 80u) % 4u);
    const int offset = (phase < 2) ? 2 : -2;

    SDL_Rect outer{w.x * tileSize + 2, w.y * tileSize + 2, tileSize - 4, tileSize - 4};
    SDL_SetRenderDrawColor(renderer, 56, 189, 248, 255);
    SDL_RenderDrawRect(renderer, &outer);

    SDL_Rect mid{px - 10 + offset, py - 10 - offset, 20, 20};
    SDL_SetRenderDrawColor(renderer, 186, 230, 253, 255);
    SDL_RenderDrawRect(renderer, &mid);

    SDL_Rect core{px - 4 - offset, py - 4 + offset, 8, 8};
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderFillRect(renderer, &core);
}

void drawSkyAndFireEffects(SDL_Renderer* renderer, const populous::SettlementSim& sim,
                           int tileSize, Uint32 now) {
    for (const auto& v : sim.volcanoes()) {
        const int jitter = static_cast<int>((now / 70u) % 3u) - 1;
        SDL_Rect plume{v.x * tileSize + 8 + jitter, v.y * tileSize - 6, tileSize - 16, 12};
        SDL_SetRenderDrawColor(renderer, 249, 115, 22, 255);
        SDL_RenderFillRect(renderer, &plume);
    }
    for (const auto& m : sim.meteorImpacts()) {
        const int pad = 4;
        SDL_Rect ring{
            (m.x - 1) * tileSize + pad,
            (m.y - 1) * tileSize + pad,
            tileSize * 3 - pad * 2,
            tileSize * 3 - pad * 2
        };
        SDL_SetRenderDrawColor(renderer, 249, 115, 22, 255);
        SDL_RenderDrawRect(renderer, &ring);
    }
    for (const auto& d : sim.fireDrops()) {
        SDL_Rect ember{d.x * tileSize + tileSize / 2 - 5, d.y * tileSize + tileSize / 2 - 5, 10, 10};
        SDL_SetRenderDrawColor(renderer, 239, 68, 68, 255);
        SDL_RenderFillRect(renderer, &ember);
        SDL_Rect core{d.x * tileSize + tileSize / 2 - 2, d.y * tileSize + tileSize / 2 - 2, 4, 4};
        SDL_SetRenderDrawColor(renderer, 253, 224, 71, 255);
        SDL_RenderFillRect(renderer, &core);
    }
    for (const auto& flash : sim.lightningFlashes()) {
        const int cx = flash.x * tileSize + tileSize / 2;
        const int cy = flash.y * tileSize + tileSize / 2;
        SDL_Rect boltV{cx - 2, flash.y * tileSize - 8, 4, tileSize + 12};
        SDL_Rect boltH{cx - 8, cy - 2, 16, 4};
        SDL_SetRenderDrawColor(renderer, 254, 240, 138, 255);
        SDL_RenderFillRect(renderer, &boltV);
        SDL_RenderFillRect(renderer, &boltH);
    }
}

void drawControllerDisconnectPrompt(SDL_Renderer* renderer,
                                    const populous::xbox::SafeRect& safeZone,
                                    Uint32 now) {
    const int boxW = std::min(460, safeZone.w);
    const int boxH = 120;
    const int boxX = safeZone.x + (safeZone.w - boxW) / 2;
    const int boxY = safeZone.y + (safeZone.h - boxH) / 2;

    SDL_Rect backdrop{boxX, boxY, boxW, boxH};
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 240);
    SDL_RenderFillRect(renderer, &backdrop);

    const bool pulse = ((now / 400u) % 2u) == 0u;
    SDL_SetRenderDrawColor(renderer, pulse ? 245 : 239, pulse ? 158 : 68, pulse ? 11 : 68, 255);
    SDL_RenderDrawRect(renderer, &backdrop);
    SDL_Rect innerBorder{boxX + 3, boxY + 3, boxW - 6, boxH - 6};
    SDL_RenderDrawRect(renderer, &innerBorder);

    // Controller glyph & alert bar inside TV safe-zone
    SDL_Rect padBody{boxX + 28, boxY + 38, 64, 38};
    SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
    SDL_RenderDrawRect(renderer, &padBody);
    SDL_Rect padCrossV{boxX + 42, boxY + 49, 6, 16};
    SDL_Rect padCrossH{boxX + 37, boxY + 54, 16, 6};
    SDL_RenderFillRect(renderer, &padCrossV);
    SDL_RenderFillRect(renderer, &padCrossH);

    SDL_Rect alertBar{boxX + 114, boxY + 38, boxW - 142, 14};
    SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
    SDL_RenderFillRect(renderer, &alertBar);
    SDL_Rect subBar{boxX + 114, boxY + 62, boxW - 180, 10};
    SDL_SetRenderDrawColor(renderer, 203, 213, 225, 255);
    SDL_RenderFillRect(renderer, &subBar);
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
    const populous::xbox::SafeRect safeZone = populous::xbox::TvSafeZone::titleSafeRect(1280, 720);

    std::string suspendSavePath = "suspend_state.bin";
    if (char* prefPath = SDL_GetPrefPath("PepperPancoast", "PopulousRedux")) {
        suspendSavePath = std::string(prefPath) + "suspend_state.bin";
        SDL_free(prefPath);
    }

    populous::TerrainMap terrain(kCols, kRows, 0);
    terrain.seedDefaultIsland();

    populous::SettlementSim settlements;
    settlements.seedInitialFollowers(terrain, 3);
    settlements.seedInitialWildmen(terrain, 4);
    settlements.seedEnemyOutpost(terrain);

    SDL_GameController* controller = openFirstController();
    populous::xbox::ControllerPromptState promptState;
    if (controller) {
        promptState.onControllerConnected();
    }

    int cx = kCols / 2;
    int cy = kRows / 2;
    bool showPlateaus = true;
    int simSpeedIndex = 1; // 0=Paused, 1=1x, 2=2x, 3=4x
    constexpr float kSpeedMultipliers[4] = {0.0f, 1.0f, 2.0f, 4.0f};
    bool running = true;

    {
        populous::xbox::SuspendSnapshot restored;
        if (populous::xbox::loadSnapshotFromFile(suspendSavePath, restored)) {
            terrain = std::move(restored.terrain);
            settlements = std::move(restored.settlements);
            cx = std::clamp(restored.cursorX, 0, kCols - 1);
            cy = std::clamp(restored.cursorY, 0, kRows - 1);
            simSpeedIndex = std::clamp(restored.simSpeedIndex, 0, 3);
            showPlateaus = restored.showPlateaus;
        }
    }

    auto saveSuspendState = [&]() {
        populous::xbox::SuspendSnapshot snap;
        snap.cursorX = cx;
        snap.cursorY = cy;
        snap.simSpeedIndex = simSpeedIndex;
        snap.showPlateaus = showPlateaus;
        snap.terrain = terrain;
        snap.settlements = settlements;
        populous::xbox::saveSnapshotToFile(suspendSavePath, snap);
    };

    Uint32 lastFrameTick = SDL_GetTicks();
    Uint32 lastTitleTick = lastFrameTick;
    Uint32 lastMoveTick = 0;
    Uint32 lastSculptTick = 0;
    bool prevRtHeld = false;
    bool prevLtHeld = false;
    bool lbHeld = false;
    bool lbChordUsed = false;
    bool rbHeld = false;
    bool rbChordUsed = false;

    while (running) {
        const Uint32 now = SDL_GetTicks();
        const float dt = std::min(0.05f, static_cast<float>(now - lastFrameTick) / 1000.0f);
        lastFrameTick = now;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                saveSuspendState();
                running = false;
            } else if (e.type == SDL_APP_WILLENTERBACKGROUND || e.type == SDL_APP_TERMINATING) {
                saveSuspendState();
            } else if (e.type == SDL_APP_DIDENTERFOREGROUND) {
                lastFrameTick = SDL_GetTicks();
            } else if (e.type == SDL_CONTROLLERDEVICEADDED) {
                if (!controller && SDL_IsGameController(e.cdevice.which)) {
                    controller = SDL_GameControllerOpen(e.cdevice.which);
                }
                if (controller) {
                    promptState.onControllerConnected();
                }
            } else if (e.type == SDL_CONTROLLERDEVICEREMOVED) {
                if (controller) {
                    SDL_Joystick* joy = SDL_GameControllerGetJoystick(controller);
                    if (joy && SDL_JoystickInstanceID(joy) == e.cdevice.which) {
                        SDL_GameControllerClose(controller);
                        controller = openFirstController();
                        promptState.onControllerDisconnected(controller != nullptr);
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
                        if (lbHeld) {
                            settlements.cycleMiracleBackward();
                            lbChordUsed = true;
                        } else if (rbHeld) {
                            settlements.castSelectedMiracle(terrain, cx, cy);
                            rbChordUsed = true;
                        } else {
                            settlements.placeMagnet(terrain, cx, cy);
                        }
                        break;
                    case SDL_CONTROLLER_BUTTON_B:
                        if (lbHeld) {
                            settlements.promoteStrongestFollowerToKnight(cx, cy);
                            lbChordUsed = true;
                        } else if (rbHeld) {
                            settlements.cycleMiracle();
                            rbChordUsed = true;
                        } else {
                            settlements.cycleTribeMode();
                        }
                        break;
                    case SDL_CONTROLLER_BUTTON_X:
                        if (lbHeld) {
                            settlements.upgradeCastleArrowTower(cx, cy);
                            lbChordUsed = true;
                        } else if (rbHeld) {
                            settlements.castMiracle(populous::MiracleType::Swamp, terrain, cx, cy);
                            rbChordUsed = true;
                        } else {
                            settlements.whistleFollowers(cx, cy);
                        }
                        break;
                    case SDL_CONTROLLER_BUTTON_Y:
                        if (lbHeld) {
                            settlements.upgradeCastleCatapult(cx, cy);
                            lbChordUsed = true;
                        } else if (rbHeld) {
                            settlements.castMiracle(populous::MiracleType::Earthquake, terrain, cx, cy);
                            rbChordUsed = true;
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
                        rbHeld = true;
                        rbChordUsed = false;
                        break;
                    case SDL_CONTROLLER_BUTTON_START:
                        terrain.setWaterline(0);
                        terrain.seedDefaultIsland();
                        settlements.reset();
                        settlements.seedInitialFollowers(terrain, 3);
                        settlements.seedInitialWildmen(terrain, 4);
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
                } else if (e.cbutton.button == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) {
                    if (rbHeld && !rbChordUsed) {
                        terrain.setWaterline(terrain.waterline() + 1);
                    }
                    rbHeld = false;
                    rbChordUsed = false;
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
                    case SDLK_n: settlements.cycleMiracle(); break;
                    case SDLK_g: case SDLK_RETURN: settlements.castSelectedMiracle(terrain, cx, cy); break;
                    case SDLK_x: settlements.whistleFollowers(cx, cy); break;
                    case SDLK_c: settlements.chargeNearestEnemyCastle(cx, cy); break;
                    case SDLK_1: settlements.upgradeCastleArrowTower(cx, cy); break;
                    case SDLK_2: settlements.upgradeCastleCatapult(cx, cy); break;
                    case SDLK_3: settlements.castMiracle(populous::MiracleType::Swamp, terrain, cx, cy); break;
                    case SDLK_4: settlements.castMiracle(populous::MiracleType::Earthquake, terrain, cx, cy); break;
                    case SDLK_5: settlements.castMiracle(populous::MiracleType::Flood, terrain, cx, cy); break;
                    case SDLK_6: settlements.castMiracle(populous::MiracleType::Whirlwind, terrain, cx, cy); break;
                    case SDLK_7: settlements.castMiracle(populous::MiracleType::Volcano, terrain, cx, cy); break;
                    case SDLK_8: settlements.castMiracle(populous::MiracleType::LightningStorm, terrain, cx, cy); break;
                    case SDLK_9: settlements.castMiracle(populous::MiracleType::MeteorStrike, terrain, cx, cy); break;
                    case SDLK_0: settlements.castMiracle(populous::MiracleType::FireRain, terrain, cx, cy); break;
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
                        settlements.seedInitialWildmen(terrain, 4);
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

        if (!promptState.shouldPauseSimulation()) {
            settlements.step(terrain, dt * kSpeedMultipliers[simSpeedIndex]);
        }

        if (now - lastTitleTick >= 250) {
            lastTitleTick = now;
            const auto st = settlements.stats();
            const auto sel = settlements.selectedMiracle();
            const float cd = settlements.miracleCooldown(sel);
            const float mps = settlements.manaPerSecond(terrain);
            char title[240];
            std::snprintf(
                title, sizeof(title),
                "Populous Redux | Mode:%s | Mir:%s(%.0f,%s%.1fs) | Pop:%d | Mana:%.0f(+%.1f/s) | CDx%.2f | %dx",
                populous::SettlementSim::tribeModeName(settlements.tribeMode()),
                populous::SettlementSim::miracleName(sel),
                populous::SettlementSim::miracleManaCost(sel),
                settlements.isMiracleReady(sel) ? "RDY " : "CD:",
                cd,
                st.totalPopulation, st.mana, mps, st.cooldownMultiplier,
                static_cast<int>(kSpeedMultipliers[simSpeedIndex]));
            SDL_SetWindowTitle(window, title);
        }

        SDL_SetRenderDrawColor(renderer, 11, 30, 45, 255);
        SDL_RenderClear(renderer);

        for (int y = 0; y < kRows; ++y) {
            for (int x = 0; x < kCols; ++x) {
                const int h = terrain.heightAt(x, y);
                const bool lava = terrain.isLava(x, y);
                const bool fertile = terrain.isFertile(x, y);
                SDL_Rect tile{x * kTileSize, y * kTileSize, kTileSize - 1, kTileSize - 1};
                setTileColor(renderer, h, terrain.waterline(), lava, fertile);
                SDL_RenderFillRect(renderer, &tile);
                if (lava || fertile) {
                    drawTerrainFeature(renderer, x, y, kTileSize, lava, fertile, now);
                }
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

        for (const auto& s : settlements.swamps()) {
            drawSwampTrap(renderer, s, kTileSize);
        }
        for (const auto& b : settlements.buildings()) {
            drawBuilding(renderer, b, kTileSize);
        }
        drawPapalMagnet(renderer, settlements.magnet(), kTileSize);
        for (const auto& f : settlements.followers()) {
            drawFollower(renderer, f, kTileSize);
        }
        for (const auto& w : settlements.whirlwinds()) {
            drawWhirlwind(renderer, w, kTileSize, now);
        }
        drawSkyAndFireEffects(renderer, settlements, kTileSize, now);

        // Mana bar & Miracle readiness HUD (top-left, anchored inside 10-foot TV safe-zone)
        {
            const int hudX = safeZone.x;
            const int hudY = safeZone.y;
            const int manaW = static_cast<int>(
                (200.0f * settlements.mana()) / populous::SettlementSim::kMaxMana);
            SDL_Rect manaBg{hudX, hudY, 204, 12};
            SDL_SetRenderDrawColor(renderer, 15, 23, 42, 220);
            SDL_RenderFillRect(renderer, &manaBg);
            SDL_Rect manaFill{hudX + 2, hudY + 2, std::clamp(manaW, 0, 200), 8};
            SDL_SetRenderDrawColor(renderer, 168, 85, 247, 255);
            SDL_RenderFillRect(renderer, &manaFill);

            const auto sel = settlements.selectedMiracle();
            const float baseCd = std::max(0.01f, populous::SettlementSim::miracleBaseCooldown(sel));
            const float curCd = settlements.miracleCooldown(sel);
            const float readyFrac = std::clamp(1.0f - (curCd / baseCd), 0.0f, 1.0f);
            SDL_Rect cdBg{hudX + 212, hudY, 84, 12};
            SDL_SetRenderDrawColor(renderer, 15, 23, 42, 220);
            SDL_RenderFillRect(renderer, &cdBg);
            SDL_Rect cdFill{hudX + 214, hudY + 2, static_cast<int>(80.0f * readyFrac), 8};
            if (settlements.isMiracleReady(sel)) {
                SDL_SetRenderDrawColor(renderer, 34, 197, 94, 255);
            } else if (curCd > 0.0f) {
                SDL_SetRenderDrawColor(renderer, 251, 191, 36, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 239, 68, 68, 255);
            }
            SDL_RenderFillRect(renderer, &cdFill);

            SDL_Rect catBadge{hudX + 300, hudY, 12, 12};
            switch (populous::SettlementSim::miracleCategory(sel)) {
                case populous::MiracleCategory::EarthNature:
                    SDL_SetRenderDrawColor(renderer, 34, 197, 94, 255);
                    break;
                case populous::MiracleCategory::FireSky:
                    SDL_SetRenderDrawColor(renderer, 249, 115, 22, 255);
                    break;
                case populous::MiracleCategory::Blessing:
                    SDL_SetRenderDrawColor(renderer, 56, 189, 248, 255);
                    break;
            }
            SDL_RenderFillRect(renderer, &catBadge);
        }

        if (promptState.disconnectPromptActive()) {
            drawControllerDisconnectPrompt(renderer, safeZone, now);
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
