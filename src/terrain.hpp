#pragma once

#include <array>

namespace populous {

constexpr int GRID_COLS = 32;
constexpr int GRID_ROWS = 18;
constexpr int MIN_HEIGHT = 0; // Waterline
constexpr int MAX_HEIGHT = 4; // Snowpeak

/// Tile-based heightmap supporting Populous-style slope-1 sculpting,
/// coastal erosion, and flatland plateau detection.
struct TerrainMap {
    std::array<int, GRID_COLS * GRID_ROWS> heights{};

    /// Populates the default starting island with a raised central plateau.
    void initialize_default_island() noexcept;

    [[nodiscard]] bool in_bounds(int x, int y) const noexcept;
    [[nodiscard]] int at(int x, int y) const noexcept;
    void set(int x, int y, int h) noexcept;

    /// Raises tile (x, y) by 1 (up to MAX_HEIGHT) and enforces max-slope-1
    /// across cardinal neighbors. Returns true if the tile was raised.
    bool raise_tile(int x, int y) noexcept;

    /// Lowers tile (x, y) by 1 (down to MIN_HEIGHT) and enforces max-slope-1
    /// across cardinal neighbors. Returns true if the tile was lowered.
    bool lower_tile(int x, int y) noexcept;

    /// Returns true if (x, y) is land (height > 0) adjacent to at least one
    /// cardinal water tile (height == 0).
    [[nodiscard]] bool is_coastal(int x, int y) const noexcept;

    /// Erodes exposed height-1 coastal peninsulas (tiles with >= 3 cardinal
    /// water neighbors) back to waterline. Returns the number of tiles eroded.
    int apply_coastal_erosion() noexcept;

    /// Returns the side length (1, 2, or 3) of the largest uniform-height land
    /// square (up to 3x3) containing (x, y), or 0 if (x, y) is water.
    [[nodiscard]] int plateau_tier(int x, int y) const noexcept;

    /// Counts total land tiles (height > 0).
    [[nodiscard]] int count_land_tiles() const noexcept;

    /// Counts land tiles belonging to at least a min_tier x min_tier plateau.
    [[nodiscard]] int count_plateau_tiles(int min_tier = 2) const noexcept;

private:
    void propagate_slope(int start_x, int start_y, bool raising) noexcept;
};

} // namespace populous
