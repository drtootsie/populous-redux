#include "settlement_sim.hpp"

#include <algorithm>
#include <cmath>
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

populous::TerrainMap makeFlatIsland(int w, int h, int landHeight = 2) {
    populous::TerrainMap map(w, h, 0);
    for (int y = 1; y < h - 1; ++y) {
        for (int x = 1; x < w - 1; ++x) {
            map.setHeight(x, y, landHeight);
        }
    }
    return map;
}

void testManaPrayerAndPopulationScaling() {
    auto map = makeFlatIsland(14, 12, 2);

    // 1. Wandering followers outside houses do not generate prayer mana.
    populous::SettlementSim lowPopSim;
    lowPopSim.setTribeMode(populous::TribeMode::GoToMagnet);
    EXPECT(lowPopSim.spawnFollower(map, 4, 4, populous::Faction::Player));
    EXPECT(lowPopSim.manaPerSecond() == 0.0f);
    lowPopSim.step(map, 1.0f);
    EXPECT(lowPopSim.mana() == 0.0f);

    // 2. Housed followers pray to generate Mana; higher buildings/population generate more.
    populous::SettlementSim simSmall;
    EXPECT(simSmall.placeBuilding(map, 4, 4, populous::BuildingType::Tent, populous::Faction::Player, 1));
    const float smallRate = simSmall.manaPerSecond();
    EXPECT(smallRate > 0.0f);

    populous::SettlementSim simLarge;
    EXPECT(simLarge.placeBuilding(map, 4, 4, populous::BuildingType::Castle, populous::Faction::Player, 20));
    EXPECT(simLarge.placeBuilding(map, 8, 4, populous::BuildingType::Farm, populous::Faction::Player, 10));
    const float largeRate = simLarge.manaPerSecond();
    EXPECT(largeRate > smallRate * 10.0f);
    EXPECT(simLarge.cooldownMultiplier() > simSmall.cooldownMultiplier());

    // 3. Higher population accelerates miracle cooldowns over the same dt.
    simSmall.grantMana(populous::SettlementSim::kSwampManaCost);
    simLarge.grantMana(populous::SettlementSim::kSwampManaCost);
    EXPECT(simSmall.castMiracle(populous::MiracleType::Swamp, map, 6, 6));
    EXPECT(simLarge.castMiracle(populous::MiracleType::Swamp, map, 6, 6));

    // Cannot recast while on cooldown.
    simSmall.grantMana(populous::SettlementSim::kSwampManaCost);
    simLarge.grantMana(populous::SettlementSim::kSwampManaCost);
    EXPECT(!simSmall.castMiracle(populous::MiracleType::Swamp, map, 6, 6));
    EXPECT(!simLarge.castMiracle(populous::MiracleType::Swamp, map, 6, 6));

    simSmall.step(map, 2.0f);
    simLarge.step(map, 2.0f);
    EXPECT(simLarge.miracleCooldown(populous::MiracleType::Swamp) <
           simSmall.miracleCooldown(populous::MiracleType::Swamp));

    // 4. Miracle selection cycling wraps cleanly across all 12 miracles.
    EXPECT(simSmall.selectedMiracle() == populous::MiracleType::Swamp);
    EXPECT(simSmall.cycleMiracle() == populous::MiracleType::Earthquake);
    EXPECT(simSmall.cycleMiracle() == populous::MiracleType::Flood);
    EXPECT(simSmall.cycleMiracle() == populous::MiracleType::Whirlwind);
    EXPECT(simSmall.cycleMiracle() == populous::MiracleType::Volcano);
    for (int i = 0; i < 8; ++i) {
        simSmall.cycleMiracle();
    }
    EXPECT(simSmall.selectedMiracle() == populous::MiracleType::Swamp);
}

void testSwampBogTraps() {
    auto map = makeFlatIsland(14, 12, 2);
    populous::SettlementSim sim;

    // Insufficient mana rejected.
    EXPECT(!sim.castMiracle(populous::MiracleType::Swamp, map, 6, 6));

    sim.grantMana(populous::SettlementSim::kSwampManaCost * 2.0f);
    // Water / out-of-bounds rejected without spending mana.
    EXPECT(!sim.castMiracle(populous::MiracleType::Swamp, map, 0, 0));
    EXPECT(!sim.castMiracle(populous::MiracleType::Swamp, map, -1, 5));
    EXPECT(sim.mana() == populous::SettlementSim::kSwampManaCost * 2.0f);

    // Cast Swamp at (6, 6) -> 3x3 bog patch.
    EXPECT(sim.castMiracle(populous::MiracleType::Swamp, map, 6, 6));
    EXPECT(sim.swamps().size() == 9);
    EXPECT(sim.swampAt(6, 6) != nullptr);
    EXPECT(!sim.canPlaceBuildingAt(map, 6, 6));
    EXPECT(!sim.placeBuilding(map, 6, 6, populous::BuildingType::Tent, populous::Faction::Player, 1));

    // Enemy followers on bog tiles get swallowed by the trap.
    EXPECT(sim.spawnFollower(map, 6, 6, populous::Faction::Enemy));
    EXPECT(sim.spawnFollower(map, 7, 6, populous::Faction::Enemy));
    sim.step(map, 0.1f);
    EXPECT(sim.stats().enemyFollowers == 0);
    const auto* centerTrap = sim.swampAt(6, 6);
    EXPECT(centerTrap != nullptr && centerTrap->charges == populous::SettlementSim::kSwampCharges - 1);

    // Remaining charges consume and clear when additional followers step into (6, 6).
    for (int i = 0; i < populous::SettlementSim::kSwampCharges - 1; ++i) {
        EXPECT(sim.spawnFollower(map, 6, 6, populous::Faction::Enemy));
        sim.step(map, 0.1f);
    }
    EXPECT(sim.swampAt(6, 6) == nullptr);
    EXPECT(sim.canPlaceBuildingAt(map, 6, 6));
}

void testEarthquakeFracturesFlatlandsAndDamagesBuildings() {
    populous::TerrainMap map(14, 14, 0);
    for (int y = 1; y < 13; ++y) {
        for (int x = 1; x < 13; ++x) {
            const bool inner = (x >= 3 && x <= 10 && y >= 3 && y <= 10);
            map.setHeight(x, y, inner ? 2 : 1);
        }
    }
    populous::SettlementSim sim;

    // Confirm there are 3x3 plateaus around (6, 6) before Earthquake.
    EXPECT(!map.detectPlateaus(3).empty());
    EXPECT(sim.placeBuilding(map, 6, 6, populous::BuildingType::Castle, populous::Faction::Enemy, 8));
    EXPECT(sim.placeBuilding(map, 8, 6, populous::BuildingType::Tent, populous::Faction::Enemy, 1));

    sim.grantMana(populous::SettlementSim::kEarthquakeManaCost);
    EXPECT(sim.castMiracle(populous::MiracleType::Earthquake, map, 6, 6));

    // Tent (10 HP) is destroyed by 12 Earthquake damage; Castle survives damaged/downgraded.
    EXPECT(sim.buildingAt(8, 6) == nullptr);
    const auto* castle = sim.buildingAt(6, 6);
    EXPECT(castle != nullptr);
    if (castle) {
        EXPECT(castle->type != populous::BuildingType::Castle); // Plateau fractured -> downgraded
    }

    // Center 3x3 plateau at (5, 5)..(7, 7) is no longer flat.
    EXPECT(!map.isFlatSquare(5, 5, 3));

    // Earthquake tremor visual effect is spawned and expires cleanly.
    EXPECT(sim.earthquakeTremors().size() == 1);
    for (int i = 0; i < 12; ++i) {
        sim.step(map, 0.1f);
    }
    EXPECT(sim.earthquakeTremors().empty());

    // Terrace slope invariant |delta| <= 1 holds across the entire map.
    for (int y = 0; y < map.height(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            const int h = map.heightAt(x, y);
            if (x + 1 < map.width()) EXPECT(std::abs(h - map.heightAt(x + 1, y)) <= 1);
            if (y + 1 < map.height()) EXPECT(std::abs(h - map.heightAt(x, y + 1)) <= 1);
        }
    }
}

void testFloodRaisesSeaLevel() {
    populous::TerrainMap map(12, 12, 0);
    for (int y = 1; y < 11; ++y) {
        for (int x = 1; x < 11; ++x) {
            map.setHeight(x, y, 1);
        }
    }
    for (int y = 4; y <= 6; ++y) {
        for (int x = 4; x <= 6; ++x) {
            map.setHeight(x, y, 2);
        }
    }

    populous::SettlementSim sim;
    EXPECT(sim.placeBuilding(map, 2, 2, populous::BuildingType::Tent, populous::Faction::Enemy, 1));
    EXPECT(sim.spawnFollower(map, 2, 5, populous::Faction::Enemy));
    EXPECT(sim.placeBuilding(map, 5, 5, populous::BuildingType::Castle, populous::Faction::Player, 10));

    sim.grantMana(populous::SettlementSim::kFloodManaCost);
    EXPECT(sim.castMiracle(populous::MiracleType::Flood, map, 5, 5));
    EXPECT(map.waterline() == 1);
    EXPECT(sim.floodSurges().size() == 1);
    EXPECT(sim.floodSurges()[0].newWaterline == 1);

    // Height-1 coastal settlement and follower are submerged; height-2 Castle survives.
    EXPECT(sim.buildingAt(2, 2) == nullptr);
    EXPECT(sim.stats().enemyFollowers == 0);
    EXPECT(sim.buildingAt(5, 5) != nullptr);

    // Casting Flood when waterline is already at max (kMaxHeight - 1 = 3) fails safely.
    map.setWaterline(populous::TerrainMap::kMaxHeight - 1);
    sim.grantMana(populous::SettlementSim::kFloodManaCost);
    for (int i = 0; i < 200; ++i) {
        sim.step(map, 0.2f);
    }
    EXPECT(sim.floodSurges().empty());
    EXPECT(sim.miracleCooldown(populous::MiracleType::Flood) == 0.0f);
    EXPECT(!sim.castMiracle(populous::MiracleType::Flood, map, 5, 5));
}

void testFloodClearsSubmergedSwampsAndWhirlwindDrownsKnockback() {
    populous::TerrainMap map(12, 12, 0);
    for (int y = 1; y < 11; ++y) {
        for (int x = 1; x < 11; ++x) {
            map.setHeight(x, y, 1);
        }
    }
    // High ridge at center (5, 5)
    map.setHeight(5, 5, 2);

    populous::SettlementSim sim;
    sim.grantMana(populous::SettlementSim::kSwampManaCost + populous::SettlementSim::kFloodManaCost);
    EXPECT(sim.castMiracle(populous::MiracleType::Swamp, map, 2, 2));
    EXPECT(sim.swampAt(2, 2) != nullptr);

    // Raising waterline to 1 submerges the height-1 swamp at (2, 2) and clears it.
    EXPECT(sim.castMiracle(populous::MiracleType::Flood, map, 5, 5));
    EXPECT(sim.swampAt(2, 2) == nullptr);

    // Whirlwind on a tiny 1-tile island knocks surviving followers into adjacent water (drowning them).
    populous::TerrainMap islet(9, 9, 0);
    islet.setHeight(4, 4, 1);
    populous::SettlementSim isletSim;
    isletSim.grantMana(populous::SettlementSim::kWhirlwindManaCost);
    EXPECT(isletSim.spawnFollower(islet, 4, 4, populous::Faction::Enemy));
    EXPECT(isletSim.castMiracle(populous::MiracleType::Whirlwind, islet, 4, 4));
    isletSim.step(islet, 0.45f);
    EXPECT(isletSim.stats().enemyFollowers == 0);
}

void testWhirlwindSweepsDamagesAndExpires() {
    auto map = makeFlatIsland(16, 12, 2);
    populous::SettlementSim sim;

    EXPECT(sim.placeBuilding(map, 8, 6, populous::BuildingType::Tent, populous::Faction::Enemy, 2));
    EXPECT(sim.placeBuilding(map, 10, 6, populous::BuildingType::Tent, populous::Faction::Enemy, 2));
    EXPECT(sim.spawnFollower(map, 8, 5, populous::Faction::Enemy));

    sim.grantMana(populous::SettlementSim::kWhirlwindManaCost);
    EXPECT(sim.castMiracle(populous::MiracleType::Whirlwind, map, 8, 6));
    EXPECT(sim.whirlwinds().size() == 1);

    // Step across the whirlwind duration so it sweeps, damages, and eventually expires.
    for (int i = 0; i < 70; ++i) {
        sim.step(map, 0.1f);
    }
    EXPECT(sim.whirlwinds().empty());
    EXPECT(sim.stats().enemyBuildings < 2 || sim.stats().enemyFollowers == 0);
}

} // namespace

int main() {
    testManaPrayerAndPopulationScaling();
    testSwampBogTraps();
    testEarthquakeFracturesFlatlandsAndDamagesBuildings();
    testFloodRaisesSeaLevel();
    testWhirlwindSweepsDamagesAndExpires();
    testFloodClearsSubmergedSwampsAndWhirlwindDrownsKnockback();

    if (g_failures != 0) {
        std::cerr << g_failures << " assertion(s) failed.\n";
        return EXIT_FAILURE;
    }
    std::cout << "All mana & earth disaster tests passed.\n";
    return EXIT_SUCCESS;
}
