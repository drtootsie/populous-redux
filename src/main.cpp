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

#include "achievements.hpp"
#include "audio_sfx.hpp"
#include "game_feel.hpp"
#include "settlement_sim.hpp"
#include "terrain_sim.hpp"
#include "toast_renderer.hpp"
#include "ui_overlay.hpp"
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

void drawEarthNatureEffects(SDL_Renderer* renderer, const populous::SettlementSim& sim,
                            int tileSize, int mapW, int mapH, Uint32 now) {
    for (const auto& t : sim.earthquakeTremors()) {
        const int jitter = static_cast<int>((now / 45u) % 3u) - 1;
        const int r = populous::SettlementSim::kEarthquakeRadius;
        SDL_Rect outer{
            (t.x - r) * tileSize + 2 + jitter,
            (t.y - r) * tileSize + 2 - jitter,
            (r * 2 + 1) * tileSize - 4,
            (r * 2 + 1) * tileSize - 4
        };
        SDL_SetRenderDrawColor(renderer, 217, 119, 6, 255);
        SDL_RenderDrawRect(renderer, &outer);

        SDL_Rect inner{
            (t.x - 1) * tileSize + 4 - jitter,
            (t.y - 1) * tileSize + 4 + jitter,
            tileSize * 3 - 8,
            tileSize * 3 - 8
        };
        SDL_SetRenderDrawColor(renderer, 251, 191, 36, 255);
        SDL_RenderDrawRect(renderer, &inner);
    }

    for (const auto& surge : sim.floodSurges()) {
        const int crest = static_cast<int>((now / 90u) % 4u);
        const float ratio = std::clamp(
            surge.remainingDuration / populous::SettlementSim::kFloodSurgeDuration, 0.0f, 1.0f);
        const Uint8 washAlpha = static_cast<Uint8>(ratio * 64.0f);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_Rect wash{0, 0, mapW * tileSize, mapH * tileSize};
        SDL_SetRenderDrawColor(renderer, 14, 165, 233, washAlpha);
        SDL_RenderFillRect(renderer, &wash);
        SDL_Rect border{crest * 2, crest * 2, mapW * tileSize - crest * 4, mapH * tileSize - crest * 4};
        SDL_SetRenderDrawColor(renderer, 125, 211, 252, 220);
        SDL_RenderDrawRect(renderer, &border);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }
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

populous::SfxId sfxForMiracle(populous::MiracleType m) noexcept {
    switch (m) {
        case populous::MiracleType::LightningStorm:
        case populous::MiracleType::Earthquake:
        case populous::MiracleType::Volcano:
        case populous::MiracleType::MeteorStrike:
        case populous::MiracleType::FireRain:
            return populous::SfxId::Thunder;
        case populous::MiracleType::FertileLand:
        case populous::MiracleType::ShieldAura:
        case populous::MiracleType::ConvertWildmen:
        case populous::MiracleType::SpeedMarch:
            return populous::SfxId::Prayer;
        case populous::MiracleType::Swamp:
        case populous::MiracleType::Flood:
        case populous::MiracleType::Whirlwind:
            return populous::SfxId::MiracleCast;
    }
    return populous::SfxId::MiracleCast;
}

void resetWorld(populous::TerrainMap& terrain, populous::SettlementSim& settlements) {
    terrain.setWaterline(0);
    terrain.seedDefaultIsland();
    settlements.reset();
    settlements.seedInitialFollowers(terrain, 3);
    settlements.seedInitialWildmen(terrain, 4);
    settlements.seedEnemyOutpost(terrain);
}

bool castWithSfx(populous::SettlementSim& sim, populous::MiracleType m,
                 populous::TerrainMap& terrain, int cx, int cy,
                 populous::AudioSfxEngine& sfx) {
    if (sim.castMiracle(m, terrain, cx, cy)) {
        sfx.play(sfxForMiracle(m));
        return true;
    }
    return false;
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
    constexpr int kLogicalW = 1280;
    constexpr int kLogicalH = 720;
    constexpr int kTriggerThreshold = 16000;
    constexpr Uint32 kSculptRepeatMs = 140;
    constexpr Uint32 kMenuRepeatMs = 170;
    const populous::xbox::SafeRect safeZone = populous::xbox::TvSafeZone::titleSafeRect(1280, 720);

    std::string suspendSavePath = "suspend_state.bin";
    if (char* prefPath = SDL_GetPrefPath("PepperPancoast", "PopulousRedux")) {
        suspendSavePath = std::string(prefPath) + "suspend_state.bin";
        SDL_free(prefPath);
    }

    populous::AudioSfxEngine sfx;
    sfx.init();

    populous::TerrainMap terrain(kCols, kRows, 0);
    populous::SettlementSim settlements;
    resetWorld(terrain, settlements);

    std::string prefFilePath;
    if (char* prefDir = SDL_GetPrefPath("PopulousRedux", "populous_redux")) {
        prefFilePath = std::string(prefDir) + "achievements.json";
        SDL_free(prefDir);
    }
    populous::AchievementStore achievements(prefFilePath);
    achievements.load();
    populous::ToastBannerQueue toastQueue;

    int sculptCount = achievements.persistedSculptCount();
    int miraclesCast = achievements.persistedMiraclesCast();
    int volcanoesCast = achievements.persistedVolcanoesCast();

    SDL_GameController* controller = openFirstController();
    populous::xbox::ControllerPromptState promptState;
    if (controller) {
        promptState.onControllerConnected();
    }

    auto recordMiracle = [&](bool cast, populous::MiracleType type) {
        if (!cast) return;
        ++miraclesCast;
        if (type == populous::MiracleType::Volcano) {
            ++volcanoesCast;
        }
        if (controller) {
            if (type == populous::MiracleType::Earthquake) {
                SDL_GameControllerRumble(controller, 0xA000, 0xE000, 260);
            } else if (type == populous::MiracleType::Flood || type == populous::MiracleType::Whirlwind) {
                SDL_GameControllerRumble(controller, 0x6000, 0x9000, 180);
            }
        }
    };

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

    populous::ControlConfig config;
    populous::GameScreen screen = populous::GameScreen::Title;
    populous::MiracleRadialState radial;
    int titleIndex = 0;
    int pauseIndex = 0;

    Uint32 lastFrameTick = SDL_GetTicks();
    Uint32 lastTitleTick = lastFrameTick;
    Uint32 lastMoveTick = 0;
    Uint32 lastMenuMoveTick = 0;
    Uint32 lastSculptTick = 0;
    bool prevRtHeld = false;
    bool prevLtHeld = false;
    bool lbHeld = false;
    bool lbChordUsed = false;
    bool rbHeld = false;
    bool rbChordUsed = false;

    auto adjustTitleSetting = [&](int delta) {
        switch (static_cast<populous::TitleMenuItem>(titleIndex)) {
            case populous::TitleMenuItem::Deadzone:
                config.adjustDeadzone(delta);
                sfx.play(populous::SfxId::MenuMove);
                break;
            case populous::TitleMenuItem::PanSpeed:
                config.adjustPanRepeatMs(delta);
                sfx.play(populous::SfxId::MenuMove);
                break;
            case populous::TitleMenuItem::SafeZone:
                config.adjustSafeZone(delta);
                sfx.play(populous::SfxId::MenuMove);
                break;
            case populous::TitleMenuItem::Audio:
                config.sfxMuted = !config.sfxMuted;
                sfx.setMuted(config.sfxMuted);
                sfx.play(populous::SfxId::MenuMove);
                break;
            default:
                break;
        }
    };

    auto confirmTitleItem = [&]() {
        sfx.play(populous::SfxId::MenuConfirm);
        switch (static_cast<populous::TitleMenuItem>(titleIndex)) {
            case populous::TitleMenuItem::Play:
                screen = populous::GameScreen::Playing;
                break;
            case populous::TitleMenuItem::Audio:
                config.sfxMuted = !config.sfxMuted;
                sfx.setMuted(config.sfxMuted);
                break;
            case populous::TitleMenuItem::Quit:
                running = false;
                break;
            default:
                break;
        }
    };

    auto adjustPauseSetting = [&](int delta) {
        switch (static_cast<populous::PauseMenuItem>(pauseIndex)) {
            case populous::PauseMenuItem::SimSpeed:
                simSpeedIndex = (simSpeedIndex + delta + 4) % 4;
                sfx.play(populous::SfxId::MenuMove);
                break;
            case populous::PauseMenuItem::Deadzone:
                config.adjustDeadzone(delta);
                sfx.play(populous::SfxId::MenuMove);
                break;
            case populous::PauseMenuItem::PanSpeed:
                config.adjustPanRepeatMs(delta);
                sfx.play(populous::SfxId::MenuMove);
                break;
            case populous::PauseMenuItem::SafeZone:
                config.adjustSafeZone(delta);
                sfx.play(populous::SfxId::MenuMove);
                break;
            case populous::PauseMenuItem::Audio:
                config.sfxMuted = !config.sfxMuted;
                sfx.setMuted(config.sfxMuted);
                sfx.play(populous::SfxId::MenuMove);
                break;
            default:
                break;
        }
    };

    auto confirmPauseItem = [&]() {
        sfx.play(populous::SfxId::MenuConfirm);
        switch (static_cast<populous::PauseMenuItem>(pauseIndex)) {
            case populous::PauseMenuItem::Resume:
                screen = populous::GameScreen::Playing;
                break;
            case populous::PauseMenuItem::RestartWorld:
                resetWorld(terrain, settlements);
                screen = populous::GameScreen::Playing;
                break;
            case populous::PauseMenuItem::SimSpeed:
                simSpeedIndex = (simSpeedIndex + 1) % 4;
                break;
            case populous::PauseMenuItem::Audio:
                config.sfxMuted = !config.sfxMuted;
                sfx.setMuted(config.sfxMuted);
                break;
            case populous::PauseMenuItem::TitleScreen:
                screen = populous::GameScreen::Title;
                break;
            default:
                break;
        }
    };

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
                if (screen == populous::GameScreen::Title) {
                    constexpr int kTitleCount = static_cast<int>(populous::TitleMenuItem::Count);
                    switch (e.cbutton.button) {
                        case SDL_CONTROLLER_BUTTON_DPAD_UP:
                            titleIndex = (titleIndex - 1 + kTitleCount) % kTitleCount;
                            sfx.play(populous::SfxId::MenuMove);
                            lastMenuMoveTick = now;
                            break;
                        case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                            titleIndex = (titleIndex + 1) % kTitleCount;
                            sfx.play(populous::SfxId::MenuMove);
                            lastMenuMoveTick = now;
                            break;
                        case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                            adjustTitleSetting(-1);
                            lastMenuMoveTick = now;
                            break;
                        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                            adjustTitleSetting(1);
                            lastMenuMoveTick = now;
                            break;
                        case SDL_CONTROLLER_BUTTON_A:
                        case SDL_CONTROLLER_BUTTON_START:
                            confirmTitleItem();
                            break;
                        default:
                            break;
                    }
                } else if (screen == populous::GameScreen::Pause) {
                    constexpr int kPauseCount = static_cast<int>(populous::PauseMenuItem::Count);
                    switch (e.cbutton.button) {
                        case SDL_CONTROLLER_BUTTON_DPAD_UP:
                            pauseIndex = (pauseIndex - 1 + kPauseCount) % kPauseCount;
                            sfx.play(populous::SfxId::MenuMove);
                            lastMenuMoveTick = now;
                            break;
                        case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                            pauseIndex = (pauseIndex + 1) % kPauseCount;
                            sfx.play(populous::SfxId::MenuMove);
                            lastMenuMoveTick = now;
                            break;
                        case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                            adjustPauseSetting(-1);
                            lastMenuMoveTick = now;
                            break;
                        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                            adjustPauseSetting(1);
                            lastMenuMoveTick = now;
                            break;
                        case SDL_CONTROLLER_BUTTON_A:
                            confirmPauseItem();
                            break;
                        case SDL_CONTROLLER_BUTTON_B:
                        case SDL_CONTROLLER_BUTTON_START:
                            sfx.play(populous::SfxId::MenuConfirm);
                            screen = populous::GameScreen::Playing;
                            break;
                        default:
                            break;
                    }
                } else if (screen == populous::GameScreen::MiracleRadial) {
                    switch (e.cbutton.button) {
                        case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                        case SDL_CONTROLLER_BUTTON_DPAD_UP:
                        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                            radial.cycle(-1);
                            sfx.play(populous::SfxId::MenuMove);
                            break;
                        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                        case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                            radial.cycle(1);
                            sfx.play(populous::SfxId::MenuMove);
                            break;
                        case SDL_CONTROLLER_BUTTON_A:
                            settlements.setSelectedMiracle(radial.highlightedMiracle());
                            sfx.play(populous::SfxId::MenuConfirm);
                            radial.openedByStick = false;
                            screen = populous::GameScreen::Playing;
                            break;
                        case SDL_CONTROLLER_BUTTON_B:
                        case SDL_CONTROLLER_BUTTON_START:
                            sfx.play(populous::SfxId::MenuMove);
                            radial.openedByStick = false;
                            screen = populous::GameScreen::Playing;
                            break;
                        default:
                            break;
                    }
                } else {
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
                                sfx.play(populous::SfxId::MenuMove);
                                lbChordUsed = true;
                            } else if (rbHeld) {
                                const auto sel = settlements.selectedMiracle();
                                recordMiracle(castWithSfx(settlements, sel, terrain, cx, cy, sfx), sel);
                                rbChordUsed = true;
                            } else {
                                settlements.placeMagnet(terrain, cx, cy);
                                sfx.play(populous::SfxId::Prayer);
                            }
                            break;
                        case SDL_CONTROLLER_BUTTON_B:
                            if (lbHeld) {
                                if (settlements.promoteStrongestFollowerToKnight(cx, cy)) {
                                    sfx.play(populous::SfxId::Prayer);
                                }
                                lbChordUsed = true;
                            } else if (rbHeld) {
                                settlements.cycleMiracle();
                                sfx.play(populous::SfxId::MenuMove);
                                rbChordUsed = true;
                            } else {
                                settlements.cycleTribeMode();
                                sfx.play(populous::SfxId::MenuMove);
                            }
                            break;
                        case SDL_CONTROLLER_BUTTON_X:
                            if (lbHeld) {
                                settlements.upgradeCastleArrowTower(cx, cy);
                                lbChordUsed = true;
                            } else if (rbHeld) {
                                recordMiracle(
                                    castWithSfx(settlements, populous::MiracleType::Swamp, terrain, cx, cy, sfx),
                                    populous::MiracleType::Swamp);
                                rbChordUsed = true;
                            } else {
                                settlements.whistleFollowers(cx, cy);
                                sfx.play(populous::SfxId::Prayer);
                            }
                            break;
                        case SDL_CONTROLLER_BUTTON_Y:
                            if (lbHeld) {
                                settlements.upgradeCastleCatapult(cx, cy);
                                lbChordUsed = true;
                            } else if (rbHeld) {
                                recordMiracle(
                                    castWithSfx(settlements, populous::MiracleType::Earthquake, terrain, cx, cy, sfx),
                                    populous::MiracleType::Earthquake);
                                rbChordUsed = true;
                            } else {
                                settlements.chargeNearestEnemyCastle(cx, cy);
                                sfx.play(populous::SfxId::Prayer);
                            }
                            break;
                        case SDL_CONTROLLER_BUTTON_BACK:
                            simSpeedIndex = (simSpeedIndex + 1) % 4;
                            sfx.play(populous::SfxId::MenuMove);
                            break;
                        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                            lbHeld = true;
                            lbChordUsed = false;
                            if (rbHeld) {
                                radial.syncFromMiracle(settlements.selectedMiracle());
                                radial.openedByStick = false;
                                screen = populous::GameScreen::MiracleRadial;
                                lbChordUsed = true;
                                rbChordUsed = true;
                                sfx.play(populous::SfxId::MenuConfirm);
                            }
                            break;
                        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                            rbHeld = true;
                            rbChordUsed = false;
                            if (lbHeld) {
                                radial.syncFromMiracle(settlements.selectedMiracle());
                                radial.openedByStick = false;
                                screen = populous::GameScreen::MiracleRadial;
                                lbChordUsed = true;
                                rbChordUsed = true;
                                sfx.play(populous::SfxId::MenuConfirm);
                            }
                            break;
                        case SDL_CONTROLLER_BUTTON_START:
                            pauseIndex = 0;
                            screen = populous::GameScreen::Pause;
                            sfx.play(populous::SfxId::MenuConfirm);
                            break;
                        default:
                            break;
                    }
                }
            } else if (e.type == SDL_CONTROLLERBUTTONUP) {
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_LEFTSHOULDER) {
                    if (screen == populous::GameScreen::Playing && lbHeld && !lbChordUsed) {
                        terrain.setWaterline(terrain.waterline() - 1);
                    }
                    lbHeld = false;
                    lbChordUsed = false;
                } else if (e.cbutton.button == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) {
                    if (screen == populous::GameScreen::Playing && rbHeld && !rbChordUsed) {
                        terrain.setWaterline(terrain.waterline() + 1);
                    }
                    rbHeld = false;
                    rbChordUsed = false;
                }
            } else if (e.type == SDL_KEYDOWN) {
                if (screen == populous::GameScreen::Title) {
                    constexpr int kTitleCount = static_cast<int>(populous::TitleMenuItem::Count);
                    switch (e.key.keysym.sym) {
                        case SDLK_ESCAPE: running = false; break;
                        case SDLK_w: case SDLK_UP:
                            titleIndex = (titleIndex - 1 + kTitleCount) % kTitleCount;
                            sfx.play(populous::SfxId::MenuMove);
                            break;
                        case SDLK_s: case SDLK_DOWN:
                            titleIndex = (titleIndex + 1) % kTitleCount;
                            sfx.play(populous::SfxId::MenuMove);
                            break;
                        case SDLK_a: case SDLK_LEFT:
                            adjustTitleSetting(-1);
                            break;
                        case SDLK_d: case SDLK_RIGHT:
                            adjustTitleSetting(1);
                            break;
                        case SDLK_RETURN: case SDLK_SPACE:
                            confirmTitleItem();
                            break;
                        default: break;
                    }
                } else if (screen == populous::GameScreen::Pause) {
                    constexpr int kPauseCount = static_cast<int>(populous::PauseMenuItem::Count);
                    switch (e.key.keysym.sym) {
                        case SDLK_ESCAPE:
                            sfx.play(populous::SfxId::MenuConfirm);
                            screen = populous::GameScreen::Playing;
                            break;
                        case SDLK_w: case SDLK_UP:
                            pauseIndex = (pauseIndex - 1 + kPauseCount) % kPauseCount;
                            sfx.play(populous::SfxId::MenuMove);
                            break;
                        case SDLK_s: case SDLK_DOWN:
                            pauseIndex = (pauseIndex + 1) % kPauseCount;
                            sfx.play(populous::SfxId::MenuMove);
                            break;
                        case SDLK_a: case SDLK_LEFT:
                            adjustPauseSetting(-1);
                            break;
                        case SDLK_d: case SDLK_RIGHT:
                            adjustPauseSetting(1);
                            break;
                        case SDLK_RETURN: case SDLK_SPACE:
                            confirmPauseItem();
                            break;
                        default: break;
                    }
                } else if (screen == populous::GameScreen::MiracleRadial) {
                    switch (e.key.keysym.sym) {
                        case SDLK_ESCAPE: case SDLK_b: case SDLK_F2:
                            sfx.play(populous::SfxId::MenuMove);
                            radial.openedByStick = false;
                            screen = populous::GameScreen::Playing;
                            break;
                        case SDLK_a: case SDLK_LEFT: case SDLK_w: case SDLK_UP:
                            radial.cycle(-1);
                            sfx.play(populous::SfxId::MenuMove);
                            break;
                        case SDLK_d: case SDLK_RIGHT: case SDLK_s: case SDLK_DOWN:
                            radial.cycle(1);
                            sfx.play(populous::SfxId::MenuMove);
                            break;
                        case SDLK_RETURN: case SDLK_SPACE:
                            settlements.setSelectedMiracle(radial.highlightedMiracle());
                            sfx.play(populous::SfxId::MenuConfirm);
                            radial.openedByStick = false;
                            screen = populous::GameScreen::Playing;
                            break;
                        default: break;
                    }
                } else {
                    switch (e.key.keysym.sym) {
                        case SDLK_ESCAPE:
                            pauseIndex = 0;
                            screen = populous::GameScreen::Pause;
                            sfx.play(populous::SfxId::MenuConfirm);
                            break;
                        case SDLK_b: case SDLK_F2:
                            radial.syncFromMiracle(settlements.selectedMiracle());
                            radial.openedByStick = false;
                            screen = populous::GameScreen::MiracleRadial;
                            sfx.play(populous::SfxId::MenuConfirm);
                            break;
                        case SDLK_w: case SDLK_UP: if (cy > 0) --cy; break;
                        case SDLK_s: case SDLK_DOWN: if (cy < kRows - 1) ++cy; break;
                        case SDLK_a: case SDLK_LEFT: if (cx > 0) --cx; break;
                        case SDLK_d: case SDLK_RIGHT: if (cx < kCols - 1) ++cx; break;
                        case SDLK_e:
                            if (terrain.raiseAt(cx, cy)) {
                                sfx.play(populous::SfxId::TerrainRaise);
                                ++sculptCount;
                            }
                            break;
                        case SDLK_q:
                            if (terrain.lowerAt(cx, cy)) {
                                sfx.play(populous::SfxId::TerrainLower);
                                ++sculptCount;
                            }
                            break;
                        case SDLK_SPACE:
                            settlements.placeMagnet(terrain, cx, cy);
                            sfx.play(populous::SfxId::Prayer);
                            break;
                        case SDLK_m:
                            settlements.cycleTribeMode();
                            sfx.play(populous::SfxId::MenuMove);
                            break;
                        case SDLK_n:
                            settlements.cycleMiracle();
                            sfx.play(populous::SfxId::MenuMove);
                            break;
                        case SDLK_g: case SDLK_RETURN: {
                            const auto sel = settlements.selectedMiracle();
                            recordMiracle(castWithSfx(settlements, sel, terrain, cx, cy, sfx), sel);
                            break;
                        }
                        case SDLK_x:
                            settlements.whistleFollowers(cx, cy);
                            sfx.play(populous::SfxId::Prayer);
                            break;
                        case SDLK_c:
                            settlements.chargeNearestEnemyCastle(cx, cy);
                            sfx.play(populous::SfxId::Prayer);
                            break;
                        case SDLK_1: settlements.upgradeCastleArrowTower(cx, cy); break;
                        case SDLK_2: settlements.upgradeCastleCatapult(cx, cy); break;
                        case SDLK_3: recordMiracle(castWithSfx(settlements, populous::MiracleType::Swamp, terrain, cx, cy, sfx), populous::MiracleType::Swamp); break;
                        case SDLK_4: recordMiracle(castWithSfx(settlements, populous::MiracleType::Earthquake, terrain, cx, cy, sfx), populous::MiracleType::Earthquake); break;
                        case SDLK_5: recordMiracle(castWithSfx(settlements, populous::MiracleType::Flood, terrain, cx, cy, sfx), populous::MiracleType::Flood); break;
                        case SDLK_6: recordMiracle(castWithSfx(settlements, populous::MiracleType::Whirlwind, terrain, cx, cy, sfx), populous::MiracleType::Whirlwind); break;
                        case SDLK_7: recordMiracle(castWithSfx(settlements, populous::MiracleType::Volcano, terrain, cx, cy, sfx), populous::MiracleType::Volcano); break;
                        case SDLK_8: recordMiracle(castWithSfx(settlements, populous::MiracleType::LightningStorm, terrain, cx, cy, sfx), populous::MiracleType::LightningStorm); break;
                        case SDLK_9: recordMiracle(castWithSfx(settlements, populous::MiracleType::MeteorStrike, terrain, cx, cy, sfx), populous::MiracleType::MeteorStrike); break;
                        case SDLK_0: recordMiracle(castWithSfx(settlements, populous::MiracleType::FireRain, terrain, cx, cy, sfx), populous::MiracleType::FireRain); break;
                        case SDLK_k:
                            if (settlements.promoteStrongestFollowerToKnight(cx, cy)) {
                                sfx.play(populous::SfxId::Prayer);
                            }
                            break;
                        case SDLK_z:
                            if (settlements.triggerArmageddon(terrain)) {
                                sfx.play(populous::SfxId::Prayer);
                            }
                            break;
                        case SDLK_TAB:
                            simSpeedIndex = (simSpeedIndex + 1) % 4;
                            sfx.play(populous::SfxId::MenuMove);
                            break;
                        case SDLK_f: terrain.erodeCoast(1); break;
                        case SDLK_p: showPlateaus = !showPlateaus; break;
                        case SDLK_LEFTBRACKET: terrain.setWaterline(terrain.waterline() - 1); break;
                        case SDLK_RIGHTBRACKET: terrain.setWaterline(terrain.waterline() + 1); break;
                        case SDLK_r:
                            resetWorld(terrain, settlements);
                            sfx.play(populous::SfxId::MenuConfirm);
                            break;
                        default: break;
                    }
                }
            }
        }

        if (controller) {
            const Sint16 lx = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX);
            const Sint16 ly = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY);
            const auto leftStick = populous::applyRadialDeadzone(lx, ly, config.stickDeadzone);

            const Sint16 rx = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_RIGHTX);
            const Sint16 ry = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_RIGHTY);
            const auto rightStick = populous::applyRadialDeadzone(rx, ry, config.stickDeadzone);

            if (screen == populous::GameScreen::Title || screen == populous::GameScreen::Pause) {
                if ((leftStick.dirY != 0 || leftStick.dirX != 0) && (now - lastMenuMoveTick >= kMenuRepeatMs)) {
                    if (screen == populous::GameScreen::Title) {
                        constexpr int kTitleCount = static_cast<int>(populous::TitleMenuItem::Count);
                        if (leftStick.dirY != 0) {
                            titleIndex = (titleIndex + leftStick.dirY + kTitleCount) % kTitleCount;
                            sfx.play(populous::SfxId::MenuMove);
                        } else if (leftStick.dirX != 0) {
                            adjustTitleSetting(leftStick.dirX);
                        }
                    } else {
                        constexpr int kPauseCount = static_cast<int>(populous::PauseMenuItem::Count);
                        if (leftStick.dirY != 0) {
                            pauseIndex = (pauseIndex + leftStick.dirY + kPauseCount) % kPauseCount;
                            sfx.play(populous::SfxId::MenuMove);
                        } else if (leftStick.dirX != 0) {
                            adjustPauseSetting(leftStick.dirX);
                        }
                    }
                    lastMenuMoveTick = now;
                }
            } else if (screen == populous::GameScreen::MiracleRadial) {
                if (rightStick.magnitude > 0.25f) {
                    const int prev = radial.highlightedIndex;
                    radial.selectFromStick(rightStick.x, rightStick.y, 0.25f);
                    if (radial.highlightedIndex != prev) {
                        sfx.play(populous::SfxId::MenuMove);
                    }
                } else if (radial.openedByStick) {
                    settlements.setSelectedMiracle(radial.highlightedMiracle());
                    sfx.play(populous::SfxId::MenuConfirm);
                    radial.openedByStick = false;
                    screen = populous::GameScreen::Playing;
                }
            } else {
                if (rightStick.magnitude > 0.35f) {
                    radial.syncFromMiracle(settlements.selectedMiracle());
                    radial.selectFromStick(rightStick.x, rightStick.y, 0.25f);
                    radial.openedByStick = true;
                    screen = populous::GameScreen::MiracleRadial;
                    sfx.play(populous::SfxId::MenuMove);
                }

                const bool dpadUp = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_UP) != 0;
                const bool dpadDown = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_DOWN) != 0;
                const bool dpadLeft = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_LEFT) != 0;
                const bool dpadRight = SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) != 0;

                const int moveX = dpadRight ? 1 : (dpadLeft ? -1 : leftStick.dirX);
                const int moveY = dpadDown ? 1 : (dpadUp ? -1 : leftStick.dirY);
                const float panMag = (dpadUp || dpadDown || dpadLeft || dpadRight) ? 1.0f : leftStick.magnitude;
                const Uint32 panInterval = populous::computePanIntervalMs(config, panMag);

                if ((moveX != 0 || moveY != 0) && (now - lastMoveTick >= panInterval)) {
                    cx = std::clamp(cx + moveX, 0, kCols - 1);
                    cy = std::clamp(cy + moveY, 0, kRows - 1);
                    lastMoveTick = now;
                }

                const Sint16 rt = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
                const Sint16 lt = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT);
                const bool rtHeld = rt > kTriggerThreshold;
                const bool ltHeld = lt > kTriggerThreshold;

                if (rtHeld && (!prevRtHeld || (now - lastSculptTick >= kSculptRepeatMs))) {
                    if (terrain.raiseAt(cx, cy)) {
                        sfx.play(populous::SfxId::TerrainRaise);
                        ++sculptCount;
                    }
                    lastSculptTick = now;
                } else if (ltHeld && (!prevLtHeld || (now - lastSculptTick >= kSculptRepeatMs))) {
                    if (terrain.lowerAt(cx, cy)) {
                        sfx.play(populous::SfxId::TerrainLower);
                        ++sculptCount;
                    }
                    lastSculptTick = now;
                }
                prevRtHeld = rtHeld;
                prevLtHeld = ltHeld;
            }
        }

        if (screen == populous::GameScreen::Playing && !promptState.shouldPauseSimulation()) {
            settlements.step(terrain, dt * kSpeedMultipliers[simSpeedIndex]);
        }

        {
            const auto st = settlements.stats();
            const populous::AchievementContext actx{
                sculptCount,
                miraclesCast,
                volcanoesCast,
                st.castles,
                st.knights
            };
            const auto newlyUnlocked = achievements.evaluate(actx);
            if (!newlyUnlocked.empty()) {
                for (const auto& def : newlyUnlocked) {
                    toastQueue.push(def.title, def.description);
                }
                achievements.save();
            }
            toastQueue.update(dt);
        }

        if (now - lastTitleTick >= 250) {
            lastTitleTick = now;
            const auto st = settlements.stats();
            const auto sel = settlements.selectedMiracle();
            const float cd = settlements.miracleCooldown(sel);
            const float mps = settlements.manaPerSecond(terrain);
            const char* armTag = "";
            if (st.armageddonActive) {
                armTag = " | ARMAGEDDON";
            } else if (st.armageddonOutcome != populous::ArmageddonOutcome::None) {
                armTag = (st.armageddonOutcome == populous::ArmageddonOutcome::PlayerVictory)
                    ? " | VICTORY"
                    : (st.armageddonOutcome == populous::ArmageddonOutcome::EnemyVictory)
                        ? " | DEFEAT"
                        : " | DRAW";
            }
            char title[256];
            std::snprintf(
                title, sizeof(title),
                "Populous Redux | Mode:%s | Mir:%s(%.0f,%s%.1fs) | Pop:%d | Mana:%.0f(+%.1f/s) | CDx%.2f | %dx%s",
                populous::SettlementSim::tribeModeName(settlements.tribeMode()),
                populous::SettlementSim::miracleName(sel),
                populous::SettlementSim::miracleManaCost(sel),
                settlements.isMiracleReady(sel) ? "RDY " : "CD:",
                cd,
                st.totalPopulation, st.mana, mps, st.cooldownMultiplier,
                static_cast<int>(kSpeedMultipliers[simSpeedIndex]),
                armTag);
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
        if (settlements.isArmageddonActive()) {
            const int acx = settlements.armageddonCenterX();
            const int acy = settlements.armageddonCenterY();
            const int pulse = ((now / 150) % 2 == 0) ? 2 : 0;
            SDL_Rect beacon{
                acx * kTileSize + 2 - pulse,
                acy * kTileSize + 2 - pulse,
                kTileSize - 5 + pulse * 2,
                kTileSize - 5 + pulse * 2
            };
            SDL_SetRenderDrawColor(renderer, 239, 68, 68, 255);
            SDL_RenderDrawRect(renderer, &beacon);
        }
        for (const auto& f : settlements.followers()) {
            drawFollower(renderer, f, kTileSize);
        }
        for (const auto& w : settlements.whirlwinds()) {
            drawWhirlwind(renderer, w, kTileSize, now);
        }
        drawEarthNatureEffects(renderer, settlements, kTileSize, kCols, kRows, now);
        drawSkyAndFireEffects(renderer, settlements, kTileSize, now);

        if (promptState.disconnectPromptActive()) {
            drawControllerDisconnectPrompt(renderer, safeZone, now);
        }
        SDL_Rect outerCursor{cx * kTileSize, cy * kTileSize, kTileSize, kTileSize};
        SDL_Rect innerCursor{cx * kTileSize + 2, cy * kTileSize + 2, kTileSize - 4, kTileSize - 4};
        SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        SDL_RenderDrawRect(renderer, &outerCursor);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderDrawRect(renderer, &innerCursor);

        const auto safe = populous::computeSafeZoneRect(kLogicalW, kLogicalH, config.safeZoneMargin);
        populous::drawHudOverlay(
            renderer,
            settlements,
            terrain,
            safe,
            static_cast<int>(kSpeedMultipliers[simSpeedIndex]));

        if (screen == populous::GameScreen::Title) {
            populous::drawTitleMenuOverlay(renderer, safe, titleIndex, config);
        } else if (screen == populous::GameScreen::Pause) {
            populous::drawPauseMenuOverlay(
                renderer,
                safe,
                pauseIndex,
                config,
                static_cast<int>(kSpeedMultipliers[simSpeedIndex]));
        } else if (screen == populous::GameScreen::MiracleRadial) {
            populous::drawMiracleRadialOverlay(renderer, safe, radial, settlements);
        }

        toastQueue.render(renderer, 1280);

        SDL_RenderPresent(renderer);
    }

    sfx.shutdown();
    if (controller) {
        SDL_GameControllerClose(controller);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
