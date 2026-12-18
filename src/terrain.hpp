#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <queue>
#include <vector>

namespace populous {

constexpr int kGridCols = 32;
constexpr int kGridRows = 18;
constexpr int kMinHeight = 0;
constexpr int kMaxHeight = 4;
constexpr int kWaterLevel = 0;

struct TileCoord {
    int x = 0;
    int y = 0;
};

class TerrainMap {
public:
    TerrainMap() { reset_default_island(); }

    void reset_default_island() {
        heights_.fill(kWaterLevel);
        for (int y = 3; y < 15; ++y) {
            for (int x = 5; x < 27; ++x) {
                heights_[index(x, y)] = (x > 9 && x < 22 && y > 5 && y < 12) ? 2 : 1;
            }
        }
    }

    void clear(int height = kWaterLevel) {
        heights_.fill(clamp_height(height));
    }

    bool in_bounds(int x, int y) const noexcept {
        return x >= 0 && x < kGridCols && y >= 0 && y < kGridRows;
    }

    int get_height(int x, int y) const noexcept {
        if (!in_bounds(x, y)) return kWaterLevel;
        return heights_[index(x, y)];
    }

    void set_height_raw(int x, int y, int h) noexcept {
        if (!in_bounds(x, y)) return;
        heights_[index(x, y)] = clamp_height(h);
    }

    // Populous-style raise: raises (x, y) by 1 (up to kMaxHeight) and propagates
    // upward to 4-connected neighbors so no adjacent pair differs by more than 1.
    // Returns number of tiles modified.
    int raise(int x, int y) {
        if (!in_bounds(x, y)) return 0;
        const int target = get_height(x, y);
        if (target >= kMaxHeight) return 0;

        return propagate_height(x, y, target + 1, true);
    }

    // Populous-style lower: lowers (x, y) by 1 (down to kMinHeight) and propagates
    // downward to 4-connected neighbors so no adjacent pair differs by more than 1.
    // Returns number of tiles modified.
    int lower(int x, int y) {
        if (!in_bounds(x, y)) return 0;
        const int target = get_height(x, y);
        if (target <= kMinHeight) return 0;

        return propagate_height(x, y, target - 1, false);
    }

    bool is_water(int x, int y) const noexcept {
        return get_height(x, y) <= kWaterLevel;
    }

    bool is_land(int x, int y) const noexcept {
        return get_height(x, y) > kWaterLevel;
    }

    // True if (x, y) is land and all 4 cardinal neighbors have the exact same height.
    bool is_flat_tile(int x, int y) const noexcept {
        if (!in_bounds(x, y) || is_water(x, y)) return false;
        const int h = get_height(x, y);
        static constexpr int dx[4] = {1, -1, 0, 0};
        static constexpr int dy[4] = {0, 0, 1, -1};
        for (int i = 0; i < 4; ++i) {
            if (get_height(x + dx[i], y + dy[i]) != h) {
                return false;
            }
        }
        return true;
    }

    // True if a square plateau of size x size starting at top-left (x, y)
    // is within bounds, above water, and completely uniform in height.
    bool is_flat_plateau(int x, int y, int size) const noexcept {
        if (size <= 0 || !in_bounds(x, y) || !in_bounds(x + size - 1, y + size - 1)) {
            return false;
        }
        const int h = get_height(x, y);
        if (h <= kWaterLevel) return false;
        for (int py = y; py < y + size; ++py) {
            for (int px = x; px < x + size; ++px) {
                if (get_height(px, py) != h) return false;
            }
        }
        return true;
    }

    // Returns top-left coordinates of all flat plateaus of the given size (e.g. 2 for 2x2).
    std::vector<TileCoord> find_plateaus(int size = 2) const {
        std::vector<TileCoord> result;
        if (size <= 0) return result;
        for (int y = 0; y <= kGridRows - size; ++y) {
            for (int x = 0; x <= kGridCols - size; ++x) {
                if (is_flat_plateau(x, y, size)) {
                    result.push_back({x, y});
                }
            }
        }
        return result;
    }

    // Counts how many 4-connected neighbors of (x, y) are water (out-of-bounds counts as water).
    int adjacent_water_count(int x, int y) const noexcept {
        static constexpr int dx[4] = {1, -1, 0, 0};
        static constexpr int dy[4] = {0, 0, 1, -1};
        int count = 0;
        for (int i = 0; i < 4; ++i) {
            if (is_water(x + dx[i], y + dy[i])) {
                ++count;
            }
        }
        return count;
    }

    // Coastal erosion pass: any land tile at height 1 with at least `min_water_neighbors`
    // cardinal water neighbors erodes into water (height 0).
    // Returns the number of tiles eroded.
    int erode_coast(int min_water_neighbors = 3) {
        std::vector<TileCoord> to_erode;
        for (int y = 0; y < kGridRows; ++y) {
            for (int x = 0; x < kGridCols; ++x) {
                if (get_height(x, y) == kWaterLevel + 1 &&
                    adjacent_water_count(x, y) >= min_water_neighbors) {
                    to_erode.push_back({x, y});
                }
            }
        }
        for (const auto& c : to_erode) {
            heights_[index(c.x, c.y)] = kWaterLevel;
        }
        return static_cast<int>(to_erode.size());
    }

    int land_tile_count() const noexcept {
        int count = 0;
        for (int h : heights_) {
            if (h > kWaterLevel) ++count;
        }
        return count;
    }

private:
    static constexpr std::size_t index(int x, int y) noexcept {
        return static_cast<std::size_t>(y * kGridCols + x);
    }

    static constexpr int clamp_height(int h) noexcept {
        return std::clamp(h, kMinHeight, kMaxHeight);
    }

    int propagate_height(int start_x, int start_y, int new_height, bool raising) {
        std::queue<TileCoord> q;
        int modified = 0;

        heights_[index(start_x, start_y)] = clamp_height(new_height);
        ++modified;
        q.push({start_x, start_y});

        static constexpr int dx[4] = {1, -1, 0, 0};
        static constexpr int dy[4] = {0, 0, 1, -1};

        while (!q.empty()) {
            const TileCoord cur = q.front();
            q.pop();
            const int cur_h = get_height(cur.x, cur.y);

            for (int i = 0; i < 4; ++i) {
                const int nx = cur.x + dx[i];
                const int ny = cur.y + dy[i];
                if (!in_bounds(nx, ny)) continue;

                const int nh = get_height(nx, ny);
                if (raising && cur_h - nh > 1) {
                    heights_[index(nx, ny)] = cur_h - 1;
                    ++modified;
                    q.push({nx, ny});
                } else if (!raising && nh - cur_h > 1) {
                    heights_[index(nx, ny)] = cur_h + 1;
                    ++modified;
                    q.push({nx, ny});
                }
            }
        }
        return modified;
    }

    std::array<int, kGridCols * kGridRows> heights_{};
};

}  // namespace populous
