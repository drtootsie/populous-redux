#include "achievements.hpp"

#include <cstdio>
#include <filesystem>
#include <iostream>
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

void testFiveTriggersAndIdempotency() {
    populous::AchievementStore store;
    EXPECT(store.totalCount() == 5);
    EXPECT(store.unlockedCount() == 0);

    populous::AchievementContext ctx;
    ctx.sculptCount = 9;
    EXPECT(store.evaluate(ctx, 1000).empty());
    EXPECT(store.unlockedCount() == 0);

    // 1. World Shaper (10 sculpts)
    ctx.sculptCount = 10;
    auto unlocked = store.evaluate(ctx, 1001);
    EXPECT(unlocked.size() == 1);
    EXPECT(unlocked[0].id == "world_shaper");
    EXPECT(store.isUnlocked("world_shaper"));

    // Re-evaluating same context must not re-trigger
    EXPECT(store.evaluate(ctx, 1002).empty());

    // 2. Lord of the Keep (1 castle)
    ctx.castles = 1;
    unlocked = store.evaluate(ctx, 1003);
    EXPECT(unlocked.size() == 1);
    EXPECT(unlocked[0].id == "first_castle");

    // 3. Paladin's Oath (1 knight)
    ctx.knights = 1;
    unlocked = store.evaluate(ctx, 1004);
    EXPECT(unlocked.size() == 1);
    EXPECT(unlocked[0].id == "knight_commander");

    // 4. Volcano Architect + 5. Voice of the Gods
    ctx.volcanoesCast = 1;
    ctx.miraclesCast = 3;
    unlocked = store.evaluate(ctx, 1005);
    EXPECT(unlocked.size() == 2);
    EXPECT(store.isUnlocked("volcano_architect"));
    EXPECT(store.isUnlocked("miracle_worker"));
    EXPECT(store.unlockedCount() == 5);
}

void testJsonRoundTripAndMalformedInput() {
    populous::AchievementStore store;
    populous::AchievementContext ctx;
    ctx.sculptCount = 12;
    ctx.miraclesCast = 2;
    ctx.castles = 1;
    store.evaluate(ctx, 1735000123);

    const std::string json = store.toJson();

    populous::AchievementStore restored;
    EXPECT(restored.fromJson(json));
    EXPECT(restored.isUnlocked("world_shaper"));
    EXPECT(restored.isUnlocked("first_castle"));
    EXPECT(!restored.isUnlocked("knight_commander"));
    EXPECT(restored.unlockedCount() == 2);
    EXPECT(restored.persistedSculptCount() == 12);
    EXPECT(restored.persistedMiraclesCast() == 2);

    // Malformed JSON must fail cleanly and leave state intact
    EXPECT(!restored.fromJson("{not valid json"));
    EXPECT(restored.unlockedCount() == 2);
    EXPECT(restored.isUnlocked("world_shaper"));
}

void testFilePersistence() {
    const auto tempDir = std::filesystem::temp_directory_path();
    const std::string path = (tempDir / "populous_redux_test_achievements.json").string();
    std::error_code ec;
    std::filesystem::remove(path, ec);

    populous::AchievementStore missing(path);
    EXPECT(!missing.load());

    populous::AchievementContext ctx;
    ctx.volcanoesCast = 1;
    ctx.miraclesCast = 1;
    missing.evaluate(ctx, 1735000999);
    EXPECT(missing.save());

    populous::AchievementStore reloaded(path);
    EXPECT(reloaded.load());
    EXPECT(reloaded.isUnlocked("volcano_architect"));
    EXPECT(reloaded.persistedVolcanoesCast() == 1);
    EXPECT(reloaded.persistedMiraclesCast() == 1);
    EXPECT(reloaded.unlockedCount() == 1);

    std::filesystem::remove(path, ec);
}

} // namespace

int main() {
    testFiveTriggersAndIdempotency();
    testJsonRoundTripAndMalformedInput();
    testFilePersistence();

    if (g_failures != 0) {
        std::cerr << g_failures << " test assertion(s) failed.\n";
        return 1;
    }
    std::cout << "All AchievementsTests passed.\n";
    return 0;
}
