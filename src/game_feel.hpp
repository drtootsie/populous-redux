#pragma once

#include "settlement_sim.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace populous {

enum class GameScreen : std::uint8_t {
    Title = 0,
    Playing = 1,
    Pause = 2,
    MiracleRadial = 3
};

struct ControlConfig {
    int stickDeadzone = 8000;     // 4000..16000
    int panRepeatMs = 110;        // 50..200 (lower = faster pan)
    float safeZoneMargin = 0.04f; // 0.00..0.10 (fraction of screen dimension)
    bool sfxMuted = false;

    static constexpr int kMinDeadzone = 4000;
    static constexpr int kMaxDeadzone = 16000;
    static constexpr int kDeadzoneStep = 1000;

    static constexpr int kMinPanRepeatMs = 50;
    static constexpr int kMaxPanRepeatMs = 200;
    static constexpr int kPanRepeatStepMs = 15;

    static constexpr float kMinSafeZone = 0.00f;
    static constexpr float kMaxSafeZone = 0.10f;
    static constexpr float kSafeZoneStep = 0.01f;

    void adjustDeadzone(int deltaSteps) noexcept {
        stickDeadzone = std::clamp(
            stickDeadzone + deltaSteps * kDeadzoneStep,
            kMinDeadzone,
            kMaxDeadzone);
    }

    void adjustPanRepeatMs(int deltaSteps) noexcept {
        panRepeatMs = std::clamp(
            panRepeatMs + deltaSteps * kPanRepeatStepMs,
            kMinPanRepeatMs,
            kMaxPanRepeatMs);
    }

    void adjustSafeZone(int deltaSteps) noexcept {
        const float raw = safeZoneMargin + static_cast<float>(deltaSteps) * kSafeZoneStep;
        const int pct = static_cast<int>(std::lround(raw * 100.0f));
        safeZoneMargin = std::clamp(static_cast<float>(pct) / 100.0f, kMinSafeZone, kMaxSafeZone);
    }
};

struct StickVector {
    float x = 0.0f;
    float y = 0.0f;
    float magnitude = 0.0f;
    int dirX = 0;
    int dirY = 0;
};

inline StickVector applyRadialDeadzone(std::int16_t rawX, std::int16_t rawY, int deadzone) noexcept {
    constexpr float kMaxAxis = 32767.0f;
    const float fx = static_cast<float>(rawX);
    const float fy = static_cast<float>(rawY);
    const float mag = std::sqrt(fx * fx + fy * fy);
    const float dz = static_cast<float>(std::max(0, deadzone));

    StickVector out{};
    if (mag <= dz || mag <= 1e-5f) {
        return out;
    }

    const float effectiveRange = std::max(1.0f, kMaxAxis - dz);
    const float normMag = std::clamp((mag - dz) / effectiveRange, 0.0f, 1.0f);
    const float nx = fx / mag;
    const float ny = fy / mag;

    out.x = nx * normMag;
    out.y = ny * normMag;
    out.magnitude = normMag;

    constexpr float kDirThreshold = 0.35f;
    if (out.x > kDirThreshold) out.dirX = 1;
    else if (out.x < -kDirThreshold) out.dirX = -1;

    if (out.y > kDirThreshold) out.dirY = 1;
    else if (out.y < -kDirThreshold) out.dirY = -1;

    return out;
}

inline std::uint32_t computePanIntervalMs(const ControlConfig& cfg, float stickMagnitude) noexcept {
    const float clampedMag = std::clamp(stickMagnitude, 0.0f, 1.0f);
    const float baseMs = static_cast<float>(std::clamp(
        cfg.panRepeatMs, ControlConfig::kMinPanRepeatMs, ControlConfig::kMaxPanRepeatMs));
    // Full stick deflection speeds up panning to 55% of the base interval.
    const float scale = 1.0f - 0.45f * clampedMag;
    return static_cast<std::uint32_t>(std::max<long>(25L, std::lround(baseMs * scale)));
}

struct SafeRect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
};

inline SafeRect computeSafeZoneRect(int logicalW, int logicalH, float marginFraction) noexcept {
    const float m = std::clamp(marginFraction, ControlConfig::kMinSafeZone, ControlConfig::kMaxSafeZone);
    const int mx = static_cast<int>(std::lround(static_cast<float>(std::max(0, logicalW)) * m));
    const int my = static_cast<int>(std::lround(static_cast<float>(std::max(0, logicalH)) * m));
    return SafeRect{
        mx,
        my,
        std::max(1, logicalW - mx * 2),
        std::max(1, logicalH - my * 2)
    };
}

enum class TitleMenuItem : int {
    Play = 0,
    Deadzone = 1,
    PanSpeed = 2,
    SafeZone = 3,
    Audio = 4,
    Quit = 5,
    Count = 6
};

enum class PauseMenuItem : int {
    Resume = 0,
    RestartWorld = 1,
    SimSpeed = 2,
    Deadzone = 3,
    PanSpeed = 4,
    SafeZone = 5,
    Audio = 6,
    TitleScreen = 7,
    Count = 8
};

struct MiracleRadialState {
    static constexpr int kSectorCount = 12;

    int highlightedIndex = 0;
    bool openedByStick = false;

    static constexpr MiracleType miracleAtSector(int index) noexcept {
        const int wrapped = ((index % kSectorCount) + kSectorCount) % kSectorCount;
        return static_cast<MiracleType>(wrapped);
    }

    static constexpr int sectorForMiracle(MiracleType miracle) noexcept {
        return static_cast<int>(miracle) % kSectorCount;
    }

    void syncFromMiracle(MiracleType miracle) noexcept {
        highlightedIndex = sectorForMiracle(miracle);
    }

    void cycle(int delta) noexcept {
        highlightedIndex = ((highlightedIndex + delta) % kSectorCount + kSectorCount) % kSectorCount;
    }

    bool selectFromStick(float x, float y, float minMagnitude = 0.25f) noexcept {
        const float mag = std::sqrt(x * x + y * y);
        if (mag < minMagnitude) {
            return false;
        }
        // Angle 0 at top (12 o'clock), increasing clockwise.
        constexpr float kPi = 3.14159265358979323846f;
        float angle = std::atan2(x, -y);
        if (angle < 0.0f) {
            angle += 2.0f * kPi;
        }
        const float sectorWidth = (2.0f * kPi) / static_cast<float>(kSectorCount);
        const int idx = static_cast<int>(std::floor((angle + sectorWidth * 0.5f) / sectorWidth)) % kSectorCount;
        highlightedIndex = idx;
        return true;
    }

    MiracleType highlightedMiracle() const noexcept {
        return miracleAtSector(highlightedIndex);
    }
};

} // namespace populous
