#include "terrain.hpp"

#undef NDEBUG
#include <cassert>
#include <cmath>
#include <iostream>

using namespace populous;

namespace {

void test_default_island_layout() {
    TerrainMap map;
    map.initialize_default_island();

    assert(map.at(0, 0) == MIN_HEIGHT);
    assert(map.at(5, 3) == 1);
    assert(map.at(15, 8) == 2);
    assert(map.count_land_tiles() == (27 - 5) * (15 - 3)); // 22 * 12 = 264
}

void test_raise_and_lower_clamping_and_bounds() {
    TerrainMap map;
    assert(!map.raise_tile(-1, 0));
    assert(!map.lower_tile(GRID_COLS, GRID_ROWS));

    // Cannot lower water below MIN_HEIGHT.
    assert(!map.lower_tile(0, 0));
    assert(map.at(0, 0) == MIN_HEIGHT);

    // Raise to MAX_HEIGHT and verify clamping.
    for (int i = 0; i < MAX_HEIGHT; ++i) {
        assert(map.raise_tile(10, 10));
    }
    assert(map.at(10, 10) == MAX_HEIGHT);
    assert(!map.raise_tile(10, 10));
    assert(map.at(10, 10) == MAX_HEIGHT);
}

void test_slope_one_propagation() {
    TerrainMap map;
    // Raising (10, 10) from 0 -> 4 should smoothly grade cardinal neighbors:
    // distance 1 -> 3, distance 2 -> 2, distance 3 -> 1.
    for (int i = 0; i < 4; ++i) {
        assert(map.raise_tile(10, 10));
    }
    assert(map.at(10, 10) == 4);
    assert(map.at(11, 10) == 3);
    assert(map.at(12, 10) == 2);
    assert(map.at(13, 10) == 1);
    assert(map.at(14, 10) == 0);

    // Verify no adjacent pair differs by more than 1 across the whole map.
    for (int y = 0; y < GRID_ROWS; ++y) {
        for (int x = 0; x < GRID_COLS; ++x) {
            if (x + 1 < GRID_COLS) {
                assert(std::abs(map.at(x, y) - map.at(x + 1, y)) <= 1);
            }
            if (y + 1 < GRID_ROWS) {
                assert(std::abs(map.at(x, y) - map.at(x, y + 1)) <= 1);
            }
        }
    }

    // Lowering (10, 10) down to 0 should pull neighbors down to preserve slope <= 1.
    for (int i = 0; i < 4; ++i) {
        assert(map.lower_tile(10, 10));
    }
    assert(map.at(10, 10) == 0);
    assert(map.at(11, 10) <= 1);
    assert(map.at(12, 10) <= 2);
}

void test_plateau_detection() {
    TerrainMap map;
    // Water has plateau tier 0.
    assert(map.plateau_tier(2, 2) == 0);

    // Isolated 1x1 land tile has tier 1.
    map.set(2, 2, 1);
    assert(map.plateau_tier(2, 2) == 1);

    // Build a 2x2 flat plateau at (5..6, 5..6).
    for (int y = 5; y <= 6; ++y) {
        for (int x = 5; x <= 6; ++x) {
            map.set(x, y, 2);
        }
    }
    assert(map.plateau_tier(5, 5) == 2);
    assert(map.plateau_tier(6, 6) == 2);

    // Expand to 3x3 at (5..7, 5..7).
    for (int i = 5; i <= 7; ++i) {
        map.set(7, i, 2);
        map.set(i, 7, 2);
    }
    assert(map.plateau_tier(5, 5) == 3);
    assert(map.plateau_tier(7, 7) == 3);
    assert(map.count_plateau_tiles(3) == 9);
}

void test_coastal_detection_and_erosion() {
    TerrainMap map;
    // Create a 2x2 solid block at (10..11, 10..11) plus a 1-tile peninsula at (12, 10).
    map.set(10, 10, 1);
    map.set(11, 10, 1);
    map.set(10, 11, 1);
    map.set(11, 11, 1);
    map.set(12, 10, 1); // 3 water neighbors: N, S, E

    assert(map.is_coastal(10, 10));
    assert(map.is_coastal(12, 10));
    assert(!map.is_coastal(0, 0));

    const int eroded = map.apply_coastal_erosion();
    assert(eroded == 1);
    assert(map.at(12, 10) == MIN_HEIGHT);
    // Solid 2x2 block has only 2 water neighbors per tile, so it survives erosion.
    assert(map.at(10, 10) == 1);
    assert(map.at(11, 10) == 1);
    assert(map.at(10, 11) == 1);
    assert(map.at(11, 11) == 1);
}

} // namespace

int main() {
    test_default_island_layout();
    test_raise_and_lower_clamping_and_bounds();
    test_slope_one_propagation();
    test_plateau_detection();
    test_coastal_detection_and_erosion();
    std::cout << "All terrain tests passed.\n";
    return 0;
}
