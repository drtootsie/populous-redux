#pragma once

#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <deque>
#include <string>
#include <string_view>

namespace populous {

struct ToastItem {
    std::string header;
    std::string title;
    std::string subtitle;
    float remainingSec = 4.0f;
    float totalSec = 4.0f;
};

class ToastBannerQueue {
public:
    void push(std::string title, std::string subtitle, float durationSec = 4.0f) {
        queue_.push_back(ToastItem{
            "ACHIEVEMENT UNLOCKED",
            std::move(title),
            std::move(subtitle),
            durationSec,
            durationSec
        });
    }

    void update(float dt) {
        if (queue_.empty()) return;
        queue_.front().remainingSec -= dt;
        if (queue_.front().remainingSec <= 0.0f) {
            queue_.pop_front();
        }
    }

    bool empty() const noexcept { return queue_.empty(); }
    std::size_t size() const noexcept { return queue_.size(); }

    void render(SDL_Renderer* renderer, int logicalWidth = 1280) const {
        if (!renderer || queue_.empty()) return;
        const ToastItem& item = queue_.front();

        const float elapsed = item.totalSec - item.remainingSec;
        float slideT = 1.0f;
        if (elapsed < 0.25f) {
            slideT = std::clamp(elapsed / 0.25f, 0.0f, 1.0f);
        } else if (item.remainingSec < 0.30f) {
            slideT = std::clamp(item.remainingSec / 0.30f, 0.0f, 1.0f);
        }

        constexpr int kBannerW = 340;
        constexpr int kBannerH = 66;
        constexpr int kMarginRight = 14;
        constexpr int kTopY = 12;

        const int hiddenX = logicalWidth + 8;
        const int visibleX = logicalWidth - kBannerW - kMarginRight;
        const int x = hiddenX + static_cast<int>(static_cast<float>(visibleX - hiddenX) * slideT);

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

        // Dark slate card background
        SDL_Rect bg{x, kTopY, kBannerW, kBannerH};
        SDL_SetRenderDrawColor(renderer, 15, 23, 42, 238);
        SDL_RenderFillRect(renderer, &bg);

        // Gold border
        SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        SDL_RenderDrawRect(renderer, &bg);

        // Left trophy badge
        SDL_Rect badgeBg{x + 10, kTopY + 12, 42, 42};
        SDL_SetRenderDrawColor(renderer, 120, 53, 15, 255);
        SDL_RenderFillRect(renderer, &badgeBg);
        SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        SDL_RenderDrawRect(renderer, &badgeBg);

        // Simple pixel trophy cup inside badge
        SDL_Rect cupTop{x + 22, kTopY + 20, 18, 12};
        SDL_Rect cupStem{x + 29, kTopY + 32, 4, 7};
        SDL_Rect cupBase{x + 24, kTopY + 39, 14, 4};
        SDL_SetRenderDrawColor(renderer, 253, 224, 71, 255);
        SDL_RenderFillRect(renderer, &cupTop);
        SDL_RenderFillRect(renderer, &cupStem);
        SDL_RenderFillRect(renderer, &cupBase);

        // Text lines
        const int textX = x + 62;
        SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        drawText5x7(renderer, item.header, textX, kTopY + 10, 1);

        SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
        drawText5x7(renderer, item.title, textX, kTopY + 24, 2);

        SDL_SetRenderDrawColor(renderer, 148, 163, 184, 255);
        drawText5x7(renderer, item.subtitle, textX, kTopY + 46, 1);
    }

private:
    static std::array<std::uint8_t, 7> glyphRows(char raw) {
        const char c = static_cast<char>(std::toupper(static_cast<unsigned char>(raw)));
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
            case 'J': return {0x07, 0x02, 0x02, 0x02, 0x12, 0x12, 0x0C};
            case 'K': return {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11};
            case 'L': return {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F};
            case 'M': return {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11};
            case 'N': return {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11};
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
            case '2': return {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F};
            case '3': return {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E};
            case '4': return {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02};
            case '5': return {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E};
            case '6': return {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E};
            case '7': return {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08};
            case '8': return {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E};
            case '9': return {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C};
            case '\'': return {0x04, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00};
            case '-': return {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00};
            case ':': return {0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00};
            case '!': return {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04};
            case '.': return {0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x04};
            default: return {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
        }
    }

    static void drawText5x7(
        SDL_Renderer* renderer, std::string_view text,
        int startX, int startY, int scale) {
        int cursorX = startX;
        for (char c : text) {
            const auto rows = glyphRows(c);
            for (int r = 0; r < 7; ++r) {
                for (int col = 0; col < 5; ++col) {
                    if (rows[static_cast<std::size_t>(r)] & (1 << (4 - col))) {
                        SDL_Rect px{cursorX + col * scale, startY + r * scale, scale, scale};
                        SDL_RenderFillRect(renderer, &px);
                    }
                }
            }
            cursorX += 6 * scale;
        }
    }

    std::deque<ToastItem> queue_;
};

} // namespace populous
