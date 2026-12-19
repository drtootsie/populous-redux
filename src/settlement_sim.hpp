#pragma once

#include "terrain_sim.hpp"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace populous {

enum class BuildingType : std::uint8_t {
    None = 0,
    Tent = 1,
    Hut = 2,
    Farm = 3,
    Castle = 4
};

struct Building {
    std::uint32_t id = 0;
    int x = 0;
    int y = 0;
    BuildingType type = BuildingType::Tent;
    int population = 1;
    float growthProgress = 0.0f;
};

struct Follower {
    std::uint32_t id = 0;
    int x = 0;
    int y = 0;
    float moveTimer = 0.0f;
    std::uint32_t rngState = 1;
};

struct SettlementStats {
    int tents = 0;
    int huts = 0;
    int farms = 0;
    int castles = 0;
    int housedPopulation = 0;
    int wanderingFollowers = 0;
    int totalPopulation = 0;
    float mana = 0.0f;
};

class SettlementSim {
public:
    static constexpr int kMinBuildingSpacing = 2; // Chebyshev distance between buildings
    static constexpr int kMaxWanderingFollowers = 64;
    static constexpr float kMaxMana = 1000.0f;

    static constexpr int capacityFor(BuildingType type) noexcept {
        switch (type) {
            case BuildingType::Tent: return 2;
            case BuildingType::Hut: return 5;
            case BuildingType::Farm: return 10;
            case BuildingType::Castle: return 20;
            case BuildingType::None: return 0;
        }
        return 0;
    }

    static constexpr int requiredPlateauFor(BuildingType type) noexcept {
        switch (type) {
            case BuildingType::Tent: return 1;
            case BuildingType::Hut: return 2;
            case BuildingType::Farm: return 2;
            case BuildingType::Castle: return 3;
            case BuildingType::None: return 0;
        }
        return 0;
    }

    static constexpr float manaRateFor(BuildingType type) noexcept {
        switch (type) {
            case BuildingType::Tent: return 0.5f;
            case BuildingType::Hut: return 1.0f;
            case BuildingType::Farm: return 1.5f;
            case BuildingType::Castle: return 2.5f;
            case BuildingType::None: return 0.0f;
        }
        return 0.0f;
    }

    static constexpr float growthRateFor(BuildingType type) noexcept {
        switch (type) {
            case BuildingType::Tent: return 0.22f;
            case BuildingType::Hut: return 0.28f;
            case BuildingType::Farm: return 0.36f;
            case BuildingType::Castle: return 0.45f;
            case BuildingType::None: return 0.0f;
        }
        return 0.0f;
    }

    void reset() {
        buildings_.clear();
        followers_.clear();
        mana_ = 0.0f;
        nextId_ = 1;
        rngSeed_ = 0x9E3779B9u;
    }

    /// Returns the largest flat square size s (1..3) that contains tile (x, y)
    /// above the waterline, or 0 if (x, y) is water or out of bounds.
    static int plateauSupportAt(const TerrainMap& terrain, int x, int y) noexcept {
        if (!terrain.inBounds(x, y) || terrain.isWater(x, y)) return 0;

        for (int size = 3; size >= 2; --size) {
            for (int ay = y - (size - 1); ay <= y; ++ay) {
                for (int ax = x - (size - 1); ax <= x; ++ax) {
                    if (terrain.isFlatSquare(ax, ay, size)) {
                        return size;
                    }
                }
            }
        }
        return 1;
    }

    bool canPlaceBuildingAt(const TerrainMap& terrain, int x, int y) const noexcept {
        if (!terrain.inBounds(x, y) || terrain.isWater(x, y)) return false;
        for (const auto& b : buildings_) {
            const int dx = std::abs(b.x - x);
            const int dy = std::abs(b.y - y);
            if (std::max(dx, dy) < kMinBuildingSpacing) {
                return false;
            }
        }
        return true;
    }

    bool spawnFollower(const TerrainMap& terrain, int x, int y) {
        if (!terrain.inBounds(x, y) || terrain.isWater(x, y)) return false;
        if (static_cast<int>(followers_.size()) >= kMaxWanderingFollowers) return false;

        Follower f;
        f.id = nextId_++;
        f.x = x;
        f.y = y;
        f.moveTimer = 0.0f;
        rngSeed_ = rngSeed_ * 1664525u + 1013904223u;
        f.rngState = rngSeed_ ^ (f.id * 2654435761u);
        if (f.rngState == 0) f.rngState = 1;
        followers_.push_back(f);
        return true;
    }

    /// Seeds initial wandering followers near the center of the island.
    void seedInitialFollowers(const TerrainMap& terrain, int count = 3) {
        const int cx = terrain.width() / 2;
        const int cy = terrain.height() / 2;
        int spawned = 0;
        for (int r = 0; r < std::max(terrain.width(), terrain.height()) && spawned < count; ++r) {
            for (int dy = -r; dy <= r && spawned < count; ++dy) {
                for (int dx = -r; dx <= r && spawned < count; ++dx) {
                    if (std::max(std::abs(dx), std::abs(dy)) != r) continue;
                    if (spawnFollower(terrain, cx + dx, cy + dy)) {
                        ++spawned;
                    }
                }
            }
        }
    }

    const Building* buildingAt(int x, int y) const noexcept {
        for (const auto& b : buildings_) {
            if (b.x == x && b.y == y) return &b;
        }
        return nullptr;
    }

    const std::vector<Building>& buildings() const noexcept { return buildings_; }
    const std::vector<Follower>& followers() const noexcept { return followers_; }
    float mana() const noexcept { return mana_; }

    SettlementStats stats() const noexcept {
        SettlementStats s;
        s.mana = mana_;
        s.wanderingFollowers = static_cast<int>(followers_.size());
        for (const auto& b : buildings_) {
            s.housedPopulation += b.population;
            switch (b.type) {
                case BuildingType::Tent: ++s.tents; break;
                case BuildingType::Hut: ++s.huts; break;
                case BuildingType::Farm: ++s.farms; break;
                case BuildingType::Castle: ++s.castles; break;
                case BuildingType::None: break;
            }
        }
        s.totalPopulation = s.housedPopulation + s.wanderingFollowers;
        return s;
    }

    void step(const TerrainMap& terrain, float dt) {
        if (dt <= 0.0f) return;

        reconcileTerrainChanges(terrain);
        updateFollowers(terrain, dt);
        updateBuildingsAndMana(terrain, dt);
    }

private:
    static std::uint32_t nextRand(std::uint32_t& state) noexcept {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }

    void reconcileTerrainChanges(const TerrainMap& terrain) {
        // Remove buildings submerged by water or higher waterline; downgrade if plateau shrinks.
        for (auto it = buildings_.begin(); it != buildings_.end();) {
            const int support = plateauSupportAt(terrain, it->x, it->y);
            if (support == 0) {
                it = buildings_.erase(it);
                continue;
            }
            while (static_cast<int>(it->type) > static_cast<int>(BuildingType::Tent) &&
                   support < requiredPlateauFor(it->type)) {
                it->type = static_cast<BuildingType>(static_cast<int>(it->type) - 1);
            }
            it->population = std::min(it->population, capacityFor(it->type));
            ++it;
        }

        // Remove wandering followers stranded on water tiles.
        followers_.erase(
            std::remove_if(followers_.begin(), followers_.end(),
                           [&terrain](const Follower& f) {
                               return !terrain.inBounds(f.x, f.y) || terrain.isWater(f.x, f.y);
                           }),
            followers_.end());
    }

    void updateFollowers(const TerrainMap& terrain, float dt) {
        constexpr float kMoveInterval = 0.28f;
        constexpr int kDx[4] = {1, -1, 0, 0};
        constexpr int kDy[4] = {0, 0, 1, -1};

        std::vector<Follower> remaining;
        remaining.reserve(followers_.size());

        for (auto& f : followers_) {
            // 1. If standing on an existing building with open capacity, settle inside.
            if (Building* existing = mutableBuildingAt(f.x, f.y)) {
                if (existing->population < capacityFor(existing->type)) {
                    ++existing->population;
                    continue;
                }
            }

            // 2. If standing on a valid open flat tile, construct a Tent.
            if (canPlaceBuildingAt(terrain, f.x, f.y)) {
                Building b;
                b.id = nextId_++;
                b.x = f.x;
                b.y = f.y;
                b.type = BuildingType::Tent;
                b.population = 1;
                b.growthProgress = 0.0f;
                buildings_.push_back(b);
                continue;
            }

            // 3. Otherwise wander to an adjacent land tile.
            f.moveTimer += dt;
            if (f.moveTimer >= kMoveInterval) {
                f.moveTimer -= kMoveInterval;
                int candidates[4];
                int count = 0;
                for (int dir = 0; dir < 4; ++dir) {
                    const int nx = f.x + kDx[dir];
                    const int ny = f.y + kDy[dir];
                    if (terrain.inBounds(nx, ny) && !terrain.isWater(nx, ny)) {
                        candidates[count++] = dir;
                    }
                }
                if (count > 0) {
                    const int pick = candidates[nextRand(f.rngState) % static_cast<std::uint32_t>(count)];
                    f.x += kDx[pick];
                    f.y += kDy[pick];
                }
            }

            remaining.push_back(f);
        }

        followers_ = std::move(remaining);
    }

    void updateBuildingsAndMana(const TerrainMap& terrain, float dt) {
        // Iterate by index because spawning followers does not mutate buildings_,
        // and we do not add buildings inside this loop.
        for (auto& b : buildings_) {
            // 1. Mana generation from praying followers.
            mana_ = std::min(kMaxMana, mana_ + static_cast<float>(b.population) * manaRateFor(b.type) * dt);

            // 2. Population growth.
            const float popFactor = 0.6f + 0.15f * static_cast<float>(b.population);
            b.growthProgress += growthRateFor(b.type) * popFactor * dt;

            while (b.growthProgress >= 1.0f) {
                b.growthProgress -= 1.0f;
                const int cap = capacityFor(b.type);
                if (b.population < cap) {
                    ++b.population;
                } else {
                    // Full dwelling sends out a new wandering follower to expand.
                    spawnFollower(terrain, b.x, b.y);
                }
            }

            // 3. Automatic dwelling upgrades when population & flat plateau support it.
            const int support = plateauSupportAt(terrain, b.x, b.y);
            if (b.type == BuildingType::Tent &&
                b.population >= capacityFor(BuildingType::Tent) &&
                support >= requiredPlateauFor(BuildingType::Hut)) {
                b.type = BuildingType::Hut;
            }
            if (b.type == BuildingType::Hut &&
                b.population >= capacityFor(BuildingType::Hut) &&
                support >= requiredPlateauFor(BuildingType::Farm)) {
                b.type = BuildingType::Farm;
            }
            if (b.type == BuildingType::Farm &&
                b.population >= capacityFor(BuildingType::Farm) &&
                support >= requiredPlateauFor(BuildingType::Castle)) {
                b.type = BuildingType::Castle;
            }
        }
    }

    Building* mutableBuildingAt(int x, int y) noexcept {
        for (auto& b : buildings_) {
            if (b.x == x && b.y == y) return &b;
        }
        return nullptr;
    }

    std::vector<Building> buildings_;
    std::vector<Follower> followers_;
    float mana_ = 0.0f;
    std::uint32_t nextId_ = 1;
    std::uint32_t rngSeed_ = 0x9E3779B9u;
};

} // namespace populous
