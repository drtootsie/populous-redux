#include "xbox_cert.hpp"

#include <cmath>
#include <iostream>
#include <sstream>
#include <string>

namespace {

int g_failures = 0;

void expect(bool cond, const char* expr, int line) {
    if (!cond) {
        std::cerr << "FAIL (line " << line << "): " << expr << '\n';
        ++g_failures;
    }
}

#define EXPECT(expr) expect((expr), #expr, __LINE__)

void testTvSafeZoneMargins() {
    using populous::xbox::SafeRect;
    using populous::xbox::TvSafeZone;

    const SafeRect safe720 = TvSafeZone::titleSafeRect(1280, 720);
    EXPECT(safe720.x == 64);
    EXPECT(safe720.y == 36);
    EXPECT(safe720.w == 1152);
    EXPECT(safe720.h == 648);

    const SafeRect safe1080 = TvSafeZone::titleSafeRect(1920, 1080);
    EXPECT(safe1080.x == 96);
    EXPECT(safe1080.y == 54);
    EXPECT(safe1080.w == 1728);
    EXPECT(safe1080.h == 972);

    // Old unsafe HUD at (12, 10) must fail title-safe check.
    EXPECT(!TvSafeZone::isInsideTitleSafe(SafeRect{12, 10, 204, 12}, 1280, 720));
    // Safe-zone anchored HUD must pass title-safe check.
    EXPECT(TvSafeZone::isInsideTitleSafe(SafeRect{safe720.x, safe720.y, 312, 12}, 1280, 720));

    // Clamping pulls out-of-bounds HUD inside the title-safe box.
    const SafeRect clamped = TvSafeZone::clampToTitleSafe(SafeRect{12, 10, 204, 12}, 1280, 720);
    EXPECT(clamped.x == 64);
    EXPECT(clamped.y == 36);
    EXPECT(TvSafeZone::isInsideTitleSafe(clamped, 1280, 720));
}

void testControllerDisconnectPromptState() {
    populous::xbox::ControllerPromptState state;

    // Before any controller connects, no disconnect prompt should block startup.
    EXPECT(!state.controllerConnected());
    EXPECT(!state.disconnectPromptActive());
    EXPECT(!state.shouldPauseSimulation());

    // Connect primary controller.
    state.onControllerConnected();
    EXPECT(state.controllerConnected());
    EXPECT(!state.disconnectPromptActive());
    EXPECT(!state.shouldPauseSimulation());

    // Disconnecting one controller while a fallback remains must NOT pause.
    state.onControllerDisconnected(true);
    EXPECT(state.controllerConnected());
    EXPECT(!state.disconnectPromptActive());
    EXPECT(!state.shouldPauseSimulation());

    // Disconnecting the last controller triggers the prompt and pauses simulation.
    state.onControllerDisconnected(false);
    EXPECT(!state.controllerConnected());
    EXPECT(state.disconnectPromptActive());
    EXPECT(state.shouldPauseSimulation());
    EXPECT(!state.dismissIfConnected());

    // Reconnecting clears the prompt and resumes simulation.
    state.onControllerConnected();
    EXPECT(state.controllerConnected());
    EXPECT(!state.disconnectPromptActive());
    EXPECT(!state.shouldPauseSimulation());
}

void testSuspendSnapshotRoundTripAndSafety() {
    populous::xbox::SuspendSnapshot src;
    src.cursorX = 11;
    src.cursorY = 7;
    src.simSpeedIndex = 2;
    src.showPlateaus = false;

    src.terrain.setWaterline(1);
    src.terrain.seedDefaultIsland();
    src.terrain.setHeight(11, 7, 3);
    src.terrain.setLava(12, 7, true);
    src.terrain.setFertile(10, 7, true);

    src.settlements.seedInitialFollowers(src.terrain, 3);
    src.settlements.seedEnemyOutpost(src.terrain);
    src.settlements.placeMagnet(src.terrain, 11, 7);
    src.settlements.grantMana(42.5f);
    src.settlements.setSelectedMiracle(populous::MiracleType::Volcano);
    src.settlements.step(src.terrain, 0.5f);

    std::stringstream ss(std::ios::in | std::ios::out | std::ios::binary);
    EXPECT(populous::xbox::serializeSuspendSnapshot(ss, src));

    populous::xbox::SuspendSnapshot dst;
    EXPECT(populous::xbox::deserializeSuspendSnapshot(ss, dst));

    EXPECT(dst.cursorX == src.cursorX);
    EXPECT(dst.cursorY == src.cursorY);
    EXPECT(dst.simSpeedIndex == src.simSpeedIndex);
    EXPECT(dst.showPlateaus == src.showPlateaus);
    EXPECT(dst.terrain.width() == src.terrain.width());
    EXPECT(dst.terrain.height() == src.terrain.height());
    EXPECT(dst.terrain.waterline() == src.terrain.waterline());
    EXPECT(dst.terrain.heightAt(11, 7) == 3);
    EXPECT(dst.terrain.isLava(12, 7));
    EXPECT(dst.terrain.isFertile(10, 7));
    EXPECT(std::abs(dst.settlements.mana() - src.settlements.mana()) < 0.001f);
    EXPECT(dst.settlements.selectedMiracle() == populous::MiracleType::Volcano);
    EXPECT(dst.settlements.magnet().active == src.settlements.magnet().active);
    EXPECT(dst.settlements.magnet().x == src.settlements.magnet().x);
    EXPECT(dst.settlements.magnet().y == src.settlements.magnet().y);
    EXPECT(dst.settlements.buildings().size() == src.settlements.buildings().size());
    EXPECT(dst.settlements.followers().size() == src.settlements.followers().size());

    // Corrupt / truncated streams must fail cleanly without crashing.
    std::stringstream badMagic("BAD_MAGIC_BYTES", std::ios::in | std::ios::binary);
    populous::xbox::SuspendSnapshot corruptDst;
    EXPECT(!populous::xbox::deserializeSuspendSnapshot(badMagic, corruptDst));

    const std::string full = ss.str();
    std::stringstream truncated(full.substr(0, full.size() / 2), std::ios::in | std::ios::binary);
    EXPECT(!populous::xbox::deserializeSuspendSnapshot(truncated, corruptDst));
}

void testXboxCertChecklist() {
    populous::xbox::XboxCertChecklist checklist;
    EXPECT(checklist.isXrReady());
    EXPECT(checklist.completedCount() == 4);
    EXPECT(!checklist.isStoreReady());

    checklist.devModeSideloading = true;
    checklist.publicStoreEligibility = true;
    checklist.ipNamingClearance = true;
    EXPECT(checklist.isStoreReady());
}

} // namespace

int main() {
    testTvSafeZoneMargins();
    testControllerDisconnectPromptState();
    testSuspendSnapshotRoundTripAndSafety();
    testXboxCertChecklist();

    if (g_failures > 0) {
        std::cerr << g_failures << " test(s) failed.\n";
        return 1;
    }
    std::cout << "All XboxCertTests passed.\n";
    return 0;
}
