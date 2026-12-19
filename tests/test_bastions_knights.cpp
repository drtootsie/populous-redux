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

populous::TerrainMap makeFlatIsland(int w, int h, int landHeight = 2) {
    populous::TerrainMap map(w, h, 0);
    for (int y = 1; y < h - 1; ++y) {
        for (int x = 1; x < w - 1; ++x) {
            map.setHeight(x, y, landHeight);
        }
    }
    return map;
}

void testCastleBastionUpgradeValidationAndDowngrade() {
    auto map = makeFlatIsland(14, 14, 2);
    populous::SettlementSim sim;

    EXPECT(sim.placeBuilding(map, 4, 4, populous::BuildingType::Hut, populous::Faction::Player, 3));
    EXPECT(sim.placeBuilding(map, 8, 8, populous::BuildingType::Castle, populous::Faction::Player, 10));
    EXPECT(sim.placeBuilding(map, 11, 11, populous::BuildingType::Castle, populous::Faction::Enemy, 10));

    // Insufficient mana fails.
    EXPECT(!sim.upgradeCastleArrowTower(8, 8));
    EXPECT(!sim.upgradeCastleCatapult(8, 8));

    sim.grantMana(200.0f);

    // Non-castle and enemy castle rejected.
    EXPECT(!sim.upgradeCastleArrowTower(4, 4));
    EXPECT(!sim.upgradeCastleCatapult(4, 4));
    EXPECT(!sim.upgradeCastleArrowTower(11, 11));
    EXPECT(!sim.upgradeCastleCatapult(11, 11));

    // Upgrade player castle with both Arrow Tower and Catapult.
    EXPECT(sim.upgradeCastleArrowTower(8, 8));
    EXPECT(!sim.upgradeCastleArrowTower(8, 8)); // No duplicate upgrade
    EXPECT(sim.upgradeCastleCatapult(8, 8));
    EXPECT(!sim.upgradeCastleCatapult(8, 8));

    const auto* castle = sim.buildingAt(8, 8);
    EXPECT(castle != nullptr);
    if (castle) {
        EXPECT(castle->hasArrowTower);
        EXPECT(castle->hasCatapult);
        EXPECT(castle->hp == populous::SettlementSim::maxHpFor(*castle));
    }
    const auto st = sim.stats();
    EXPECT(st.arrowTowers == 1);
    EXPECT(st.catapults == 1);
    EXPECT(sim.mana() == 200.0f - populous::SettlementSim::kArrowTowerManaCost - populous::SettlementSim::kCatapultManaCost);

    // Breaking all 3x3 plateaus around (8, 8) while keeping [8..9]x[8..9] flat downgrades Castle to Farm.
    EXPECT(map.raiseAt(7, 8));
    EXPECT(map.raiseAt(10, 8));
    sim.step(map, 0.05f);
    castle = sim.buildingAt(8, 8);
    EXPECT(castle != nullptr);
    if (castle) {
        EXPECT(castle->type == populous::BuildingType::Farm);
        EXPECT(!castle->hasArrowTower);
        EXPECT(!castle->hasCatapult);
        EXPECT(castle->hp <= populous::SettlementSim::maxHpFor(*castle));
    }
}

void testArrowTowerDefendsAgainstNearbyEnemies() {
    auto map = makeFlatIsland(18, 12, 2);
    populous::SettlementSim sim;

    EXPECT(sim.placeBuilding(map, 5, 5, populous::BuildingType::Castle, populous::Faction::Player, 5));
    sim.grantMana(populous::SettlementSim::kArrowTowerManaCost);
    EXPECT(sim.upgradeCastleArrowTower(5, 5));

    // Enemy follower within Arrow Tower range (dist = 3 <= 4).
    EXPECT(sim.spawnFollower(map, 8, 5, populous::Faction::Enemy));
    // Enemy follower outside Arrow Tower range (dist = 7 > 4).
    EXPECT(sim.spawnFollower(map, 12, 5, populous::Faction::Enemy));
    EXPECT(sim.stats().enemyFollowers == 2);

    // Step 1.5s: arrow tower (interval 0.6s, dmg 2) fires twice and defeats the 3-HP enemy in range.
    for (int i = 0; i < 15; ++i) {
        sim.step(map, 0.1f);
    }
    EXPECT(sim.stats().enemyFollowers <= 1);
}

void testCatapultBombardsDistantEnemySettlement() {
    auto map = makeFlatIsland(20, 12, 2);
    populous::SettlementSim sim;

    EXPECT(sim.placeBuilding(map, 4, 5, populous::BuildingType::Castle, populous::Faction::Player, 5));
    sim.grantMana(populous::SettlementSim::kCatapultManaCost);
    EXPECT(sim.upgradeCastleCatapult(4, 5));

    // Enemy Hut at distance 8 (within kCatapultRange = 9, outside kArrowTowerRange = 4).
    EXPECT(sim.placeBuilding(map, 12, 5, populous::BuildingType::Hut, populous::Faction::Enemy, 2));
    EXPECT(sim.stats().enemyBuildings == 1);

    // Catapult deals 6 damage every 1.6s; Hut has 20 HP -> destroyed within ~6.4s.
    for (int i = 0; i < 80; ++i) {
        sim.step(map, 0.1f);
    }
    EXPECT(sim.buildingAt(12, 5) == nullptr);
    EXPECT(sim.stats().enemyBuildings == 0);
}

void testKnightPromotionAndRivalSettlementBurn() {
    auto map = makeFlatIsland(20, 12, 2);
    populous::SettlementSim sim;

    // Keep tribe in Settle mode to verify Knights autonomously march out to burn rival settlements.
    sim.setTribeMode(populous::TribeMode::Settle);
    EXPECT(sim.placeBuilding(map, 3, 5, populous::BuildingType::Hut, populous::Faction::Player, 4));
    EXPECT(sim.spawnFollower(map, 4, 5, populous::Faction::Player));
    EXPECT(sim.spawnFollower(map, 4, 6, populous::Faction::Player));

    // Insufficient mana fails.
    EXPECT(sim.promoteStrongestFollowerToKnight(4, 5) == 0);

    sim.grantMana(populous::SettlementSim::kKnightPromotionManaCost);
    const std::uint32_t knightId = sim.promoteStrongestFollowerToKnight(4, 5);
    EXPECT(knightId != 0);
    EXPECT(sim.stats().knights == 1);

    bool foundKnight = false;
    for (const auto& f : sim.followers()) {
        if (f.id == knightId) {
            foundKnight = true;
            EXPECT(f.role == populous::FollowerRole::Knight);
            EXPECT(f.hp >= populous::SettlementSim::kKnightHp);
            EXPECT(f.strength == populous::SettlementSim::kKnightStrength);
        }
    }
    EXPECT(foundKnight);

    // Place a rival settlement across the island.
    EXPECT(sim.placeBuilding(map, 14, 5, populous::BuildingType::Hut, populous::Faction::Enemy, 2));
    EXPECT(sim.placeBuilding(map, 16, 5, populous::BuildingType::Tent, populous::Faction::Enemy, 1));
    EXPECT(sim.stats().enemyBuildings == 2);

    // Step until the Paladin/Knight marches across and burns both rival settlements.
    for (int i = 0; i < 120; ++i) {
        sim.step(map, 0.1f);
    }

    EXPECT(sim.stats().enemyBuildings == 0);
    EXPECT(sim.stats().knights == 1); // Knight remains active on the field
}

void testKnightPromotionRalliesFromBuildingWhenNoWanderers() {
    auto map = makeFlatIsland(14, 10, 2);
    populous::SettlementSim sim;

    EXPECT(sim.placeBuilding(map, 4, 5, populous::BuildingType::Castle, populous::Faction::Player, 6));
    sim.grantMana(populous::SettlementSim::kKnightPromotionManaCost);

    const std::uint32_t knightId = sim.promoteStrongestFollowerToKnight(4, 5);
    EXPECT(knightId != 0);
    EXPECT(sim.stats().knights == 1);
    const auto* castle = sim.buildingAt(4, 5);
    EXPECT(castle != nullptr && castle->population == 5);
}

} // namespace

int main() {
    testCastleBastionUpgradeValidationAndDowngrade();
    testArrowTowerDefendsAgainstNearbyEnemies();
    testCatapultBombardsDistantEnemySettlement();
    testKnightPromotionAndRivalSettlementBurn();
    testKnightPromotionRalliesFromBuildingWhenNoWanderers();

    if (g_failures != 0) {
        std::cerr << g_failures << " assertion(s) failed.\n";
        return EXIT_FAILURE;
    }
    std::cout << "All bastion & knight tests passed.\n";
    return EXIT_SUCCESS;
}
