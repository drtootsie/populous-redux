#include "terrain.hpp"

#include <algorithm>
#include <utility>

namespace populous {

namespace {

constexpr int DX[4] = {1, -1, 0, 0};
constexpr int DY[4] = {0, 0, 1, -1};

constexpr int to_index(int x, int y) noexcept {
    return y * GRID_COLS + x;
}

} // namespace

void TerrainMap::initialize_default_island() noexcept {
    heights.fill(MIN_HEIGHT);
    for (int y = 3; y < 15; ++y) {
        for (int x = 5; x < 27; ++x) {
            heights[to_index(x, y)] = (x > 9 && x < 22 && y > 5 && y < 12) ? 2 : 1;
        }
    }
}

bool TerrainMap::in_bounds(int x, int y) const noexcept {
    return x >= 0 && x < GRID_COLS && y >= 0 && y < GRID_ROWS;
}

int TerrainMap::at(int x, int y) const noexcept {
    if (!in_bounds(x, y)) return MIN_HEIGHT;
    return heights[to_index(x, y)];
}

void TerrainMap::set(int x, int y, int h) noexcept {
    if (!in_bounds(x, y)) return;
    heights[to_index(x, y)] = std::clamp(h, MIN_HEIGHT, MAX_HEIGHT);
}

void TerrainMap::propagate_slope(int start_x, int start_y, bool raising) noexcept {
    std::array<std::pair<int, int>, GRID_COLS * GRID_ROWS> queue{};
    int head = 0;
    int tail = 0;
    queue[tail++] = {start_x, start_y};

    while (head < tail) {
        const auto [cx, cy] = queue[head++];
        const int ch = at(cx, cy);

        for (int d = 0; d < 4; ++d) {
            const int nx = cx + DX[d];
            const int ny = cy + DY[d];
            if (!in_bounds(nx, ny)) continue;

            const int nh = at(nx, ny);
            if (raising && nh < ch - 1) {
                set(nx, ny, ch - 1);
                queue[tail++] = {nx, ny};
            } else if (!raising && nh > ch + 1) {
                set(nx, ny, ch + 1);
                queue[tail++] = {nx, ny};
            }
        }
    }
}

bool TerrainMap::raise_tile(int x, int y) noexcept {
    if (!in_bounds(x, y) || at(x, y) >= MAX_HEIGHT) return false;
    set(x, y, at(x, y) + 1);
    propagate_slope(x, y, true);
    return true;
}

bool TerrainMap::lower_tile(int x, int y) noexcept {
    if (!in_bounds(x, y) || at(x, y) <= MIN_HEIGHT) return false;
    set(x, y, at(x, y) - 1);
    propagate_slope(x, y, false);
    return true;
}

bool TerrainMap::is_coastal(int x, int y) const noexcept {
    if (!in_bounds(x, y) || at(x, y) <= MIN_HEIGHT) return false;
    for (int d = 0; d < 4; ++d) {
        const int nx = x + DX[d];
        const int ny = y + DY[d];
        if (in_bounds(nx, ny) && at(nx, ny) == MIN_HEIGHT) {
            return true;
        }
    }
    return false;
}

int TerrainMap::apply_coastal_erosion() noexcept {
    const auto snapshot = heights;
    int eroded = 0;

    for (int y = 0; y < GRID_ROWS; ++y) {
        for (int x = 0; x < GRID_COLS; ++x) {
            if (snapshot[to_index(x, y)] != 1) continue;

            int water_neighbors = 0;
            for (int d = 0; d < 4; ++d) {
                const int nx = x + DX[d];
                const int ny = y + DY[d];
                if (!in_bounds(nx, ny) || snapshot[to_index(nx, ny)] == MIN_HEIGHT) {
                    ++water_neighbors;
                }
            }

            if (water_neighbors >= 3) {
                heights[to_index(x, y)] = MIN_HEIGHT;
                ++eroded;
            }
        }
    }

    return eroded;
}

int TerrainMap::plateau_tier(int x, int y) const noexcept {
    const int h = at(x, y);
    if (h <= MIN_HEIGHT) return 0;

    // Check largest uniform-height square (3x3 then 2x2) containing (x, y).
    for (int size = 3; size >= 2; --size) {
        for (int oy = 0; oy < size; ++oy) {
            for (int ox = 0; ox < size; ++ox) {
                const int sx = x - ox;
                const int sy = y - oy;
                if (!in_bounds(sx, sy) || !in_bounds(sx + size - 1, sy + size - 1)) {
                    continue;
                }

                bool uniform = true;
                for (int dy = 0; dy < size && uniform; ++dy) {
                    for (int dx = 0; dx < size; ++dx) {
                        if (at(sx + dx, sy + dy) != h) {
                            uniform = false;
                            break;
                        }
                    }
                }
                if (uniform) return size;
            }
        }
    }

    return 1;
}

int TerrainMap::count_land_tiles() const noexcept {
    int count = 0;
    for (int h : heights) {
        if (h > MIN_HEIGHT) ++count;
    }
    return count;
}

int TerrainMap::count_plateau_tiles(int min_tier) const noexcept {
    int count = 0;
    for (int y = 0; y < GRID_ROWS; ++y) {
        for (int x = 0; x < GRID_COLS; ++x) {
            if (plateau_tier(x, y) >= min_tier) ++count;
        }
    }
    return count;
}

} // namespace populous
