#include "terrain.hpp"

#include <cstdlib>
#include <iostream>

#define CHECK(cond)                                                            \
    do {                                                                       \
        if (!(cond)) {                                                         \
            std::cerr << "FAIL: " << #cond << " at " << __FILE__ << ":"        \
                      << __LINE__ << "\n";                                     \
            return 1;                                                          \
        }                                                                      \
    } while (false)

namespace {

int test_bounds_and_default_island() {
    populous::TerrainMap map;
    CHECK(map.in_bounds(0, 0));
    CHECK(map.in_bounds(populous::kGridCols - 1, populous::kGridRows - 1));
    CHECK(!map.in_bounds(-1, 0));
    CHECK(!map.in_bounds(populous::kGridCols, 0));
    CHECK(!map.in_bounds(0, populous::kGridRows));

    CHECK(map.is_water(0, 0));
    CHECK(map.get_height(16, 9) == 2);
    CHECK(map.get_height(6, 4) == 1);
    CHECK(map.land_tile_count() > 0);
    return 0;
}

int test_raise_slope_propagation() {
    populous::TerrainMap map;
    map.clear(0);

    // Raise center tile to max height (4) one step at a time
    for (int i = 0; i < 4; ++i) {
        CHECK(map.raise(10, 10) > 0);
    }
    CHECK(map.get_height(10, 10) == 4);
    // Raising past max height should be a no-op
    CHECK(map.raise(10, 10) == 0);

    // Verify slope constraint across entire grid: |h(a) - h(b)| <= 1
    for (int y = 0; y < populous::kGridRows; ++y) {
        for (int x = 0; x < populous::kGridCols; ++x) {
            const int h = map.get_height(x, y);
            if (x + 1 < populous::kGridCols) {
                CHECK(std::abs(h - map.get_height(x + 1, y)) <= 1);
            }
            if (y + 1 < populous::kGridRows) {
                CHECK(std::abs(h - map.get_height(x, y + 1)) <= 1);
            }
        }
    }

    // Immediate neighbors must be at height 3
    CHECK(map.get_height(11, 10) == 3);
    CHECK(map.get_height(9, 10) == 3);
    CHECK(map.get_height(10, 11) == 3);
    CHECK(map.get_height(10, 9) == 3);
    return 0;
}

int test_lower_slope_propagation() {
    populous::TerrainMap map;
    map.clear(3);

    for (int i = 0; i < 3; ++i) {
        CHECK(map.lower(8, 8) > 0);
    }
    CHECK(map.get_height(8, 8) == 0);
    // Lowering past min height should be a no-op
    CHECK(map.lower(8, 8) == 0);

    for (int y = 0; y < populous::kGridRows; ++y) {
        for (int x = 0; x < populous::kGridCols; ++x) {
            const int h = map.get_height(x, y);
            if (x + 1 < populous::kGridCols) {
                CHECK(std::abs(h - map.get_height(x + 1, y)) <= 1);
            }
            if (y + 1 < populous::kGridRows) {
                CHECK(std::abs(h - map.get_height(x, y + 1)) <= 1);
            }
        }
    }

    CHECK(map.get_height(9, 8) == 1);
    CHECK(map.get_height(7, 8) == 1);
    return 0;
}

int test_flatland_plateau_detection() {
    populous::TerrainMap map;
    map.clear(0);

    // Water is never a flat buildable plateau
    CHECK(!map.is_flat_tile(5, 5));
    CHECK(!map.is_flat_plateau(5, 5, 2));

    // Create a 3x3 flatland at height 1
    for (int y = 4; y <= 6; ++y) {
        for (int x = 4; x <= 6; ++x) {
            map.set_height_raw(x, y, 1);
        }
    }

    // Center of 3x3 has all 4 cardinal neighbors at height 1
    CHECK(map.is_flat_tile(5, 5));
    // Edge of 3x3 borders water so is_flat_tile is false
    CHECK(!map.is_flat_tile(4, 5));

    // 3x3 plateau at (4,4) and four 2x2 plateaus inside it
    CHECK(map.is_flat_plateau(4, 4, 3));
    CHECK(map.find_plateaus(3).size() == 1);
    CHECK(map.find_plateaus(2).size() == 4);

    // Raising one corner breaks the 3x3 plateau
    map.set_height_raw(4, 4, 2);
    CHECK(!map.is_flat_plateau(4, 4, 3));
    CHECK(map.find_plateaus(3).empty());
    return 0;
}

int test_coastal_erosion() {
    populous::TerrainMap map;
    map.clear(0);

    // Isolated 1x1 island at (2,2) -> 4 water neighbors -> should erode
    map.set_height_raw(2, 2, 1);

    // 2x2 island at (10..11, 10..11) -> each tile has only 2 water neighbors -> should survive
    map.set_height_raw(10, 10, 1);
    map.set_height_raw(11, 10, 1);
    map.set_height_raw(10, 11, 1);
    map.set_height_raw(11, 11, 1);

    // High spire at (20,5) height 2 -> should not erode directly
    map.set_height_raw(20, 5, 2);

    const int eroded = map.erode_coast(3);
    CHECK(eroded == 1);
    CHECK(map.is_water(2, 2));
    CHECK(map.is_land(10, 10));
    CHECK(map.is_land(11, 11));
    CHECK(map.get_height(20, 5) == 2);
    return 0;
}

}  // namespace

int main() {
    if (test_bounds_and_default_island() != 0) return 1;
    if (test_raise_slope_propagation() != 0) return 1;
    if (test_lower_slope_propagation() != 0) return 1;
    if (test_flatland_plateau_detection() != 0) return 1;
    if (test_coastal_erosion() != 0) return 1;
    std::cout << "All terrain_tests passed.\n";
    return 0;
}
