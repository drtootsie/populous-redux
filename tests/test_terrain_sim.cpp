#include "terrain_sim.hpp"

#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

int g_failures = 0;

void expect(bool cond, const char* expr, int line) {
    if (!cond) {
        std::cerr << "FAIL (line " << line << "): " << expr << '\n';
        ++g_failures;
    }
}

#define EXPECT(expr) expect((expr), #expr, __LINE__)

void testRaiseAndLowerWithSlopePropagation() {
    populous::TerrainMap map(7, 7, 0);
    EXPECT(map.heightAt(3, 3) == 0);
    EXPECT(map.isWater(3, 3));

    // Raise center to 3; neighbors must step down smoothly (|delta| <= 1).
    EXPECT(map.raiseAt(3, 3));
    EXPECT(map.heightAt(3, 3) == 1);
    EXPECT(!map.isWater(3, 3));

    EXPECT(map.raiseAt(3, 3));
    EXPECT(map.heightAt(3, 3) == 2);
    EXPECT(map.heightAt(3, 2) == 1);
    EXPECT(map.heightAt(3, 4) == 1);
    EXPECT(map.heightAt(2, 3) == 1);
    EXPECT(map.heightAt(4, 3) == 1);

    EXPECT(map.raiseAt(3, 3));
    EXPECT(map.heightAt(3, 3) == 3);
    EXPECT(map.heightAt(3, 2) == 2);
    EXPECT(map.heightAt(3, 1) == 1);

    // Max height clamping.
    EXPECT(map.raiseAt(3, 3));
    EXPECT(map.heightAt(3, 3) == populous::TerrainMap::kMaxHeight);
    EXPECT(!map.raiseAt(3, 3));

    // Lowering center pulls steep neighbors down to maintain |delta| <= 1.
    EXPECT(map.lowerAt(3, 3));
    EXPECT(map.heightAt(3, 3) == 3);
    EXPECT(map.lowerAt(3, 3));
    EXPECT(map.heightAt(3, 3) == 2);
    EXPECT(map.lowerAt(3, 3));
    EXPECT(map.heightAt(3, 3) == 1);
    EXPECT(map.heightAt(3, 2) <= 2);

    // Out-of-bounds safety.
    EXPECT(!map.raiseAt(-1, 0));
    EXPECT(!map.lowerAt(7, 7));
}

void testCoastalErosion() {
    populous::TerrainMap map(8, 8, 0);

    // 1. Isolated 1-tile islet at (1, 1) has 4 water neighbors -> erodes to 0.
    map.setHeight(1, 1, 1);

    // 2. Solid 3x3 island at [4..6] x [4..6] -> corners have only 2 water neighbors,
    //    so the 3x3 island must survive erosion.
    for (int y = 4; y <= 6; ++y) {
        for (int x = 4; x <= 6; ++x) {
            map.setHeight(x, y, 1);
        }
    }

    // 3. 1-tile peninsula jutting out at (3, 5) has 3 water neighbors -> erodes.
    map.setHeight(3, 5, 1);

    const int eroded = map.erodeCoast(1);
    EXPECT(eroded == 2);
    EXPECT(map.isWater(1, 1));
    EXPECT(map.isWater(3, 5));

    for (int y = 4; y <= 6; ++y) {
        for (int x = 4; x <= 6; ++x) {
            EXPECT(map.heightAt(x, y) == 1);
        }
    }

    // Subsequent pass should erode 0 tiles since coast is now stable.
    EXPECT(map.erodeCoast(3) == 0);
}

void testFlatlandPlateauDetection() {
    populous::TerrainMap map(8, 8, 0);

    // Create a 3x3 plateau of height 2 at (1, 1)..(3, 3).
    for (int y = 1; y <= 3; ++y) {
        for (int x = 1; x <= 3; ++x) {
            map.setHeight(x, y, 2);
        }
    }

    // Water tiles must not count as plateaus.
    EXPECT(map.plateauSizeAt(0, 0) == 0);
    EXPECT(!map.isFlatSquare(0, 0, 1));

    // Anchor at (1, 1) should be a 3x3 plateau.
    EXPECT(map.isFlatSquare(1, 1, 3));
    EXPECT(!map.isFlatSquare(1, 1, 4));
    EXPECT(map.plateauSizeAt(1, 1) == 3);

    const std::vector<populous::Plateau> plateaus3 = map.detectPlateaus(3);
    EXPECT(plateaus3.size() == 1);
    if (!plateaus3.empty()) {
        EXPECT(plateaus3[0].x == 1);
        EXPECT(plateaus3[0].y == 1);
        EXPECT(plateaus3[0].size == 3);
        EXPECT(plateaus3[0].height == 2);
    }

    // Raising the waterline to 2 submerges the plateau.
    map.setWaterline(2);
    EXPECT(map.detectPlateaus(2).empty());
    EXPECT(map.plateauSizeAt(1, 1) == 0);

    // Restoring waterline to 0 and sculpting (2, 2) up breaks the 3x3 plateau.
    map.setWaterline(0);
    EXPECT(map.raiseAt(2, 2));
    EXPECT(map.detectPlateaus(3).empty());
}

} // namespace

int main() {
    testRaiseAndLowerWithSlopePropagation();
    testCoastalErosion();
    testFlatlandPlateauDetection();

    if (g_failures != 0) {
        std::cerr << g_failures << " assertion(s) failed.\n";
        return EXIT_FAILURE;
    }
    std::cout << "All terrain_sim tests passed.\n";
    return EXIT_SUCCESS;
}
