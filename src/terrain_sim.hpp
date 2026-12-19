#pragma once

#include <algorithm>
#include <cstdint>
#include <queue>
#include <utility>
#include <vector>

namespace populous {

struct Plateau {
    int x = 0;
    int y = 0;
    int size = 0;
    int height = 0;
};

class TerrainMap {
public:
    static constexpr int kMinHeight = 0;
    static constexpr int kMaxHeight = 4;

    TerrainMap(int width = 32, int height = 18, int waterline = 0)
        : width_(std::max(1, width)),
          height_(std::max(1, height)),
          waterline_(std::clamp(waterline, kMinHeight, kMaxHeight - 1)),
          heights_(static_cast<std::size_t>(width_ * height_), kMinHeight),
          lava_(static_cast<std::size_t>(width_ * height_), 0),
          fertile_(static_cast<std::size_t>(width_ * height_), 0) {}

    int width() const noexcept { return width_; }
    int height() const noexcept { return height_; }
    int waterline() const noexcept { return waterline_; }

    void setWaterline(int level) noexcept {
        waterline_ = std::clamp(level, kMinHeight, kMaxHeight - 1);
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                if (isWater(x, y)) {
                    fertile_[index(x, y)] = 0;
                }
            }
        }
    }

    bool inBounds(int x, int y) const noexcept {
        return x >= 0 && x < width_ && y >= 0 && y < height_;
    }

    int heightAt(int x, int y) const noexcept {
        if (!inBounds(x, y)) return kMinHeight;
        return heights_[index(x, y)];
    }

    void setHeight(int x, int y, int h) noexcept {
        if (!inBounds(x, y)) return;
        heights_[index(x, y)] = std::clamp(h, kMinHeight, kMaxHeight);
    }

    bool isWater(int x, int y) const noexcept {
        return heightAt(x, y) <= waterline_;
    }

    bool isLava(int x, int y) const noexcept {
        if (!inBounds(x, y)) return false;
        return lava_[index(x, y)] != 0;
    }

    void setLava(int x, int y, bool lava) noexcept {
        if (!inBounds(x, y)) return;
        const std::size_t idx = index(x, y);
        lava_[idx] = lava ? 1 : 0;
        if (lava) {
            fertile_[idx] = 0;
        }
    }

    bool isFertile(int x, int y) const noexcept {
        if (!inBounds(x, y) || isWater(x, y) || isLava(x, y)) return false;
        return fertile_[index(x, y)] != 0;
    }

    void setFertile(int x, int y, bool fertile) noexcept {
        if (!inBounds(x, y)) return;
        const std::size_t idx = index(x, y);
        if (fertile && !isWater(x, y) && !isLava(x, y)) {
            fertile_[idx] = 1;
        } else {
            fertile_[idx] = 0;
        }
    }

    int lavaCount() const noexcept {
        int count = 0;
        for (std::uint8_t v : lava_) {
            if (v != 0) ++count;
        }
        return count;
    }

    int fertileCount() const noexcept {
        int count = 0;
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                if (isFertile(x, y)) ++count;
            }
        }
        return count;
    }

    void clear(int h = kMinHeight) noexcept {
        std::fill(heights_.begin(), heights_.end(), std::clamp(h, kMinHeight, kMaxHeight));
        std::fill(lava_.begin(), lava_.end(), 0);
        std::fill(fertile_.begin(), fertile_.end(), 0);
    }

    void seedDefaultIsland() noexcept {
        clear(kMinHeight);
        for (int y = 3; y < height_ - 3; ++y) {
            for (int x = 5; x < width_ - 5; ++x) {
                const bool inner = (x > 9 && x < width_ - 10 && y > 5 && y < height_ - 6);
                setHeight(x, y, inner ? 2 : 1);
            }
        }
    }

    /// Raises the tile at (x, y) by 1 (up to kMaxHeight) and propagates
    /// Populous-style terrace slope constraints (|delta| <= 1 across 4-neighbors).
    bool raiseAt(int x, int y) {
        if (!inBounds(x, y)) return false;
        const int cur = heightAt(x, y);
        if (cur >= kMaxHeight) return false;

        heights_[index(x, y)] = cur + 1;
        propagateSlopeUp(x, y);
        return true;
    }

    /// Lowers the tile at (x, y) by 1 (down to kMinHeight) and propagates
    /// Populous-style terrace slope constraints (|delta| <= 1 across 4-neighbors).
    /// Permanent lava peaks cannot be directly lowered.
    bool lowerAt(int x, int y) {
        if (!inBounds(x, y) || isLava(x, y)) return false;
        const int cur = heightAt(x, y);
        if (cur <= kMinHeight) return false;

        heights_[index(x, y)] = cur - 1;
        propagateSlopeDown(x, y);
        return true;
    }

    /// Runs coastal erosion passes. Land tiles with >= 3 in-bounds water
    /// 4-neighbors (isolated islets, 1-tile spits, exposed tips) erode by 1.
    /// Returns the total number of tile-level reductions applied.
    int erodeCoast(int iterations = 1) {
        int totalEroded = 0;
        for (int iter = 0; iter < iterations; ++iter) {
            std::vector<int> next = heights_;
            int erodedThisPass = 0;

            for (int y = 0; y < height_; ++y) {
                for (int x = 0; x < width_; ++x) {
                    const int h = heightAt(x, y);
                    if (h <= waterline_ || isLava(x, y)) continue;

                    int waterNeighbors = 0;
                    constexpr int dx[4] = {1, -1, 0, 0};
                    constexpr int dy[4] = {0, 0, 1, -1};
                    for (int dir = 0; dir < 4; ++dir) {
                        const int nx = x + dx[dir];
                        const int ny = y + dy[dir];
                        if (inBounds(nx, ny) && heightAt(nx, ny) <= waterline_) {
                            ++waterNeighbors;
                        }
                    }

                    if (waterNeighbors >= 3) {
                        next[index(x, y)] = h - 1;
                        ++erodedThisPass;
                    }
                }
            }

            heights_ = std::move(next);
            totalEroded += erodedThisPass;
            if (erodedThisPass == 0) break;
        }
        return totalEroded;
    }

    /// Returns true if the size x size square at top-left (x, y) is in bounds,
    /// above waterline, and completely flat (uniform height).
    bool isFlatSquare(int x, int y, int size) const noexcept {
        if (size <= 0 || !inBounds(x, y) || !inBounds(x + size - 1, y + size - 1)) {
            return false;
        }
        const int targetH = heightAt(x, y);
        if (targetH <= waterline_) return false;

        for (int dy = 0; dy < size; ++dy) {
            for (int dx = 0; dx < size; ++dx) {
                if (heightAt(x + dx, y + dy) != targetH) {
                    return false;
                }
            }
        }
        return true;
    }

    /// Returns the side length of the largest flatland square anchored at
    /// top-left (x, y), or 0 if (x, y) is water or out of bounds.
    int plateauSizeAt(int x, int y) const noexcept {
        if (!inBounds(x, y) || isWater(x, y)) return 0;
        int size = 1;
        while (isFlatSquare(x, y, size + 1)) {
            ++size;
        }
        return size;
    }

    /// Detects flatland plateaus (maximal top-left squares of size >= minSize)
    /// using O(W * H) dynamic programming.
    std::vector<Plateau> detectPlateaus(int minSize = 2) const {
        std::vector<Plateau> result;
        if (minSize < 1) minSize = 1;

        std::vector<int> dp(static_cast<std::size_t>(width_ * height_), 0);
        for (int y = height_ - 1; y >= 0; --y) {
            for (int x = width_ - 1; x >= 0; --x) {
                const int h = heightAt(x, y);
                if (h <= waterline_) continue;

                int best = 1;
                if (x + 1 < width_ && y + 1 < height_ &&
                    heightAt(x + 1, y) == h &&
                    heightAt(x, y + 1) == h &&
                    heightAt(x + 1, y + 1) == h) {
                    best = 1 + std::min({
                        dp[index(x + 1, y)],
                        dp[index(x, y + 1)],
                        dp[index(x + 1, y + 1)]
                    });
                }
                dp[index(x, y)] = best;

                if (best >= minSize) {
                    result.push_back(Plateau{x, y, best, h});
                }
            }
        }

        // Reverse so plateaus are ordered top-to-bottom, left-to-right.
        std::reverse(result.begin(), result.end());
        return result;
    }

private:
    std::size_t index(int x, int y) const noexcept {
        return static_cast<std::size_t>(y * width_ + x);
    }

    void propagateSlopeUp(int startX, int startY) {
        std::queue<std::pair<int, int>> q;
        q.emplace(startX, startY);

        constexpr int dx[4] = {1, -1, 0, 0};
        constexpr int dy[4] = {0, 0, 1, -1};

        while (!q.empty()) {
            const auto [cx, cy] = q.front();
            q.pop();
            const int ch = heightAt(cx, cy);

            for (int dir = 0; dir < 4; ++dir) {
                const int nx = cx + dx[dir];
                const int ny = cy + dy[dir];
                if (!inBounds(nx, ny)) continue;
                if (heightAt(nx, ny) < ch - 1) {
                    heights_[index(nx, ny)] = ch - 1;
                    q.emplace(nx, ny);
                }
            }
        }
    }

    void propagateSlopeDown(int startX, int startY) {
        std::queue<std::pair<int, int>> q;
        q.emplace(startX, startY);

        constexpr int dx[4] = {1, -1, 0, 0};
        constexpr int dy[4] = {0, 0, 1, -1};

        while (!q.empty()) {
            const auto [cx, cy] = q.front();
            q.pop();
            const int ch = heightAt(cx, cy);

            for (int dir = 0; dir < 4; ++dir) {
                const int nx = cx + dx[dir];
                const int ny = cy + dy[dir];
                if (!inBounds(nx, ny)) continue;
                if (heightAt(nx, ny) > ch + 1) {
                    heights_[index(nx, ny)] = ch + 1;
                    q.emplace(nx, ny);
                }
            }
        }
    }

    int width_;
    int height_;
    int waterline_;
    std::vector<int> heights_;
    std::vector<std::uint8_t> lava_;
    std::vector<std::uint8_t> fertile_;
};

} // namespace populous
