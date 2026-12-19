#include "settlement_sim.hpp"

#include <algorithm>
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

void testFollowerBuildsTentOn1x1Flat() {
    populous::TerrainMap map(5, 5, 0);
    map.setHeight(2, 2, 1); // Isolated 1x1 flat tile

    populous::SettlementSim sim;
    EXPECT(!sim.spawnFollower(map, 0, 0)); // Water tile rejected
    EXPECT(!sim.spawnFollower(map, -1, 2)); // Out-of-bounds rejected
    EXPECT(sim.spawnFollower(map, 2, 2));

    sim.step(map, 0.1f);
    const populous::Building* b = sim.buildingAt(2, 2);
    EXPECT(b != nullptr);
    if (b) {
        EXPECT(b->type == populous::BuildingType::Tent);
        EXPECT(b->population == 1);
    }
    EXPECT(sim.followers().empty());

    // Simulate 30 seconds: 1x1 flat cannot upgrade past Tent, but grows to cap 2 and generates mana.
    for (int i = 0; i < 300; ++i) {
        sim.step(map, 0.1f);
    }
    b = sim.buildingAt(2, 2);
    EXPECT(b != nullptr);
    if (b) {
        EXPECT(b->type == populous::BuildingType::Tent);
        EXPECT(b->population == 2);
    }
    EXPECT(sim.mana() > 10.0f);
}

void testUpgradeToHutFarmAndCastleOnPlateau() {
    populous::TerrainMap map(9, 9, 0);
    for (int y = 3; y <= 5; ++y) {
        for (int x = 3; x <= 5; ++x) {
            map.setHeight(x, y, 2);
        }
    }

    populous::SettlementSim sim;
    EXPECT(populous::SettlementSim::plateauSupportAt(map, 4, 4) == 3);
    EXPECT(sim.spawnFollower(map, 4, 4));

    bool sawHut = false;
    bool sawFarm = false;
    bool sawCastle = false;

    for (int i = 0; i < 600; ++i) {
        sim.step(map, 0.1f);
        if (const auto* b = sim.buildingAt(4, 4)) {
            if (b->type == populous::BuildingType::Hut) sawHut = true;
            if (b->type == populous::BuildingType::Farm) sawFarm = true;
            if (b->type == populous::BuildingType::Castle) sawCastle = true;
        }
    }

    EXPECT(sawHut);
    EXPECT(sawFarm);
    EXPECT(sawCastle);

    const auto st = sim.stats();
    EXPECT(st.castles >= 1);
    EXPECT(st.totalPopulation > 10);
    EXPECT(st.mana > 50.0f);
}

void testTerrainDestructionAndDowngrade() {
    populous::TerrainMap map(9, 9, 0);
    for (int y = 3; y <= 5; ++y) {
        for (int x = 3; x <= 5; ++x) {
            map.setHeight(x, y, 2);
        }
    }

    populous::SettlementSim sim;
    EXPECT(sim.spawnFollower(map, 4, 4));

    // Grow to Castle at (4, 4).
    for (int i = 0; i < 600; ++i) {
        sim.step(map, 0.1f);
        if (const auto* b = sim.buildingAt(4, 4)) {
            if (b->type == populous::BuildingType::Castle) break;
        }
    }
    const populous::Building* b = sim.buildingAt(4, 4);
    EXPECT(b != nullptr && b->type == populous::BuildingType::Castle);

    // Break the 3x3 plateau by raising corner (3, 3) to 3; (4, 4) still has 2x2 support at [4..5]x[4..5].
    EXPECT(map.raiseAt(3, 3));
    sim.step(map, 0.05f);
    b = sim.buildingAt(4, 4);
    EXPECT(b != nullptr);
    if (b) {
        EXPECT(b->type == populous::BuildingType::Farm);
        EXPECT(b->population <= populous::SettlementSim::capacityFor(populous::BuildingType::Farm));
    }

    // Submerge the entire plateau by raising waterline to 2 -> buildings & followers cleared.
    map.setWaterline(2);
    sim.step(map, 0.05f);
    EXPECT(sim.buildings().empty());
    EXPECT(sim.followers().empty());
}

void testBuildingSpacingAndIslandSmoke() {
    populous::TerrainMap map(32, 18, 0);
    map.seedDefaultIsland();

    populous::SettlementSim sim;
    sim.seedInitialFollowers(map, 3);
    EXPECT(sim.followers().size() == 3);

    for (int i = 0; i < 1200; ++i) {
        sim.step(map, 0.05f);
    }

    const auto& buildings = sim.buildings();
    EXPECT(buildings.size() >= 4);

    for (std::size_t i = 0; i < buildings.size(); ++i) {
        for (std::size_t j = i + 1; j < buildings.size(); ++j) {
            const int dx = std::abs(buildings[i].x - buildings[j].x);
            const int dy = std::abs(buildings[i].y - buildings[j].y);
            EXPECT(std::max(dx, dy) >= populous::SettlementSim::kMinBuildingSpacing);
        }
    }

    const auto st = sim.stats();
    EXPECT(st.castles >= 1);
    EXPECT(st.totalPopulation > 15);
    EXPECT(st.mana > 100.0f);
}

} // namespace

int main() {
    testFollowerBuildsTentOn1x1Flat();
    testUpgradeToHutFarmAndCastleOnPlateau();
    testTerrainDestructionAndDowngrade();
    testBuildingSpacingAndIslandSmoke();

    if (g_failures != 0) {
        std::cerr << g_failures << " assertion(s) failed.\n";
        return EXIT_FAILURE;
    }
    std::cout << "All settlement_sim tests passed.\n";
    return EXIT_SUCCESS;
}
