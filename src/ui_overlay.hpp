#pragma once

#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif

#include "game_feel.hpp"
#include "settlement_sim.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>

namespace populous {

namespace detail {

struct Glyph5x7 {
    char ch;
    std::array<std::uint8_t, 7> rows; // 5-bit rows (bit 4 = left, bit 0 = right)
};

inline constexpr std::array<std::uint8_t, 7> glyphRows(char raw) noexcept {
    const char c = (raw >= 'a' && raw <= 'z') ? static_cast<char>(raw - 'a' + 'A') : raw;
    switch (c) {
        case 'A': return {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
        case 'B': return {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E};
        case 'C': return {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E};
        case 'D': return {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C};
        case 'E': return {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F};
        case 'F': return {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10};
        case 'G': return {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F};
        case 'H': return {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11};
        case 'I': return {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E};
        case 'J': return {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C};
        case 'K': return {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11};
        case 'L': return {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F};
        case 'M': return {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11};
        case 'N': return {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11};
        case 'O': return {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
        case 'P': return {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10};
        case 'Q': return {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D};
        case 'R': return {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11};
        case 'S': return {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E};
        case 'T': return {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04};
        case 'U': return {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E};
        case 'V': return {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04};
        case 'W': return {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11};
        case 'X': return {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11};
        case 'Y': return {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04};
        case 'Z': return {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F};
        case '0': return {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E};
        case '1': return {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E};
        case '2': return {0x0E, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1F};
        case '3': return {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E};
        case '4': return {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02};
        case '5': return {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E};
        case '6': return {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E};
        case '7': return {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08};
        case '8': return {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E};
        case '9': return {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C};
        case ':': return {0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00};
        case '.': return {0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x04};
        case ',': return {0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x08};
        case '-': return {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00};
        case '+': return {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00};
        case '/': return {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10};
        case '%': return {0x18, 0x19, 0x02, 0x04, 0x08, 0x13, 0x03};
        case '(': return {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02};
        case ')': return {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08};
        case '>': return {0x10, 0x08, 0x04, 0x02, 0x04, 0x08, 0x10};
        case '<': return {0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02};
        case '|': return {0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04};
        case '[': return {0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E};
        case ']': return {0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E};
        default:  return {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    }
}

} // namespace detail

inline int measureTextWidth(const char* text, int scale) noexcept {
    if (!text || !*text) return 0;
    const int len = static_cast<int>(std::strlen(text));
    return len * (6 * scale) - scale;
}

inline void drawText(SDL_Renderer* renderer, int x, int y, int scale, const char* text, SDL_Color color) {
    if (!renderer || !text) return;
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    int cursorX = x;
    for (const char* p = text; *p; ++p) {
        if (*p != ' ') {
            const auto rows = detail::glyphRows(*p);
            for (int r = 0; r < 7; ++r) {
                for (int c = 0; c < 5; ++c) {
                    if ((rows[static_cast<std::size_t>(r)] & (1u << (4 - c))) != 0) {
                        SDL_Rect px{cursorX + c * scale, y + r * scale, scale, scale};
                        SDL_RenderFillRect(renderer, &px);
                    }
                }
            }
        }
        cursorX += 6 * scale;
    }
}

inline void drawCenteredText(SDL_Renderer* renderer, int centerX, int y, int scale, const char* text, SDL_Color color) {
    const int w = measureTextWidth(text, scale);
    drawText(renderer, centerX - w / 2, y, scale, text, color);
}

inline void drawSafeZoneBrackets(SDL_Renderer* renderer, const SafeRect& safe, SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    constexpr int kLen = 20;
    constexpr int kThick = 2;
    // Top-left
    SDL_Rect tlH{safe.x, safe.y, kLen, kThick};
    SDL_Rect tlV{safe.x, safe.y, kThick, kLen};
    // Top-right
    SDL_Rect trH{safe.x + safe.w - kLen, safe.y, kLen, kThick};
    SDL_Rect trV{safe.x + safe.w - kThick, safe.y, kThick, kLen};
    // Bottom-left
    SDL_Rect blH{safe.x, safe.y + safe.h - kThick, kLen, kThick};
    SDL_Rect blV{safe.x, safe.y + safe.h - kLen, kThick, kLen};
    // Bottom-right
    SDL_Rect brH{safe.x + safe.w - kLen, safe.y + safe.h - kThick, kLen, kThick};
    SDL_Rect brV{safe.x + safe.w - kThick, safe.y + safe.h - kLen, kThick, kLen};
    SDL_RenderFillRect(renderer, &tlH);
    SDL_RenderFillRect(renderer, &tlV);
    SDL_RenderFillRect(renderer, &trH);
    SDL_RenderFillRect(renderer, &trV);
    SDL_RenderFillRect(renderer, &blH);
    SDL_RenderFillRect(renderer, &blV);
    SDL_RenderFillRect(renderer, &brH);
    SDL_RenderFillRect(renderer, &brV);
}

inline SDL_Color miracleCategoryColor(MiracleCategory cat) noexcept {
    switch (cat) {
        case MiracleCategory::EarthNature: return SDL_Color{34, 197, 94, 255};
        case MiracleCategory::FireSky: return SDL_Color{249, 115, 22, 255};
        case MiracleCategory::Blessing: return SDL_Color{56, 189, 248, 255};
    }
    return SDL_Color{226, 232, 240, 255};
}

inline void drawHudOverlay(SDL_Renderer* renderer,
                           const SettlementSim& sim,
                           const TerrainMap& terrain,
                           const SafeRect& safe,
                           int simSpeedMultiplier) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    // Top-left: Mana bar + Selected Miracle badge + name
    const int hudX = safe.x;
    const int hudY = safe.y;

    SDL_Rect topLeftPanel{hudX, hudY, 370, 48};
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 205);
    SDL_RenderFillRect(renderer, &topLeftPanel);
    SDL_SetRenderDrawColor(renderer, 71, 85, 105, 230);
    SDL_RenderDrawRect(renderer, &topLeftPanel);

    const int manaW = static_cast<int>((200.0f * sim.mana()) / SettlementSim::kMaxMana);
    SDL_Rect manaBg{hudX + 8, hudY + 8, 204, 12};
    SDL_SetRenderDrawColor(renderer, 30, 41, 59, 255);
    SDL_RenderFillRect(renderer, &manaBg);
    SDL_Rect manaFill{hudX + 10, hudY + 10, std::clamp(manaW, 0, 200), 8};
    SDL_SetRenderDrawColor(renderer, 168, 85, 247, 255);
    SDL_RenderFillRect(renderer, &manaFill);

    const auto sel = sim.selectedMiracle();
    const float baseCd = std::max(0.01f, SettlementSim::miracleBaseCooldown(sel));
    const float curCd = sim.miracleCooldown(sel);
    const float readyFrac = std::clamp(1.0f - (curCd / baseCd), 0.0f, 1.0f);

    SDL_Rect cdBg{hudX + 220, hudY + 8, 84, 12};
    SDL_SetRenderDrawColor(renderer, 30, 41, 59, 255);
    SDL_RenderFillRect(renderer, &cdBg);
    SDL_Rect cdFill{hudX + 222, hudY + 10, static_cast<int>(80.0f * readyFrac), 8};
    if (sim.isMiracleReady(sel)) {
        SDL_SetRenderDrawColor(renderer, 34, 197, 94, 255);
    } else if (curCd > 0.0f) {
        SDL_SetRenderDrawColor(renderer, 251, 191, 36, 255);
    } else {
        SDL_SetRenderDrawColor(renderer, 239, 68, 68, 255);
    }
    SDL_RenderFillRect(renderer, &cdFill);

    const SDL_Color catCol = miracleCategoryColor(SettlementSim::miracleCategory(sel));
    SDL_Rect catBadge{hudX + 312, hudY + 8, 12, 12};
    SDL_SetRenderDrawColor(renderer, catCol.r, catCol.g, catCol.b, 255);
    SDL_RenderFillRect(renderer, &catBadge);

    char mirLine[96];
    std::snprintf(mirLine, sizeof(mirLine), "%s  %.0fM  %s",
                  SettlementSim::miracleName(sel),
                  SettlementSim::miracleManaCost(sel),
                  sim.isMiracleReady(sel) ? "RDY" : "CD");
    drawText(renderer, hudX + 8, hudY + 26, 2, mirLine, SDL_Color{241, 245, 249, 255});

    // Top-right: Tribe Mode, Population, Mana/s, Speed
    const auto st = sim.stats();
    const float mps = sim.manaPerSecond(terrain);
    char rightLine[96];
    std::snprintf(rightLine, sizeof(rightLine), "%s | POP:%d | +%.1f/S | %dX",
                  SettlementSim::tribeModeName(sim.tribeMode()),
                  st.totalPopulation, mps, simSpeedMultiplier);
    const int rw = std::max(280, measureTextWidth(rightLine, 2) + 18);
    SDL_Rect topRightPanel{safe.x + safe.w - rw, hudY, rw, 30};
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 205);
    SDL_RenderFillRect(renderer, &topRightPanel);
    SDL_SetRenderDrawColor(renderer, 71, 85, 105, 230);
    SDL_RenderDrawRect(renderer, &topRightPanel);
    drawText(renderer, topRightPanel.x + 9, hudY + 8, 2, rightLine, SDL_Color{226, 232, 240, 255});

    // Bottom-left: Compact gamepad + keyboard hints
    const char* hints = "R-STICK/LB+RB: RADIAL  START/ESC: PAUSE  RT/LT: SCULPT  A: MAGNET";
    const int hw = measureTextWidth(hints, 1) + 16;
    SDL_Rect hintPanel{safe.x, safe.y + safe.h - 20, hw, 20};
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 185);
    SDL_RenderFillRect(renderer, &hintPanel);
    drawText(renderer, hintPanel.x + 8, hintPanel.y + 6, 1, hints, SDL_Color{148, 163, 184, 255});
}

inline void drawTitleMenuOverlay(SDL_Renderer* renderer,
                                 const SafeRect& safe,
                                 int selectedIndex,
                                 const ControlConfig& cfg) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_Rect backdrop{0, 0, 1280, 720};
    SDL_SetRenderDrawColor(renderer, 7, 17, 29, 215);
    SDL_RenderFillRect(renderer, &backdrop);

    drawSafeZoneBrackets(renderer, safe, SDL_Color{56, 189, 248, 180});

    const int cx = safe.x + safe.w / 2;
    const int cy = safe.y + safe.h / 2;

    SDL_Rect card{cx - 260, cy - 190, 520, 380};
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 245);
    SDL_RenderFillRect(renderer, &card);
    SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
    SDL_RenderDrawRect(renderer, &card);

    drawCenteredText(renderer, cx, card.y + 24, 4, "POPULOUS REDUX", SDL_Color{250, 204, 21, 255});
    drawCenteredText(renderer, cx, card.y + 66, 2, "TERRAIN GOD-GAME", SDL_Color{148, 163, 184, 255});

    char deadzoneBuf[48];
    char panBuf[48];
    char safeBuf[48];
    std::snprintf(deadzoneBuf, sizeof(deadzoneBuf), "DEADZONE: < %d >", cfg.stickDeadzone);
    std::snprintf(panBuf, sizeof(panBuf), "PAN SPEED: < %dMS >", cfg.panRepeatMs);
    std::snprintf(safeBuf, sizeof(safeBuf), "HUD SAFE ZONE: < %d%% >",
                  static_cast<int>(std::lround(cfg.safeZoneMargin * 100.0f)));
    const char* audioStr = cfg.sfxMuted ? "AUDIO SFX: < MUTED >" : "AUDIO SFX: < ON >";

    const char* labels[static_cast<int>(TitleMenuItem::Count)] = {
        "PLAY WORLD",
        deadzoneBuf,
        panBuf,
        safeBuf,
        audioStr,
        "QUIT"
    };

    for (int i = 0; i < static_cast<int>(TitleMenuItem::Count); ++i) {
        const bool active = (i == selectedIndex);
        SDL_Rect row{cx - 200, card.y + 110 + i * 38, 400, 30};
        if (active) {
            SDL_SetRenderDrawColor(renderer, 30, 58, 138, 255);
            SDL_RenderFillRect(renderer, &row);
            SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
            SDL_RenderDrawRect(renderer, &row);
        }
        drawCenteredText(renderer, cx, row.y + 8, 2, labels[i],
                         active ? SDL_Color{254, 240, 138, 255} : SDL_Color{226, 232, 240, 255});
    }

    drawCenteredText(renderer, cx, card.y + card.h - 26, 1,
                     "UP/DOWN: MOVE   LEFT/RIGHT: TUNE   A/ENTER: SELECT",
                     SDL_Color{148, 163, 184, 255});
}

inline void drawPauseMenuOverlay(SDL_Renderer* renderer,
                                 const SafeRect& safe,
                                 int selectedIndex,
                                 const ControlConfig& cfg,
                                 int simSpeedMultiplier) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_Rect backdrop{0, 0, 1280, 720};
    SDL_SetRenderDrawColor(renderer, 7, 17, 29, 180);
    SDL_RenderFillRect(renderer, &backdrop);

    drawSafeZoneBrackets(renderer, safe, SDL_Color{250, 204, 21, 220});

    const int cx = safe.x + safe.w / 2;
    const int cy = safe.y + safe.h / 2;

    SDL_Rect card{cx - 260, cy - 210, 520, 420};
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 245);
    SDL_RenderFillRect(renderer, &card);
    SDL_SetRenderDrawColor(renderer, 56, 189, 248, 255);
    SDL_RenderDrawRect(renderer, &card);

    drawCenteredText(renderer, cx, card.y + 20, 3, "PAUSED", SDL_Color{56, 189, 248, 255});

    char speedBuf[48];
    char deadzoneBuf[48];
    char panBuf[48];
    char safeBuf[48];
    std::snprintf(speedBuf, sizeof(speedBuf), "SIM SPEED: < %dX >", simSpeedMultiplier);
    std::snprintf(deadzoneBuf, sizeof(deadzoneBuf), "DEADZONE: < %d >", cfg.stickDeadzone);
    std::snprintf(panBuf, sizeof(panBuf), "PAN SPEED: < %dMS >", cfg.panRepeatMs);
    std::snprintf(safeBuf, sizeof(safeBuf), "HUD SAFE ZONE: < %d%% >",
                  static_cast<int>(std::lround(cfg.safeZoneMargin * 100.0f)));
    const char* audioStr = cfg.sfxMuted ? "AUDIO SFX: < MUTED >" : "AUDIO SFX: < ON >";

    const char* labels[static_cast<int>(PauseMenuItem::Count)] = {
        "RESUME",
        "RESTART WORLD",
        speedBuf,
        deadzoneBuf,
        panBuf,
        safeBuf,
        audioStr,
        "TITLE SCREEN"
    };

    for (int i = 0; i < static_cast<int>(PauseMenuItem::Count); ++i) {
        const bool active = (i == selectedIndex);
        SDL_Rect row{cx - 200, card.y + 68 + i * 38, 400, 30};
        if (active) {
            SDL_SetRenderDrawColor(renderer, 30, 58, 138, 255);
            SDL_RenderFillRect(renderer, &row);
            SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
            SDL_RenderDrawRect(renderer, &row);
        }
        drawCenteredText(renderer, cx, row.y + 8, 2, labels[i],
                         active ? SDL_Color{254, 240, 138, 255} : SDL_Color{226, 232, 240, 255});
    }

    drawCenteredText(renderer, cx, card.y + card.h - 22, 1,
                     "B/START/ESC: RESUME   LEFT/RIGHT: TUNE   A/ENTER: CONFIRM",
                     SDL_Color{148, 163, 184, 255});
}

inline void drawMiracleRadialOverlay(SDL_Renderer* renderer,
                                     const SafeRect& safe,
                                     const MiracleRadialState& radial,
                                     const SettlementSim& sim) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_Rect backdrop{0, 0, 1280, 720};
    SDL_SetRenderDrawColor(renderer, 7, 17, 29, 155);
    SDL_RenderFillRect(renderer, &backdrop);

    const int cx = safe.x + safe.w / 2;
    const int cy = safe.y + safe.h / 2;
    const int radius = std::min(safe.w, safe.h) / 3;

    // Center hub
    const MiracleType highlighted = radial.highlightedMiracle();
    const SDL_Color hiCol = miracleCategoryColor(SettlementSim::miracleCategory(highlighted));
    SDL_Rect hub{cx - 108, cy - 44, 216, 88};
    SDL_SetRenderDrawColor(renderer, 15, 23, 42, 245);
    SDL_RenderFillRect(renderer, &hub);
    SDL_SetRenderDrawColor(renderer, hiCol.r, hiCol.g, hiCol.b, 255);
    SDL_RenderDrawRect(renderer, &hub);

    drawCenteredText(renderer, cx, cy - 30, 2, SettlementSim::miracleName(highlighted),
                     SDL_Color{254, 240, 138, 255});

    char infoBuf[48];
    std::snprintf(infoBuf, sizeof(infoBuf), "%.0f MANA | %s",
                  SettlementSim::miracleManaCost(highlighted),
                  sim.isMiracleReady(highlighted) ? "READY" : "COOLDOWN");
    drawCenteredText(renderer, cx, cy - 4, 2, infoBuf,
                     sim.isMiracleReady(highlighted)
                         ? SDL_Color{34, 197, 94, 255}
                         : SDL_Color{251, 191, 36, 255});
    drawCenteredText(renderer, cx, cy + 22, 1, "A/ENTER: EQUIP   B/ESC: CLOSE",
                     SDL_Color{148, 163, 184, 255});

    constexpr float kTwoPi = 6.28318530717958647692f;
    for (int i = 0; i < MiracleRadialState::kSectorCount; ++i) {
        const float angle = (kTwoPi * static_cast<float>(i)) / static_cast<float>(MiracleRadialState::kSectorCount);
        const int sx = cx + static_cast<int>(std::lround(std::sin(angle) * static_cast<float>(radius)));
        const int sy = cy - static_cast<int>(std::lround(std::cos(angle) * static_cast<float>(radius)));

        const MiracleType m = MiracleRadialState::miracleAtSector(i);
        const SDL_Color cat = miracleCategoryColor(SettlementSim::miracleCategory(m));
        const bool isHi = (i == radial.highlightedIndex);
        const bool ready = sim.isMiracleReady(m);

        SDL_Rect node{sx - 64, sy - 18, 128, 36};
        SDL_SetRenderDrawColor(renderer, isHi ? 30 : 15, isHi ? 58 : 23, isHi ? 138 : 42, 240);
        SDL_RenderFillRect(renderer, &node);
        SDL_SetRenderDrawColor(renderer,
                               isHi ? 250 : cat.r,
                               isHi ? 204 : cat.g,
                               isHi ? 21 : cat.b,
                               isHi ? 255 : 210);
        SDL_RenderDrawRect(renderer, &node);

        SDL_Rect dot{node.x + 6, node.y + 12, 8, 12};
        SDL_SetRenderDrawColor(renderer, ready ? cat.r : 100, ready ? cat.g : 116, ready ? cat.b : 139, 255);
        SDL_RenderFillRect(renderer, &dot);

        drawText(renderer, node.x + 18, node.y + 7, 1, SettlementSim::miracleName(m),
                 isHi ? SDL_Color{254, 240, 138, 255} : SDL_Color{226, 232, 240, 255});

        char costStr[24];
        std::snprintf(costStr, sizeof(costStr), "%.0fM", SettlementSim::miracleManaCost(m));
        drawText(renderer, node.x + 18, node.y + 20, 1, costStr,
                 ready ? SDL_Color{134, 239, 172, 255} : SDL_Color{148, 163, 184, 255});
    }
}

} // namespace populous
