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

populous::TerrainMap makeFlatIsland(int w, int h, int landHeight = 2) {
    populous::TerrainMap map(w, h, 0);
    for (int y = 1; y < h - 1; ++y) {
        for (int x = 1; x < w - 1; ++x) {
            map.setHeight(x, y, landHeight);
        }
    }
    return map;
}

void testPapalMagnetPlacementAndWaterRejection() {
    auto map = makeFlatIsland(12, 12, 1);

    populous::SettlementSim sim;
    EXPECT(!sim.magnet().active);
    EXPECT(!sim.placeMagnet(map, 0, 0));   // Water border
    EXPECT(!sim.placeMagnet(map, -1, 5));  // Out of bounds
    EXPECT(!sim.placeMagnet(map, 12, 5));  // Out of bounds
    EXPECT(!sim.magnet().active);

    EXPECT(sim.placeMagnet(map, 8, 6));
    EXPECT(sim.magnet().active);
    EXPECT(sim.magnet().x == 8 && sim.magnet().y == 6);

    // Submerging the magnet tile deactivates it on next step.
    map.setWaterline(1);
    sim.step(map, 0.1f);
    EXPECT(!sim.magnet().active);
}

void testTribeModeCycleAndGoToMagnet() {
    auto map = makeFlatIsland(16, 10, 2);
    populous::SettlementSim sim;

    EXPECT(sim.tribeMode() == populous::TribeMode::Settle);
    EXPECT(sim.cycleTribeMode() == populous::TribeMode::Gather);
    EXPECT(sim.cycleTribeMode() == populous::TribeMode::Fight);
    EXPECT(sim.cycleTribeMode() == populous::TribeMode::GoToMagnet);
    EXPECT(sim.cycleTribeMode() == populous::TribeMode::Settle);

    sim.setTribeMode(populous::TribeMode::GoToMagnet);
    EXPECT(sim.placeMagnet(map, 12, 5));
    EXPECT(sim.spawnFollower(map, 2, 5));
    EXPECT(sim.spawnFollower(map, 3, 4));

    for (int i = 0; i < 60; ++i) {
        sim.step(map, 0.1f);
    }

    // In GoToMagnet mode, followers rally around magnet without building Tents.
    EXPECT(sim.buildings().empty());
    EXPECT(sim.followers().size() == 2);
    for (const auto& f : sim.followers()) {
        const int dist = std::max(std::abs(f.x - 12), std::abs(f.y - 5));
        EXPECT(dist <= 1);
    }
}

void testTribeModeGatherConsolidatesIntoDwelling() {
    auto map = makeFlatIsland(14, 10, 2);
    populous::SettlementSim sim;

    // Place a Hut with capacity 5 and 1 occupant.
    EXPECT(sim.placeBuilding(map, 10, 5, populous::BuildingType::Hut, populous::Faction::Player, 1));
    sim.setTribeMode(populous::TribeMode::Gather);
    EXPECT(sim.placeMagnet(map, 10, 5));
    EXPECT(sim.spawnFollower(map, 2, 5));
    EXPECT(sim.spawnFollower(map, 3, 5));

    for (int i = 0; i < 60; ++i) {
        sim.step(map, 0.1f);
    }

    // No new Tents built; wandering followers gathered into the Hut.
    EXPECT(sim.buildings().size() == 1);
    const auto* hut = sim.buildingAt(10, 5);
    EXPECT(hut != nullptr);
    if (hut) {
        EXPECT(hut->population >= 3);
    }
}

void testTribeModeFightAttacksEnemies() {
    auto map = makeFlatIsland(16, 10, 2);
    populous::SettlementSim sim;

    EXPECT(sim.placeBuilding(map, 11, 5, populous::BuildingType::Tent, populous::Faction::Enemy, 1));
    EXPECT(sim.spawnFollower(map, 10, 5, populous::Faction::Enemy));

    sim.setTribeMode(populous::TribeMode::Fight);
    EXPECT(sim.spawnFollower(map, 4, 5, populous::Faction::Player));
    EXPECT(sim.spawnFollower(map, 4, 6, populous::Faction::Player));
    EXPECT(sim.spawnFollower(map, 5, 5, populous::Faction::Player));

    for (int i = 0; i < 80; ++i) {
        sim.step(map, 0.1f);
    }

    const auto st = sim.stats();
    EXPECT(st.enemyBuildings == 0);
    EXPECT(st.enemyFollowers == 0);
}

void testDandoriWhistleAndChargeEnemyCastle() {
    auto map = makeFlatIsland(20, 12, 2);
    populous::SettlementSim sim;

    // Friendly hut with 3 occupants near whistle cursor (3, 5).
    EXPECT(sim.placeBuilding(map, 3, 5, populous::BuildingType::Hut, populous::Faction::Player, 3));
    EXPECT(sim.spawnFollower(map, 4, 5, populous::Faction::Player));
    EXPECT(sim.spawnFollower(map, 5, 6, populous::Faction::Player));
    // Distant follower outside whistle radius 3 (dist = 4).
    EXPECT(sim.spawnFollower(map, 1, 1, populous::Faction::Player));

    // Closer enemy Tent at (10, 5) and farther enemy Castle at (15, 5).
    EXPECT(sim.placeBuilding(map, 10, 5, populous::BuildingType::Tent, populous::Faction::Enemy, 1));
    EXPECT(sim.placeBuilding(map, 15, 5, populous::BuildingType::Castle, populous::Faction::Enemy, 5));

    // Whistle around (3, 5) with radius 3: 2 wandering + 1 rallied from Hut = 3 whistled.
    const int whistled = sim.whistleFollowers(3, 5, 3);
    EXPECT(whistled == 3);
    EXPECT(sim.stats().whistledFollowers == 3);

    // Command Dandori Charge onto enemy castles.
    const int charged = sim.chargeNearestEnemyCastle(3, 5);
    EXPECT(charged == 3);
    EXPECT(sim.stats().chargingFollowers == 3);

    // Step briefly: charging followers should rush past the closer Tent toward the Castle.
    for (int i = 0; i < 20; ++i) {
        sim.step(map, 0.1f);
    }
    EXPECT(sim.buildingAt(10, 5) != nullptr); // Tent bypassed during Castle rush

    // Continue stepping until the enemy Castle is destroyed.
    for (int i = 0; i < 120; ++i) {
        sim.step(map, 0.1f);
    }
    EXPECT(sim.buildingAt(15, 5) == nullptr);
}

} // namespace

int main() {
    testPapalMagnetPlacementAndWaterRejection();
    testTribeModeCycleAndGoToMagnet();
    testTribeModeGatherConsolidatesIntoDwelling();
    testTribeModeFightAttacksEnemies();
    testDandoriWhistleAndChargeEnemyCastle();

    if (g_failures != 0) {
        std::cerr << g_failures << " assertion(s) failed.\n";
        return EXIT_FAILURE;
    }
    std::cout << "All magnet & dandori tests passed.\n";
    return EXIT_SUCCESS;
}
