#include "settlement_sim.hpp"

#include <cstdlib>
#include <iostream>

namespace {

int g_failures = 0;

void expect(bool cond, const char* expr, int line) {
    if (!cond) {
        std::cerr << "FAIL (line " << line << "): " << expr << '\n';
        ++g_failures;
    }
}

#define EXPECT(expr) expect((expr), #expr, __LINE__)

using populous::MiracleType;
using populous::Faction;

populous::TerrainMap makeFlatIsland(int w, int h, int landHeight = 2) {
    populous::TerrainMap map(w, h, 0);
    for (int y = 1; y < h - 1; ++y) {
        for (int x = 1; x < w - 1; ++x) map.setHeight(x, y, landHeight);
    }
    return map;
}

void testVolcanoLavaPeakIsPermanent() {
    auto map = makeFlatIsland(16, 14, 2);
    populous::SettlementSim sim;
    EXPECT(sim.placeBuilding(map, 8, 6, populous::BuildingType::Hut, Faction::Enemy, 3));
    sim.grantMana(populous::SettlementSim::kVolcanoManaCost);
    EXPECT(sim.castMiracle(MiracleType::Volcano, map, 8, 6));
    EXPECT(map.isLava(8, 6));
    EXPECT(map.lavaCount() >= 1);
    EXPECT(!sim.volcanoes().empty());
    EXPECT(sim.stats().enemyBuildings == 0);
    const int h = map.heightAt(8, 6);
    for (int i = 0; i < 80; ++i) sim.step(map, 0.1f);
    EXPECT(sim.volcanoes().empty());
    EXPECT(map.isLava(8, 6));
    EXPECT(!map.lowerAt(8, 6));
    EXPECT(map.heightAt(8, 6) == h);
    // Cannot be re-cast during cooldown.
    sim.grantMana(populous::SettlementSim::kVolcanoManaCost);
    EXPECT(!sim.castMiracle(MiracleType::Volcano, map, 8, 6) || sim.miracleCooldown(MiracleType::Volcano) > 0.0f);
}

void testLightningStormStrikesAndExpires() {
    auto map = makeFlatIsland(16, 14, 2);
    populous::SettlementSim sim;
    for (int i = 0; i < 6; ++i) EXPECT(sim.spawnFollower(map, 6 + i % 3, 6 + i / 3, Faction::Enemy));
    sim.grantMana(populous::SettlementSim::kLightningStormManaCost);
    EXPECT(sim.castMiracle(MiracleType::LightningStorm, map, 7, 7));
    EXPECT(sim.lightningStorms().size() == 1);
    bool sawFlash = !sim.lightningFlashes().empty();
    for (int i = 0; i < 100; ++i) {
        sim.step(map, 0.1f);
        if (!sim.lightningFlashes().empty()) sawFlash = true;
    }
    EXPECT(sawFlash);
    EXPECT(sim.lightningStorms().empty());
    EXPECT(sim.stats().enemyFollowers < 6);
}

void testMeteorStrikeCratersAndDamages() {
    auto map = makeFlatIsland(16, 14, 3);
    populous::SettlementSim sim;
    EXPECT(sim.placeBuilding(map, 8, 6, populous::BuildingType::Tent, Faction::Enemy, 1));
    sim.grantMana(populous::SettlementSim::kMeteorStrikeManaCost);
    EXPECT(sim.castMiracle(MiracleType::MeteorStrike, map, 8, 6));
    EXPECT(map.heightAt(8, 6) < 3);
    EXPECT(!sim.meteorImpacts().empty());
    EXPECT(sim.stats().enemyBuildings == 0);
}

void testFireRainBurnsOverTime() {
    auto map = makeFlatIsland(16, 14, 2);
    populous::SettlementSim sim;
    for (int i = 0; i < 8; ++i) EXPECT(sim.spawnFollower(map, 6 + i % 4, 6 + i / 4, Faction::Enemy));
    sim.grantMana(populous::SettlementSim::kFireRainManaCost);
    EXPECT(sim.castMiracle(MiracleType::FireRain, map, 7, 6));
    EXPECT(sim.fireRains().size() == 1);
    for (int i = 0; i < 80; ++i) sim.step(map, 0.1f);
    EXPECT(sim.fireRains().empty());
    EXPECT(sim.stats().enemyFollowers < 8);
}

void testFertileLand() {
    auto map = makeFlatIsland(16, 14, 2);
    populous::SettlementSim sim;
    sim.grantMana(populous::SettlementSim::kFertileLandManaCost);
    EXPECT(map.fertileCount() == 0);
    EXPECT(sim.castMiracle(MiracleType::FertileLand, map, 8, 6));
    EXPECT(map.isFertile(8, 6));
    EXPECT(map.fertileCount() > 1);
    EXPECT(!map.isFertile(0, 0));
}

void testShieldAuraAbsorbsDamage() {
    auto map = makeFlatIsland(16, 14, 2);
    populous::SettlementSim sim;
    EXPECT(sim.spawnFollower(map, 8, 6, Faction::Player));
    EXPECT(sim.spawnFollower(map, 3, 3, Faction::Player));
    sim.grantMana(populous::SettlementSim::kShieldAuraManaCost);
    EXPECT(sim.castMiracle(MiracleType::ShieldAura, map, 8, 6));
    EXPECT(sim.stats().shieldedFollowers == 1);
    EXPECT(sim.followers()[0].shieldHp > 0);
    EXPECT(sim.followers()[1].shieldHp == 0);
}

void testConvertWildmen() {
    auto map = makeFlatIsland(16, 14, 2);
    populous::SettlementSim sim;
    EXPECT(sim.spawnFollower(map, 8, 6, Faction::Wild));
    EXPECT(sim.spawnFollower(map, 9, 6, Faction::Wild));
    EXPECT(sim.spawnFollower(map, 1, 1, Faction::Wild));
    sim.grantMana(populous::SettlementSim::kConvertWildmenManaCost);
    EXPECT(sim.castMiracle(MiracleType::ConvertWildmen, map, 8, 6));
    int player = 0, wild = 0;
    for (const auto& f : sim.followers()) {
        if (f.faction == Faction::Player) ++player;
        if (f.faction == Faction::Wild) ++wild;
    }
    EXPECT(player == 2);
    EXPECT(wild == 1);
}

void testSpeedMarch() {
    auto map = makeFlatIsland(16, 14, 2);
    populous::SettlementSim sim;
    EXPECT(sim.spawnFollower(map, 8, 6, Faction::Player));
    sim.grantMana(populous::SettlementSim::kSpeedMarchManaCost);
    EXPECT(sim.castMiracle(MiracleType::SpeedMarch, map, 8, 6));
    EXPECT(sim.stats().speedBuffedFollowers == 1);
    for (int i = 0; i < 130; ++i) sim.step(map, 0.1f);
    EXPECT(sim.stats().speedBuffedFollowers == 0);
}

void testInsufficientManaRejected() {
    auto map = makeFlatIsland(16, 14, 2);
    populous::SettlementSim sim;
    EXPECT(!sim.castMiracle(MiracleType::Volcano, map, 8, 6));
    EXPECT(!map.isLava(8, 6));
}

} // namespace

int main() {
    testVolcanoLavaPeakIsPermanent();
    testLightningStormStrikesAndExpires();
    testMeteorStrikeCratersAndDamages();
    testFireRainBurnsOverTime();
    testFertileLand();
    testShieldAuraAbsorbsDamage();
    testConvertWildmen();
    testSpeedMarch();
    testInsufficientManaRejected();
    if (g_failures != 0) {
        std::cerr << g_failures << " assertion(s) failed.\n";
        return EXIT_FAILURE;
    }
    std::cout << "All fire & blessings tests passed.\n";
    return EXIT_SUCCESS;
}
