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

using populous::ArmageddonOutcome;
using populous::BuildingType;
using populous::Faction;
using populous::SettlementSim;

populous::TerrainMap makeFlatIsland(int w, int h, int landHeight = 2) {
    populous::TerrainMap map(w, h, 0);
    for (int y = 1; y < h - 1; ++y) {
        for (int x = 1; x < w - 1; ++x) {
            map.setHeight(x, y, landHeight);
        }
    }
    return map;
}

void testManaGatingAndSingleTrigger() {
    auto map = makeFlatIsland(18, 14, 2);
    SettlementSim sim;
    EXPECT(!sim.triggerArmageddon(map));
    sim.grantMana(SettlementSim::kArmageddonManaCost - 1.0f);
    EXPECT(!sim.triggerArmageddon(map));
    sim.grantMana(1.0f);
    EXPECT(sim.triggerArmageddon(map));
    EXPECT(sim.isArmageddonActive());
    EXPECT(sim.mana() == 0.0f);
    EXPECT(sim.armageddonCenterX() == map.width() / 2);
    EXPECT(sim.armageddonCenterY() == map.height() / 2);

    // Cannot trigger twice while active.
    sim.grantMana(SettlementSim::kArmageddonManaCost);
    EXPECT(!sim.triggerArmageddon(map));
}

void testBothTribesAbandonHutsAndEvacuate() {
    auto map = makeFlatIsland(20, 14, 2);
    SettlementSim sim;
    EXPECT(sim.placeBuilding(map, 4, 7, BuildingType::Hut, Faction::Player, 4));
    EXPECT(sim.placeBuilding(map, 15, 7, BuildingType::Castle, Faction::Enemy, 6));
    EXPECT(sim.placeMagnet(map, 5, 5));

    sim.grantMana(SettlementSim::kArmageddonManaCost);
    EXPECT(sim.triggerArmageddon(map));

    EXPECT(sim.buildings().empty());
    EXPECT(!sim.magnet().active);
    const auto st = sim.stats();
    EXPECT(st.armageddonActive);
    EXPECT(st.housedPopulation == 0);
    EXPECT(st.wanderingFollowers == 4);
    EXPECT(st.enemyFollowers == 6);
}

void testArmageddonResolvesPlayerVictory() {
    auto map = makeFlatIsland(20, 14, 2);
    SettlementSim sim;
    EXPECT(sim.placeBuilding(map, 4, 7, BuildingType::Castle, Faction::Player, 10));
    EXPECT(sim.placeBuilding(map, 15, 7, BuildingType::Tent, Faction::Enemy, 2));

    EXPECT(sim.triggerArmageddon(map, false));
    for (int i = 0; i < 400 && sim.isArmageddonActive(); ++i) {
        sim.step(map, 0.1f);
    }

    EXPECT(!sim.isArmageddonActive());
    EXPECT(sim.armageddonOutcome() == ArmageddonOutcome::PlayerVictory);
    EXPECT(sim.stats().armageddonOutcome == ArmageddonOutcome::PlayerVictory);
    EXPECT(sim.stats().wanderingFollowers > 0);
    EXPECT(sim.stats().enemyFollowers == 0);

    // Cannot re-trigger after outcome without reset.
    EXPECT(!sim.triggerArmageddon(map, false));

    sim.reset();
    EXPECT(!sim.isArmageddonActive());
    EXPECT(sim.armageddonOutcome() == ArmageddonOutcome::None);
}

void testArmageddonResolvesEnemyVictoryAndDraw() {
    // Enemy victory when enemy outnumbers player.
    {
        auto map = makeFlatIsland(20, 14, 2);
        SettlementSim sim;
        EXPECT(sim.placeBuilding(map, 4, 7, BuildingType::Tent, Faction::Player, 2));
        EXPECT(sim.placeBuilding(map, 15, 7, BuildingType::Castle, Faction::Enemy, 10));

        EXPECT(sim.triggerArmageddon(map, false));
        for (int i = 0; i < 400 && sim.isArmageddonActive(); ++i) {
            sim.step(map, 0.1f);
        }

        EXPECT(!sim.isArmageddonActive());
        EXPECT(sim.armageddonOutcome() == ArmageddonOutcome::EnemyVictory);
        EXPECT(sim.stats().wanderingFollowers == 0);
        EXPECT(sim.stats().enemyFollowers > 0);
    }

    // Draw when neither tribe has any followers.
    {
        auto map = makeFlatIsland(16, 12, 2);
        SettlementSim sim;
        EXPECT(sim.triggerArmageddon(map, false));
        sim.step(map, 0.1f);
        EXPECT(!sim.isArmageddonActive());
        EXPECT(sim.armageddonOutcome() == ArmageddonOutcome::Draw);
    }
}

void testWanderingKnightsWildmenSwampAndCap() {
    // 1. Existing wandering followers, knights, wildmen, and swamp traps.
    {
        auto map = makeFlatIsland(20, 14, 2);
        SettlementSim sim;
        EXPECT(sim.spawnFollower(map, 4, 7, Faction::Player));
        EXPECT(sim.spawnFollower(map, 4, 8, Faction::Player));
        sim.whistleFollowers(4, 7, 2);
        sim.grantMana(SettlementSim::kKnightPromotionManaCost);
        const std::uint32_t knightId = sim.promoteStrongestFollowerToKnight(4, 7);
        EXPECT(knightId != 0);

        EXPECT(sim.spawnFollower(map, 15, 7, Faction::Enemy));
        EXPECT(sim.spawnFollower(map, 2, 2, Faction::Wild));

        // Place a swamp at the island center so charging followers can trigger it.
        sim.grantMana(SettlementSim::kSwampManaCost);
        EXPECT(sim.castMiracle(populous::MiracleType::Swamp, map, map.width() / 2, map.height() / 2));

        EXPECT(sim.triggerArmageddon(map, false));
        for (const auto& f : sim.followers()) {
            EXPECT(!f.whistled);
            EXPECT(!f.charging);
        }

        for (int i = 0; i < 400 && sim.isArmageddonActive(); ++i) {
            sim.step(map, 0.1f);
        }
        EXPECT(!sim.isArmageddonActive());
        // Wildmen remain neutral and do not block victory/draw resolution.
        EXPECT(sim.stats().wildFollowers == 1);
        EXPECT(sim.armageddonOutcome() != ArmageddonOutcome::None);
    }

    // 2. Cap enforcement at kMaxArmageddonFollowers with fair evacuation across buildings.
    {
        auto map = makeFlatIsland(30, 20, 2);
        SettlementSim sim;
        for (int i = 0; i < 8; ++i) {
            EXPECT(sim.placeBuilding(map, 3 + i * 3, 4, BuildingType::Castle, Faction::Player, 20));
        }
        EXPECT(sim.placeBuilding(map, 15, 14, BuildingType::Castle, Faction::Enemy, 20));

        EXPECT(sim.triggerArmageddon(map, false));
        const auto st = sim.stats();
        EXPECT(static_cast<int>(sim.followers().size()) == SettlementSim::kMaxArmageddonFollowers);
        EXPECT(st.wanderingFollowers > 0);
        EXPECT(st.enemyFollowers > 0);
    }

    // 3. Water-only terrain rejects Armageddon without spending mana.
    {
        populous::TerrainMap waterMap(12, 12, 0);
        SettlementSim sim;
        sim.grantMana(SettlementSim::kArmageddonManaCost);
        EXPECT(!sim.triggerArmageddon(waterMap));
        EXPECT(sim.mana() == SettlementSim::kArmageddonManaCost);
        EXPECT(!sim.isArmageddonActive());
    }
}

} // namespace

int main() {
    testManaGatingAndSingleTrigger();
    testBothTribesAbandonHutsAndEvacuate();
    testArmageddonResolvesPlayerVictory();
    testArmageddonResolvesEnemyVictoryAndDraw();
    testWanderingKnightsWildmenSwampAndCap();

    if (g_failures > 0) {
        std::cerr << g_failures << " Armageddon test(s) failed.\n";
        return EXIT_FAILURE;
    }
    std::cout << "All Armageddon tests passed.\n";
    return EXIT_SUCCESS;
}
