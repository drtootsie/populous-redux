#include "audio_sfx.hpp"
#include "game_feel.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>

int main() {
    // 1. ControlConfig tuning bounds & stepping
    {
        populous::ControlConfig cfg;
        assert(cfg.stickDeadzone == 8000);
        assert(cfg.panRepeatMs == 110);
        assert(std::abs(cfg.safeZoneMargin - 0.04f) < 1e-5f);

        cfg.adjustDeadzone(-100);
        assert(cfg.stickDeadzone == populous::ControlConfig::kMinDeadzone);
        cfg.adjustDeadzone(100);
        assert(cfg.stickDeadzone == populous::ControlConfig::kMaxDeadzone);

        cfg.adjustPanRepeatMs(-100);
        assert(cfg.panRepeatMs == populous::ControlConfig::kMinPanRepeatMs);
        cfg.adjustPanRepeatMs(100);
        assert(cfg.panRepeatMs == populous::ControlConfig::kMaxPanRepeatMs);

        cfg.adjustSafeZone(-100);
        assert(std::abs(cfg.safeZoneMargin - populous::ControlConfig::kMinSafeZone) < 1e-5f);
        cfg.adjustSafeZone(100);
        assert(std::abs(cfg.safeZoneMargin - populous::ControlConfig::kMaxSafeZone) < 1e-5f);
    }

    // 2. Radial deadzone math
    {
        const auto zeroed = populous::applyRadialDeadzone(3000, -4000, 8000);
        assert(zeroed.magnitude == 0.0f);
        assert(zeroed.dirX == 0 && zeroed.dirY == 0);

        const auto right = populous::applyRadialDeadzone(32767, 0, 8000);
        assert(right.magnitude > 0.99f);
        assert(right.dirX == 1 && right.dirY == 0);

        const auto diag = populous::applyRadialDeadzone(-25000, 25000, 8000);
        assert(diag.magnitude > 0.8f);
        assert(diag.dirX == -1 && diag.dirY == 1);
    }

    // 3. Analog pan interval scaling
    {
        populous::ControlConfig cfg;
        cfg.panRepeatMs = 100;
        const auto slow = populous::computePanIntervalMs(cfg, 0.0f);
        const auto fast = populous::computePanIntervalMs(cfg, 1.0f);
        assert(slow == 100);
        assert(fast == 55);
        assert(fast < slow);
    }

    // 4. HUD safe-zone scaling
    {
        const auto full = populous::computeSafeZoneRect(1280, 720, 0.0f);
        assert(full.x == 0 && full.y == 0 && full.w == 1280 && full.h == 720);

        const auto inset = populous::computeSafeZoneRect(1280, 720, 0.05f);
        assert(inset.x == 64 && inset.y == 36);
        assert(inset.w == 1280 - 128 && inset.h == 720 - 72);
    }

    // 5. Miracle radial 12-sector wheel
    {
        populous::MiracleRadialState radial;
        assert(radial.selectFromStick(0.0f, -1.0f)); // 12 o'clock -> sector 0 (Swamp)
        assert(radial.highlightedIndex == 0);
        assert(radial.highlightedMiracle() == populous::MiracleType::Swamp);

        assert(radial.selectFromStick(1.0f, 0.0f)); // 3 o'clock -> sector 3 (Whirlwind)
        assert(radial.highlightedIndex == 3);
        assert(radial.highlightedMiracle() == populous::MiracleType::Whirlwind);

        assert(radial.selectFromStick(0.0f, 1.0f)); // 6 o'clock -> sector 6 (MeteorStrike)
        assert(radial.highlightedIndex == 6);

        assert(radial.selectFromStick(-1.0f, 0.0f)); // 9 o'clock -> sector 9 (ShieldAura)
        assert(radial.highlightedIndex == 9);

        radial.cycle(-10);
        assert(radial.highlightedIndex == 11);
        radial.cycle(1);
        assert(radial.highlightedIndex == 0);
    }

    // 6. Procedural SFX synthesis & WAV container
    {
        for (std::size_t i = 0; i < static_cast<std::size_t>(populous::SfxId::Count); ++i) {
            const auto id = static_cast<populous::SfxId>(i);
            const auto pcm = populous::synthesizeSfxSamples(id, 22050);
            assert(!pcm.empty());
            const auto wav = populous::buildWavBuffer(pcm, 22050);
            assert(wav.size() == 44 + pcm.size() * sizeof(std::int16_t));
            assert(wav[0] == 'R' && wav[1] == 'I' && wav[2] == 'F' && wav[3] == 'F');
            assert(wav[8] == 'W' && wav[9] == 'A' && wav[10] == 'V' && wav[11] == 'E');
        }
    }

    std::cout << "All GameFeelTests passed!\n";
    return 0;
}
