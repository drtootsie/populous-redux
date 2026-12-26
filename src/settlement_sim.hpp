#pragma once

#include "terrain_sim.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace populous {

enum class Faction : std::uint8_t {
    Player = 0,
    Enemy = 1,
    Wild = 2
};

enum class TribeMode : std::uint8_t {
    Settle = 0,
    Gather = 1,
    Fight = 2,
    GoToMagnet = 3
};

struct PapalMagnet {
    bool active = false;
    int x = 0;
    int y = 0;
};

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
    Faction faction = Faction::Player;
    int population = 1;
    int hp = 10;
    float growthProgress = 0.0f;
    bool hasArrowTower = false;
    bool hasCatapult = false;
    float arrowTowerTimer = 0.0f;
    float catapultTimer = 0.0f;
    float shieldTimer = 0.0f;
    int shieldHp = 0;
};

enum class FollowerRole : std::uint8_t {
    Villager = 0,
    Knight = 1
};

enum class MiracleCategory : std::uint8_t {
    EarthNature = 0,
    FireSky = 1,
    Blessing = 2
};

enum class MiracleType : std::uint8_t {
    Swamp = 0,
    Earthquake = 1,
    Flood = 2,
    Whirlwind = 3,
    Volcano = 4,
    LightningStorm = 5,
    MeteorStrike = 6,
    FireRain = 7,
    FertileLand = 8,
    ShieldAura = 9,
    ConvertWildmen = 10,
    SpeedMarch = 11
};

enum class ArmageddonOutcome : std::uint8_t {
    None = 0,
    PlayerVictory = 1,
    EnemyVictory = 2,
    Draw = 3
};

struct SwampTrap {
    int x = 0;
    int y = 0;
    float remainingDuration = 20.0f;
    int charges = 3;
};

struct Whirlwind {
    std::uint32_t id = 0;
    int x = 0;
    int y = 0;
    float remainingDuration = 6.0f;
    float moveTimer = 0.0f;
    float pulseTimer = 0.0f;
    std::uint32_t rngState = 1;
};

struct EarthquakeTremor {
    int x = 0;
    int y = 0;
    float remainingDuration = 0.9f;
};

struct FloodSurge {
    int newWaterline = 1;
    float remainingDuration = 1.0f;
};

struct VolcanoEruption {
    std::uint32_t id = 0;
    int x = 0;
    int y = 0;
    float remainingDuration = 3.0f;
    float pulseTimer = 0.0f;
};

struct LightningStorm {
    std::uint32_t id = 0;
    int x = 0;
    int y = 0;
    float remainingDuration = 4.0f;
    float strikeTimer = 0.0f;
    std::uint32_t rngState = 1;
};

struct LightningFlash {
    int x = 0;
    int y = 0;
    float remainingDuration = 0.25f;
};

struct MeteorImpact {
    int x = 0;
    int y = 0;
    float remainingDuration = 1.2f;
};

struct FireRainStorm {
    std::uint32_t id = 0;
    int x = 0;
    int y = 0;
    float remainingDuration = 5.0f;
    float pulseTimer = 0.0f;
    std::uint32_t rngState = 1;
};

struct FireDrop {
    int x = 0;
    int y = 0;
    float remainingDuration = 0.35f;
};

struct Follower {
    std::uint32_t id = 0;
    int x = 0;
    int y = 0;
    Faction faction = Faction::Player;
    FollowerRole role = FollowerRole::Villager;
    int hp = 3;
    int strength = 1;
    bool whistled = false;
    bool charging = false;
    float moveTimer = 0.0f;
    float actionTimer = 0.0f;
    float shieldTimer = 0.0f;
    int shieldHp = 0;
    float speedTimer = 0.0f;
    std::uint32_t rngState = 1;
};

struct SettlementStats {
    int tents = 0;
    int huts = 0;
    int farms = 0;
    int castles = 0;
    int arrowTowers = 0;
    int catapults = 0;
    int knights = 0;
    int housedPopulation = 0;
    int wanderingFollowers = 0;
    int totalPopulation = 0;
    int whistledFollowers = 0;
    int chargingFollowers = 0;
    int enemyBuildings = 0;
    int enemyFollowers = 0;
    int wildFollowers = 0;
    int shieldedFollowers = 0;
    int shieldedBuildings = 0;
    int speedBuffedFollowers = 0;
    float mana = 0.0f;
    float manaPerSecond = 0.0f;
    float cooldownMultiplier = 1.0f;
    int activeSwamps = 0;
    int activeWhirlwinds = 0;
    int activeVolcanoes = 0;
    int activeLightningStorms = 0;
    int activeFireRains = 0;
    bool armageddonActive = false;
    ArmageddonOutcome armageddonOutcome = ArmageddonOutcome::None;
};

class SettlementSim {
public:
    static constexpr int kMinBuildingSpacing = 2; // Chebyshev distance between buildings
    static constexpr int kMaxWanderingFollowers = 64;
    static constexpr float kMaxMana = 1000.0f;
    static constexpr float kArrowTowerManaCost = 40.0f;
    static constexpr float kCatapultManaCost = 75.0f;
    static constexpr float kKnightPromotionManaCost = 50.0f;
    static constexpr int kArrowTowerRange = 4;
    static constexpr int kCatapultRange = 9;
    static constexpr float kArrowTowerInterval = 0.6f;
    static constexpr float kCatapultInterval = 1.6f;
    static constexpr int kArrowTowerDamage = 2;
    static constexpr int kCatapultDamage = 6;
    static constexpr int kBastionHpBonus = 15;
    static constexpr int kKnightHp = 12;
    static constexpr int kKnightStrength = 4;

    static constexpr int kMiracleCount = 12;
    static constexpr float kSwampManaCost = 60.0f;
    static constexpr float kEarthquakeManaCost = 90.0f;
    static constexpr float kFloodManaCost = 120.0f;
    static constexpr float kWhirlwindManaCost = 100.0f;
    static constexpr float kVolcanoManaCost = 150.0f;
    static constexpr float kLightningStormManaCost = 110.0f;
    static constexpr float kMeteorStrikeManaCost = 140.0f;
    static constexpr float kFireRainManaCost = 130.0f;
    static constexpr float kFertileLandManaCost = 50.0f;
    static constexpr float kShieldAuraManaCost = 70.0f;
    static constexpr float kConvertWildmenManaCost = 65.0f;
    static constexpr float kSpeedMarchManaCost = 55.0f;

    static constexpr float kSwampBaseCooldown = 8.0f;
    static constexpr float kEarthquakeBaseCooldown = 12.0f;
    static constexpr float kFloodBaseCooldown = 18.0f;
    static constexpr float kWhirlwindBaseCooldown = 14.0f;
    static constexpr float kVolcanoBaseCooldown = 20.0f;
    static constexpr float kLightningStormBaseCooldown = 12.0f;
    static constexpr float kMeteorStrikeBaseCooldown = 16.0f;
    static constexpr float kFireRainBaseCooldown = 15.0f;
    static constexpr float kFertileLandBaseCooldown = 8.0f;
    static constexpr float kShieldAuraBaseCooldown = 10.0f;
    static constexpr float kConvertWildmenBaseCooldown = 10.0f;
    static constexpr float kSpeedMarchBaseCooldown = 9.0f;

    static constexpr float kCooldownPopScale = 0.05f;
    static constexpr float kMaxCooldownMultiplier = 4.0f;

    static constexpr float kSwampDuration = 20.0f;
    static constexpr int kSwampCharges = 3;
    static constexpr int kSwampRadius = 1;

    static constexpr int kEarthquakeRadius = 2;
    static constexpr int kEarthquakeBuildingDamage = 12;
    static constexpr int kEarthquakeFollowerDamage = 1;
    static constexpr float kEarthquakeTremorDuration = 0.9f;
    static constexpr float kFloodSurgeDuration = 1.0f;

    static constexpr float kWhirlwindDuration = 6.0f;
    static constexpr float kWhirlwindMoveInterval = 0.30f;
    static constexpr float kWhirlwindPulseInterval = 0.40f;
    static constexpr int kWhirlwindBuildingDamage = 4;
    static constexpr int kWhirlwindFollowerDamage = 2;

    static constexpr int kVolcanoRadius = 2;
    static constexpr int kVolcanoBuildingDamage = 18;
    static constexpr int kVolcanoFollowerDamage = 4;
    static constexpr float kVolcanoEruptionDuration = 3.0f;
    static constexpr float kVolcanoPulseInterval = 0.75f;
    static constexpr int kVolcanoPulseBuildingDamage = 3;
    static constexpr int kVolcanoPulseFollowerDamage = 2;

    static constexpr float kLightningStormDuration = 4.0f;
    static constexpr float kLightningStormInterval = 0.45f;
    static constexpr int kLightningStormRadius = 3;
    static constexpr int kLightningBuildingDamage = 8;
    static constexpr int kLightningFollowerDamage = 5;

    static constexpr int kMeteorRadius = 2;
    static constexpr int kMeteorBuildingDamage = 24;
    static constexpr int kMeteorFollowerDamage = 6;
    static constexpr float kMeteorEffectDuration = 1.2f;

    static constexpr float kFireRainDuration = 5.0f;
    static constexpr float kFireRainPulseInterval = 0.50f;
    static constexpr int kFireRainRadius = 3;
    static constexpr int kFireRainDropsPerPulse = 3;
    static constexpr int kFireRainSplashRadius = 1;
    static constexpr int kFireRainBuildingDamage = 5;
    static constexpr int kFireRainFollowerDamage = 3;

    static constexpr int kFertileRadius = 2;
    static constexpr float kFertileGrowthMultiplier = 2.0f;
    static constexpr float kFertileManaMultiplier = 1.5f;

    static constexpr int kShieldAuraRadius = 3;
    static constexpr float kShieldAuraDuration = 12.0f;
    static constexpr int kFollowerShieldHp = 6;
    static constexpr int kBuildingShieldHp = 20;

    static constexpr int kConvertWildmenRadius = 4;
    static constexpr int kConvertEnemyVillagerRadius = 2;

    static constexpr int kSpeedMarchRadius = 6;
    static constexpr float kSpeedMarchDuration = 12.0f;
    static constexpr float kSpeedMarchMultiplier = 2.0f;

    static constexpr float kArmageddonManaCost = 200.0f;
    static constexpr int kMaxArmageddonFollowers = 128;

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

    static constexpr int maxHpFor(BuildingType type) noexcept {
        switch (type) {
            case BuildingType::Tent: return 10;
            case BuildingType::Hut: return 20;
            case BuildingType::Farm: return 30;
            case BuildingType::Castle: return 50;
            case BuildingType::None: return 0;
        }
        return 0;
    }

    static constexpr int maxHpFor(const Building& b) noexcept {
        return maxHpFor(b.type)
             + (b.hasArrowTower ? kBastionHpBonus : 0)
             + (b.hasCatapult ? kBastionHpBonus : 0);
    }

    static constexpr const char* tribeModeName(TribeMode mode) noexcept {
        switch (mode) {
            case TribeMode::Settle: return "Settle";
            case TribeMode::Gather: return "Gather";
            case TribeMode::Fight: return "Fight";
            case TribeMode::GoToMagnet: return "GoToMagnet";
        }
        return "Settle";
    }

    static constexpr float miracleManaCost(MiracleType miracle) noexcept {
        switch (miracle) {
            case MiracleType::Swamp: return kSwampManaCost;
            case MiracleType::Earthquake: return kEarthquakeManaCost;
            case MiracleType::Flood: return kFloodManaCost;
            case MiracleType::Whirlwind: return kWhirlwindManaCost;
            case MiracleType::Volcano: return kVolcanoManaCost;
            case MiracleType::LightningStorm: return kLightningStormManaCost;
            case MiracleType::MeteorStrike: return kMeteorStrikeManaCost;
            case MiracleType::FireRain: return kFireRainManaCost;
            case MiracleType::FertileLand: return kFertileLandManaCost;
            case MiracleType::ShieldAura: return kShieldAuraManaCost;
            case MiracleType::ConvertWildmen: return kConvertWildmenManaCost;
            case MiracleType::SpeedMarch: return kSpeedMarchManaCost;
        }
        return 0.0f;
    }

    static constexpr float miracleBaseCooldown(MiracleType miracle) noexcept {
        switch (miracle) {
            case MiracleType::Swamp: return kSwampBaseCooldown;
            case MiracleType::Earthquake: return kEarthquakeBaseCooldown;
            case MiracleType::Flood: return kFloodBaseCooldown;
            case MiracleType::Whirlwind: return kWhirlwindBaseCooldown;
            case MiracleType::Volcano: return kVolcanoBaseCooldown;
            case MiracleType::LightningStorm: return kLightningStormBaseCooldown;
            case MiracleType::MeteorStrike: return kMeteorStrikeBaseCooldown;
            case MiracleType::FireRain: return kFireRainBaseCooldown;
            case MiracleType::FertileLand: return kFertileLandBaseCooldown;
            case MiracleType::ShieldAura: return kShieldAuraBaseCooldown;
            case MiracleType::ConvertWildmen: return kConvertWildmenBaseCooldown;
            case MiracleType::SpeedMarch: return kSpeedMarchBaseCooldown;
        }
        return 0.0f;
    }

    static constexpr const char* miracleName(MiracleType miracle) noexcept {
        switch (miracle) {
            case MiracleType::Swamp: return "Swamp";
            case MiracleType::Earthquake: return "Earthquake";
            case MiracleType::Flood: return "Flood";
            case MiracleType::Whirlwind: return "Whirlwind";
            case MiracleType::Volcano: return "Volcano";
            case MiracleType::LightningStorm: return "LightningStorm";
            case MiracleType::MeteorStrike: return "MeteorStrike";
            case MiracleType::FireRain: return "FireRain";
            case MiracleType::FertileLand: return "FertileLand";
            case MiracleType::ShieldAura: return "ShieldAura";
            case MiracleType::ConvertWildmen: return "ConvertWildmen";
            case MiracleType::SpeedMarch: return "SpeedMarch";
        }
        return "Swamp";
    }

    static constexpr MiracleCategory miracleCategory(MiracleType miracle) noexcept {
        switch (miracle) {
            case MiracleType::Swamp:
            case MiracleType::Earthquake:
            case MiracleType::Flood:
            case MiracleType::Whirlwind:
                return MiracleCategory::EarthNature;
            case MiracleType::Volcano:
            case MiracleType::LightningStorm:
            case MiracleType::MeteorStrike:
            case MiracleType::FireRain:
                return MiracleCategory::FireSky;
            case MiracleType::FertileLand:
            case MiracleType::ShieldAura:
            case MiracleType::ConvertWildmen:
            case MiracleType::SpeedMarch:
                return MiracleCategory::Blessing;
        }
        return MiracleCategory::EarthNature;
    }

    static constexpr const char* armageddonOutcomeName(ArmageddonOutcome outcome) noexcept {
        switch (outcome) {
            case ArmageddonOutcome::None: return "None";
            case ArmageddonOutcome::PlayerVictory: return "PlayerVictory";
            case ArmageddonOutcome::EnemyVictory: return "EnemyVictory";
            case ArmageddonOutcome::Draw: return "Draw";
        }
        return "None";
    }

    void reset() {
        buildings_.clear();
        followers_.clear();
        swamps_.clear();
        whirlwinds_.clear();
        earthquakeTremors_.clear();
        floodSurges_.clear();
        volcanoes_.clear();
        lightningStorms_.clear();
        lightningFlashes_.clear();
        meteorImpacts_.clear();
        fireRains_.clear();
        fireDrops_.clear();
        magnet_ = PapalMagnet{};
        tribeMode_ = TribeMode::Settle;
        selectedMiracle_ = MiracleType::Swamp;
        miracleCooldowns_.fill(0.0f);
        mana_ = 0.0f;
        armageddonActive_ = false;
        armageddonOutcome_ = ArmageddonOutcome::None;
        armageddonCenterX_ = 0;
        armageddonCenterY_ = 0;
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
        if (!terrain.inBounds(x, y) || terrain.isWater(x, y) || terrain.isLava(x, y)) return false;
        if (swampAt(x, y) != nullptr) return false;
        for (const auto& b : buildings_) {
            const int dx = std::abs(b.x - x);
            const int dy = std::abs(b.y - y);
            if (std::max(dx, dy) < kMinBuildingSpacing) {
                return false;
            }
        }
        return true;
    }

    bool spawnFollower(const TerrainMap& terrain, int x, int y, Faction faction = Faction::Player) {
        return spawnFollowerWithCap(terrain, x, y, faction, kMaxWanderingFollowers);
    }

    bool placeBuilding(const TerrainMap& terrain, int x, int y, BuildingType type,
                       Faction faction = Faction::Player, int population = -1) {
        if (type == BuildingType::None) return false;
        if (!canPlaceBuildingAt(terrain, x, y)) return false;
        if (plateauSupportAt(terrain, x, y) < requiredPlateauFor(type)) return false;

        Building b;
        b.id = nextId_++;
        b.x = x;
        b.y = y;
        b.type = type;
        b.faction = faction;
        const int cap = capacityFor(type);
        b.population = (population < 0) ? std::max(1, cap / 2) : std::clamp(population, 1, cap);
        b.hp = maxHpFor(type);
        b.growthProgress = 0.0f;
        buildings_.push_back(b);
        return true;
    }

    /// Places or moves the Papal Magnet on a valid land tile.
    bool placeMagnet(const TerrainMap& terrain, int x, int y) noexcept {
        if (!terrain.inBounds(x, y) || terrain.isWater(x, y) || terrain.isLava(x, y)) return false;
        magnet_.active = true;
        magnet_.x = x;
        magnet_.y = y;
        return true;
    }

    void clearMagnet() noexcept {
        magnet_.active = false;
    }

    const PapalMagnet& magnet() const noexcept { return magnet_; }

    void setTribeMode(TribeMode mode) noexcept {
        tribeMode_ = mode;
    }

    TribeMode cycleTribeMode() noexcept {
        const int next = (static_cast<int>(tribeMode_) + 1) % 4;
        tribeMode_ = static_cast<TribeMode>(next);
        return tribeMode_;
    }

    TribeMode tribeMode() const noexcept { return tribeMode_; }

    void grantMana(float amount) noexcept {
        mana_ = std::clamp(mana_ + amount, 0.0f, kMaxMana);
    }

    void setSelectedMiracle(MiracleType miracle) noexcept {
        selectedMiracle_ = miracle;
    }

    MiracleType cycleMiracle() noexcept {
        const int next = (static_cast<int>(selectedMiracle_) + 1) % kMiracleCount;
        selectedMiracle_ = static_cast<MiracleType>(next);
        return selectedMiracle_;
    }

    MiracleType cycleMiracleBackward() noexcept {
        const int prev = (static_cast<int>(selectedMiracle_) + kMiracleCount - 1) % kMiracleCount;
        selectedMiracle_ = static_cast<MiracleType>(prev);
        return selectedMiracle_;
    }

    MiracleType selectedMiracle() const noexcept { return selectedMiracle_; }

    const std::array<float, kMiracleCount>& miracleCooldowns() const noexcept {
        return miracleCooldowns_;
    }

    std::uint32_t nextId() const noexcept { return nextId_; }
    std::uint32_t rngSeed() const noexcept { return rngSeed_; }

    void restoreSnapshotState(
        std::vector<Building> buildings,
        std::vector<Follower> followers,
        PapalMagnet magnet,
        TribeMode tribeMode,
        MiracleType selectedMiracle,
        const std::array<float, kMiracleCount>& cooldowns,
        float mana,
        std::uint32_t nextId,
        std::uint32_t rngSeed) {
        reset();
        buildings_ = std::move(buildings);
        followers_ = std::move(followers);
        magnet_ = magnet;
        tribeMode_ = tribeMode;
        selectedMiracle_ = selectedMiracle;
        miracleCooldowns_ = cooldowns;
        mana_ = std::clamp(mana, 0.0f, kMaxMana);
        nextId_ = std::max<std::uint32_t>(1u, nextId);
        rngSeed_ = (rngSeed == 0u) ? 0x9E3779B9u : rngSeed;
    }

    float miracleCooldown(MiracleType miracle) const noexcept {
        return miracleCooldowns_[static_cast<std::size_t>(miracle)];
    }

    bool isMiracleReady(MiracleType miracle) const noexcept {
        return mana_ >= miracleManaCost(miracle) && miracleCooldown(miracle) <= 0.0f;
    }

    int totalPlayerPopulation() const noexcept {
        int total = 0;
        for (const auto& b : buildings_) {
            if (b.faction == Faction::Player && b.hp > 0) {
                total += b.population;
            }
        }
        for (const auto& f : followers_) {
            if (f.faction == Faction::Player && f.hp > 0) {
                ++total;
            }
        }
        return total;
    }

    float manaPerSecond() const noexcept {
        float rate = 0.0f;
        for (const auto& b : buildings_) {
            if (b.faction == Faction::Player && b.hp > 0) {
                rate += static_cast<float>(b.population) * manaRateFor(b.type);
            }
        }
        return rate;
    }

    float manaPerSecond(const TerrainMap& terrain) const noexcept {
        float rate = 0.0f;
        for (const auto& b : buildings_) {
            if (b.faction == Faction::Player && b.hp > 0) {
                const float mult = terrain.isFertile(b.x, b.y) ? kFertileManaMultiplier : 1.0f;
                rate += static_cast<float>(b.population) * manaRateFor(b.type) * mult;
            }
        }
        return rate;
    }

    float cooldownMultiplier() const noexcept {
        const int pop = totalPlayerPopulation();
        return std::min(kMaxCooldownMultiplier,
                        1.0f + kCooldownPopScale * static_cast<float>(pop));
    }

    const SwampTrap* swampAt(int x, int y) const noexcept {
        for (const auto& s : swamps_) {
            if (s.x == x && s.y == y && s.charges > 0 && s.remainingDuration > 0.0f) {
                return &s;
            }
        }
        return nullptr;
    }

    bool isArmageddonActive() const noexcept { return armageddonActive_; }
    ArmageddonOutcome armageddonOutcome() const noexcept { return armageddonOutcome_; }
    int armageddonCenterX() const noexcept { return armageddonCenterX_; }
    int armageddonCenterY() const noexcept { return armageddonCenterY_; }

    /// Triggers Armageddon End-Game: both tribes abandon all huts/castles and
    /// charge to the island center for a final winner-take-all battle.
    bool triggerArmageddon(const TerrainMap& terrain, bool requireMana = true) {
        if (armageddonActive_ || armageddonOutcome_ != ArmageddonOutcome::None) return false;
        if (requireMana && mana_ < kArmageddonManaCost) return false;

        const int targetX = terrain.width() / 2;
        const int targetY = terrain.height() / 2;
        int centerX = -1;
        int centerY = -1;
        const int maxR = std::max(terrain.width(), terrain.height());
        for (int r = 0; r <= maxR && centerX < 0; ++r) {
            for (int dy = -r; dy <= r && centerX < 0; ++dy) {
                for (int dx = -r; dx <= r && centerX < 0; ++dx) {
                    if (std::max(std::abs(dx), std::abs(dy)) != r) continue;
                    const int tx = targetX + dx;
                    const int ty = targetY + dy;
                    if (terrain.inBounds(tx, ty) && !terrain.isWater(tx, ty) && !terrain.isLava(tx, ty)) {
                        centerX = tx;
                        centerY = ty;
                    }
                }
            }
        }
        if (centerX < 0) return false;

        if (requireMana) {
            mana_ -= kArmageddonManaCost;
        }
        armageddonActive_ = true;
        armageddonCenterX_ = centerX;
        armageddonCenterY_ = centerY;
        magnet_.active = false;

        std::vector<int> remainingPop(buildings_.size(), 0);
        bool anyRemaining = false;
        for (std::size_t idx = 0; idx < buildings_.size(); ++idx) {
            if (buildings_[idx].hp <= 0 || buildings_[idx].population <= 0) continue;
            remainingPop[idx] = buildings_[idx].population;
            anyRemaining = true;
        }
        while (anyRemaining && static_cast<int>(followers_.size()) < kMaxArmageddonFollowers) {
            anyRemaining = false;
            for (std::size_t idx = 0; idx < buildings_.size(); ++idx) {
                if (remainingPop[idx] <= 0) continue;
                if (static_cast<int>(followers_.size()) >= kMaxArmageddonFollowers) break;
                const auto& b = buildings_[idx];
                spawnFollowerWithCap(terrain, b.x, b.y, b.faction, kMaxArmageddonFollowers);
                --remainingPop[idx];
                if (remainingPop[idx] > 0) anyRemaining = true;
            }
        }
        buildings_.clear();

        for (auto& f : followers_) {
            f.whistled = false;
            f.charging = false;
        }
        return true;
    }

    const std::vector<SwampTrap>& swamps() const noexcept { return swamps_; }
    const std::vector<Whirlwind>& whirlwinds() const noexcept { return whirlwinds_; }
    const std::vector<EarthquakeTremor>& earthquakeTremors() const noexcept { return earthquakeTremors_; }
    const std::vector<FloodSurge>& floodSurges() const noexcept { return floodSurges_; }
    const std::vector<VolcanoEruption>& volcanoes() const noexcept { return volcanoes_; }
    const std::vector<LightningStorm>& lightningStorms() const noexcept { return lightningStorms_; }
    const std::vector<LightningFlash>& lightningFlashes() const noexcept { return lightningFlashes_; }
    const std::vector<MeteorImpact>& meteorImpacts() const noexcept { return meteorImpacts_; }
    const std::vector<FireRainStorm>& fireRains() const noexcept { return fireRains_; }
    const std::vector<FireDrop>& fireDrops() const noexcept { return fireDrops_; }

    /// Casts a Disaster or Blessing miracle at (x, y), deducting Mana and starting
    /// its population-scaled cooldown.
    bool castMiracle(MiracleType miracle, TerrainMap& terrain, int x, int y) {
        if (!isMiracleReady(miracle)) return false;

        switch (miracle) {
            case MiracleType::Swamp: {
                if (!terrain.inBounds(x, y) || terrain.isWater(x, y) || terrain.isLava(x, y)) return false;
                for (int dy = -kSwampRadius; dy <= kSwampRadius; ++dy) {
                    for (int dx = -kSwampRadius; dx <= kSwampRadius; ++dx) {
                        const int tx = x + dx;
                        const int ty = y + dy;
                        if (!terrain.inBounds(tx, ty) || terrain.isWater(tx, ty) || terrain.isLava(tx, ty)) continue;
                        if (SwampTrap* existing = mutableSwampAt(tx, ty)) {
                            existing->remainingDuration = kSwampDuration;
                            existing->charges = kSwampCharges;
                        } else {
                            swamps_.push_back(SwampTrap{tx, ty, kSwampDuration, kSwampCharges});
                        }
                    }
                }
                break;
            }
            case MiracleType::Earthquake: {
                if (!terrain.inBounds(x, y)) return false;
                if (terrain.heightAt(x, y) > TerrainMap::kMinHeight) {
                    terrain.lowerAt(x, y);
                } else {
                    terrain.raiseAt(x, y);
                }
                if (terrain.inBounds(x + 1, y)) {
                    if (terrain.heightAt(x + 1, y) < TerrainMap::kMaxHeight) {
                        terrain.raiseAt(x + 1, y);
                    } else {
                        terrain.lowerAt(x + 1, y);
                    }
                }
                if (terrain.inBounds(x - 1, y)) {
                    if (terrain.heightAt(x - 1, y) < TerrainMap::kMaxHeight) {
                        terrain.raiseAt(x - 1, y);
                    } else {
                        terrain.lowerAt(x - 1, y);
                    }
                }
                if (terrain.inBounds(x, y + 1)) {
                    if (terrain.heightAt(x, y + 1) > TerrainMap::kMinHeight) {
                        terrain.lowerAt(x, y + 1);
                    } else {
                        terrain.raiseAt(x, y + 1);
                    }
                }
                if (terrain.inBounds(x, y - 1)) {
                    if (terrain.heightAt(x, y - 1) > TerrainMap::kMinHeight) {
                        terrain.lowerAt(x, y - 1);
                    } else {
                        terrain.raiseAt(x, y - 1);
                    }
                }
                for (int dy = -kEarthquakeRadius; dy <= kEarthquakeRadius; ++dy) {
                    for (int dx = -kEarthquakeRadius; dx <= kEarthquakeRadius; ++dx) {
                        if (std::max(std::abs(dx), std::abs(dy)) != kEarthquakeRadius) continue;
                        const int tx = x + dx;
                        const int ty = y + dy;
                        if (!terrain.inBounds(tx, ty)) continue;
                        const std::uint32_t roll = nextRand(rngSeed_) % 3u;
                        if (roll == 0u) {
                            terrain.raiseAt(tx, ty);
                        } else if (roll == 1u) {
                            terrain.lowerAt(tx, ty);
                        }
                    }
                }
                damageArea(x, y, kEarthquakeRadius, kEarthquakeBuildingDamage, kEarthquakeFollowerDamage);
                reconcileTerrainChanges(terrain);
                pruneDestroyedEntities();
                earthquakeTremors_.push_back(EarthquakeTremor{x, y, kEarthquakeTremorDuration});
                break;
            }
            case MiracleType::Flood: {
                if (terrain.waterline() >= TerrainMap::kMaxHeight - 1) return false;
                terrain.setWaterline(terrain.waterline() + 1);
                reconcileTerrainChanges(terrain);
                floodSurges_.push_back(FloodSurge{terrain.waterline(), kFloodSurgeDuration});
                break;
            }
            case MiracleType::Whirlwind: {
                if (!terrain.inBounds(x, y)) return false;
                Whirlwind w;
                w.id = nextId_++;
                w.x = x;
                w.y = y;
                w.remainingDuration = kWhirlwindDuration;
                w.moveTimer = 0.0f;
                w.pulseTimer = kWhirlwindPulseInterval; // Pulse immediately on first step
                w.rngState = deriveSeed(w.id);
                whirlwinds_.push_back(w);
                break;
            }
            case MiracleType::Volcano: {
                if (!terrain.inBounds(x, y)) return false;
                while (terrain.heightAt(x, y) < TerrainMap::kMaxHeight) {
                    if (!terrain.raiseAt(x, y)) break;
                }
                terrain.setLava(x, y, true);
                clearSwampAt(x, y);
                damageArea(x, y, kVolcanoRadius, kVolcanoBuildingDamage, kVolcanoFollowerDamage);
                VolcanoEruption v;
                v.id = nextId_++;
                v.x = x;
                v.y = y;
                v.remainingDuration = kVolcanoEruptionDuration;
                v.pulseTimer = 0.0f;
                volcanoes_.push_back(v);
                reconcileTerrainChanges(terrain);
                pruneDestroyedEntities();
                break;
            }
            case MiracleType::LightningStorm: {
                if (!terrain.inBounds(x, y)) return false;
                LightningStorm storm;
                storm.id = nextId_++;
                storm.x = x;
                storm.y = y;
                storm.remainingDuration = kLightningStormDuration;
                storm.strikeTimer = 0.0f;
                storm.rngState = deriveSeed(storm.id);
                triggerLightningBolt(terrain, storm);
                lightningStorms_.push_back(storm);
                pruneDestroyedEntities();
                break;
            }
            case MiracleType::MeteorStrike: {
                if (!terrain.inBounds(x, y)) return false;
                if (terrain.heightAt(x, y) > TerrainMap::kMinHeight) {
                    terrain.lowerAt(x, y);
                }
                for (int dy = -1; dy <= 1; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        const int tx = x + dx;
                        const int ty = y + dy;
                        if (!terrain.inBounds(tx, ty)) continue;
                        terrain.setFertile(tx, ty, false);
                        clearSwampAt(tx, ty);
                    }
                }
                damageArea(x, y, kMeteorRadius, kMeteorBuildingDamage, kMeteorFollowerDamage);
                meteorImpacts_.push_back(MeteorImpact{x, y, kMeteorEffectDuration});
                reconcileTerrainChanges(terrain);
                pruneDestroyedEntities();
                break;
            }
            case MiracleType::FireRain: {
                if (!terrain.inBounds(x, y)) return false;
                FireRainStorm rain;
                rain.id = nextId_++;
                rain.x = x;
                rain.y = y;
                rain.remainingDuration = kFireRainDuration;
                rain.pulseTimer = 0.0f;
                rain.rngState = deriveSeed(rain.id);
                triggerFireRainPulse(terrain, rain);
                fireRains_.push_back(rain);
                pruneDestroyedEntities();
                break;
            }
            case MiracleType::FertileLand: {
                if (!terrain.inBounds(x, y) || terrain.isWater(x, y) || terrain.isLava(x, y)) return false;
                for (int dy = -kFertileRadius; dy <= kFertileRadius; ++dy) {
                    for (int dx = -kFertileRadius; dx <= kFertileRadius; ++dx) {
                        const int tx = x + dx;
                        const int ty = y + dy;
                        if (!terrain.inBounds(tx, ty) || terrain.isWater(tx, ty) || terrain.isLava(tx, ty)) continue;
                        terrain.setFertile(tx, ty, true);
                        clearSwampAt(tx, ty);
                    }
                }
                break;
            }
            case MiracleType::ShieldAura: {
                if (!terrain.inBounds(x, y)) return false;
                for (auto& f : followers_) {
                    if (f.faction != Faction::Player || f.hp <= 0) continue;
                    if (std::max(std::abs(f.x - x), std::abs(f.y - y)) <= kShieldAuraRadius) {
                        f.shieldTimer = kShieldAuraDuration;
                        f.shieldHp = std::max(f.shieldHp, kFollowerShieldHp);
                    }
                }
                for (auto& b : buildings_) {
                    if (b.faction != Faction::Player || b.hp <= 0) continue;
                    if (std::max(std::abs(b.x - x), std::abs(b.y - y)) <= kShieldAuraRadius) {
                        b.shieldTimer = kShieldAuraDuration;
                        b.shieldHp = std::max(b.shieldHp, kBuildingShieldHp);
                    }
                }
                break;
            }
            case MiracleType::ConvertWildmen: {
                if (!terrain.inBounds(x, y)) return false;
                for (auto& f : followers_) {
                    if (f.hp <= 0) continue;
                    const int dist = std::max(std::abs(f.x - x), std::abs(f.y - y));
                    if (f.faction == Faction::Wild && dist <= kConvertWildmenRadius) {
                        f.faction = Faction::Player;
                        f.whistled = false;
                        f.charging = false;
                    } else if (f.faction == Faction::Enemy &&
                               f.role == FollowerRole::Villager &&
                               dist <= kConvertEnemyVillagerRadius) {
                        f.faction = Faction::Player;
                        f.whistled = false;
                        f.charging = false;
                    }
                }
                break;
            }
            case MiracleType::SpeedMarch: {
                if (!terrain.inBounds(x, y)) return false;
                for (auto& f : followers_) {
                    if (f.faction != Faction::Player || f.hp <= 0) continue;
                    if (std::max(std::abs(f.x - x), std::abs(f.y - y)) <= kSpeedMarchRadius) {
                        f.speedTimer = kSpeedMarchDuration;
                    }
                }
                break;
            }
        }

        mana_ -= miracleManaCost(miracle);
        miracleCooldowns_[static_cast<std::size_t>(miracle)] = miracleBaseCooldown(miracle);
        return true;
    }

    bool castSelectedMiracle(TerrainMap& terrain, int x, int y) {
        return castMiracle(selectedMiracle_, terrain, x, y);
    }

    /// Siege Bastion Upgrade (AoE: Castle Siege): equips a stone Castle with a defensive arrow tower.
    bool upgradeCastleArrowTower(int x, int y, Faction faction = Faction::Player) noexcept {
        Building* b = mutableBuildingAt(x, y);
        if (!b || b->faction != faction || b->type != BuildingType::Castle || b->hasArrowTower) {
            return false;
        }
        if (faction == Faction::Player) {
            if (mana_ < kArrowTowerManaCost) return false;
            mana_ -= kArrowTowerManaCost;
        }
        b->hasArrowTower = true;
        b->arrowTowerTimer = kArrowTowerInterval;
        b->hp = std::min(maxHpFor(*b), b->hp + kBastionHpBonus);
        return true;
    }

    /// Siege Bastion Upgrade (AoE: Castle Siege): equips a stone Castle with a long-range catapult.
    bool upgradeCastleCatapult(int x, int y, Faction faction = Faction::Player) noexcept {
        Building* b = mutableBuildingAt(x, y);
        if (!b || b->faction != faction || b->type != BuildingType::Castle || b->hasCatapult) {
            return false;
        }
        if (faction == Faction::Player) {
            if (mana_ < kCatapultManaCost) return false;
            mana_ -= kCatapultManaCost;
        }
        b->hasCatapult = true;
        b->catapultTimer = kCatapultInterval;
        b->hp = std::min(maxHpFor(*b), b->hp + kBastionHpBonus);
        return true;
    }

    /// Knight & Leader Promotion: converts the strongest available player follower
    /// into an autonomous Paladin/Knight who marches out to burn rival settlements.
    /// Returns the promoted follower's id, or 0 if insufficient mana or no follower is available.
    std::uint32_t promoteStrongestFollowerToKnight(int cx = 0, int cy = 0) {
        if (mana_ < kKnightPromotionManaCost) return 0;

        Follower* best = nullptr;
        int bestDist = 1'000'000;
        for (auto& f : followers_) {
            if (f.faction != Faction::Player || f.hp <= 0 || f.role == FollowerRole::Knight) {
                continue;
            }
            const int dist = std::max(std::abs(f.x - cx), std::abs(f.y - cy));
            if (!best ||
                f.hp > best->hp ||
                (f.hp == best->hp && f.strength > best->strength) ||
                (f.hp == best->hp && f.strength == best->strength && dist < bestDist) ||
                (f.hp == best->hp && f.strength == best->strength && dist == bestDist && f.id < best->id)) {
                best = &f;
                bestDist = dist;
            }
        }

        if (best) {
            mana_ -= kKnightPromotionManaCost;
            best->role = FollowerRole::Knight;
            best->hp = std::max(best->hp + 9, kKnightHp);
            best->strength = kKnightStrength;
            best->whistled = false;
            best->charging = false;
            return best->id;
        }

        // If no wandering villager is available, rally one from the strongest multi-occupant building.
        if (static_cast<int>(followers_.size()) >= kMaxWanderingFollowers) return 0;
        Building* bestBuilding = nullptr;
        int bestBuildingDist = 1'000'000;
        for (auto& b : buildings_) {
            if (b.faction != Faction::Player || b.hp <= 0 || b.population <= 1) continue;
            const int dist = std::max(std::abs(b.x - cx), std::abs(b.y - cy));
            if (!bestBuilding ||
                b.population > bestBuilding->population ||
                (b.population == bestBuilding->population && dist < bestBuildingDist)) {
                bestBuilding = &b;
                bestBuildingDist = dist;
            }
        }
        if (!bestBuilding) return 0;

        mana_ -= kKnightPromotionManaCost;
        --bestBuilding->population;
        Follower knight;
        knight.id = nextId_++;
        knight.x = bestBuilding->x;
        knight.y = bestBuilding->y;
        knight.faction = Faction::Player;
        knight.role = FollowerRole::Knight;
        knight.hp = kKnightHp;
        knight.strength = kKnightStrength;
        rngSeed_ = rngSeed_ * 1664525u + 1013904223u;
        knight.rngState = rngSeed_ ^ (knight.id * 2654435761u);
        if (knight.rngState == 0) knight.rngState = 1;
        followers_.push_back(knight);
        return knight.id;
    }

    /// Dandori Squad Whistle (X): marks nearby player followers as whistled
    /// and rallies 1 follower from nearby multi-occupant friendly buildings.
    int whistleFollowers(int cx, int cy, int radius = 4) {
        int count = 0;
        for (auto& f : followers_) {
            if (f.faction != Faction::Player) continue;
            const int dist = std::max(std::abs(f.x - cx), std::abs(f.y - cy));
            if (dist <= radius) {
                f.whistled = true;
                f.charging = false;
                ++count;
            }
        }

        for (auto& b : buildings_) {
            if (b.faction != Faction::Player || b.population <= 1) continue;
            if (static_cast<int>(followers_.size()) >= kMaxWanderingFollowers) break;
            const int dist = std::max(std::abs(b.x - cx), std::abs(b.y - cy));
            if (dist <= radius) {
                --b.population;
                Follower f;
                f.id = nextId_++;
                f.x = b.x;
                f.y = b.y;
                f.faction = Faction::Player;
                f.hp = 3;
                f.whistled = true;
                f.charging = false;
                f.moveTimer = 0.0f;
                f.actionTimer = 0.0f;
                rngSeed_ = rngSeed_ * 1664525u + 1013904223u;
                f.rngState = rngSeed_ ^ (f.id * 2654435761u);
                if (f.rngState == 0) f.rngState = 1;
                followers_.push_back(f);
                ++count;
            }
        }
        return count;
    }

    /// Dandori Charge (Y): commands all whistled followers to rush the nearest
    /// enemy castle (or nearest enemy building if no enemy castle exists).
    int chargeNearestEnemyCastle(int cx, int cy) noexcept {
        (void)cx;
        (void)cy;
        bool hasEnemyBuilding = false;
        for (const auto& b : buildings_) {
            if (b.faction == Faction::Enemy) {
                hasEnemyBuilding = true;
                break;
            }
        }
        if (!hasEnemyBuilding) return 0;

        int charged = 0;
        for (auto& f : followers_) {
            if (f.faction == Faction::Player && f.whistled) {
                f.charging = true;
                ++charged;
            }
        }
        return charged;
    }

    /// Seeds a rival enemy outpost on the eastern side of the terrain (for gameplay/demos).
    bool seedEnemyOutpost(const TerrainMap& terrain) {
        const int startX = (terrain.width() * 3) / 4;
        const int startY = terrain.height() / 2;
        for (int r = 0; r < std::max(terrain.width(), terrain.height()); ++r) {
            for (int dy = -r; dy <= r; ++dy) {
                for (int dx = -r; dx <= r; ++dx) {
                    const int x = startX + dx;
                    const int y = startY + dy;
                    if (plateauSupportAt(terrain, x, y) >= 3 && canPlaceBuildingAt(terrain, x, y)) {
                        if (placeBuilding(terrain, x, y, BuildingType::Castle, Faction::Enemy, 8)) {
                            spawnFollower(terrain, x, y, Faction::Enemy);
                            return true;
                        }
                    }
                }
            }
        }
        return false;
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

    /// Seeds neutral Wildmen across northern/southern flanks of the island.
    void seedInitialWildmen(const TerrainMap& terrain, int count = 4) {
        const int anchors[2][2] = {
            {terrain.width() / 2, std::max(1, terrain.height() / 4)},
            {terrain.width() / 2, std::min(terrain.height() - 2, (terrain.height() * 3) / 4)}
        };
        int spawned = 0;
        for (int pass = 0; pass < 2 && spawned < count; ++pass) {
            const int ax = anchors[pass][0];
            const int ay = anchors[pass][1];
            const int target = (pass == 0) ? (count + 1) / 2 : count;
            for (int r = 0; r < std::max(terrain.width(), terrain.height()) && spawned < target; ++r) {
                for (int dy = -r; dy <= r && spawned < target; ++dy) {
                    for (int dx = -r; dx <= r && spawned < target; ++dx) {
                        if (std::max(std::abs(dx), std::abs(dy)) != r) continue;
                        if (spawnFollower(terrain, ax + dx, ay + dy, Faction::Wild)) {
                            ++spawned;
                        }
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
        for (const auto& f : followers_) {
            if (f.faction == Faction::Player) {
                ++s.wanderingFollowers;
                if (f.whistled) ++s.whistledFollowers;
                if (f.charging) ++s.chargingFollowers;
                if (f.role == FollowerRole::Knight) ++s.knights;
                if (f.shieldTimer > 0.0f && f.shieldHp > 0) ++s.shieldedFollowers;
                if (f.speedTimer > 0.0f) ++s.speedBuffedFollowers;
            } else if (f.faction == Faction::Enemy) {
                ++s.enemyFollowers;
            } else {
                ++s.wildFollowers;
            }
        }
        for (const auto& b : buildings_) {
            if (b.faction == Faction::Enemy) {
                ++s.enemyBuildings;
                continue;
            }
            s.housedPopulation += b.population;
            if (b.hasArrowTower) ++s.arrowTowers;
            if (b.hasCatapult) ++s.catapults;
            if (b.shieldTimer > 0.0f && b.shieldHp > 0) ++s.shieldedBuildings;
            switch (b.type) {
                case BuildingType::Tent: ++s.tents; break;
                case BuildingType::Hut: ++s.huts; break;
                case BuildingType::Farm: ++s.farms; break;
                case BuildingType::Castle: ++s.castles; break;
                case BuildingType::None: break;
            }
        }
        s.totalPopulation = s.housedPopulation + s.wanderingFollowers;
        s.manaPerSecond = manaPerSecond();
        s.cooldownMultiplier = cooldownMultiplier();
        s.activeSwamps = static_cast<int>(swamps_.size());
        s.activeWhirlwinds = static_cast<int>(whirlwinds_.size());
        s.activeVolcanoes = static_cast<int>(volcanoes_.size());
        s.activeLightningStorms = static_cast<int>(lightningStorms_.size());
        s.activeFireRains = static_cast<int>(fireRains_.size());
        s.armageddonActive = armageddonActive_;
        s.armageddonOutcome = armageddonOutcome_;
        return s;
    }

    void step(const TerrainMap& terrain, float dt) {
        if (dt <= 0.0f) return;

        reconcileTerrainChanges(terrain);
        const float cdDelta = dt * cooldownMultiplier();
        for (float& cd : miracleCooldowns_) {
            if (cd > 0.0f) {
                cd = std::max(0.0f, cd - cdDelta);
            }
        }
        updateDisasters(terrain, dt);
        updateFollowers(terrain, dt);
        updateBuildingsAndMana(terrain, dt);
        if (armageddonActive_) {
            resolveArmageddonOutcome();
        }
    }

private:
    static std::uint32_t nextRand(std::uint32_t& state) noexcept {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }

    std::uint32_t deriveSeed(std::uint32_t id) noexcept {
        rngSeed_ = rngSeed_ * 1664525u + 1013904223u;
        std::uint32_t s = rngSeed_ ^ (id * 2654435761u);
        return (s == 0) ? 1u : s;
    }

    static void applyFollowerDamage(Follower& f, int amount) noexcept {
        if (amount <= 0 || f.hp <= 0) return;
        if (f.shieldTimer > 0.0f && f.shieldHp > 0) {
            const int absorbed = std::min(f.shieldHp, amount);
            f.shieldHp -= absorbed;
            amount -= absorbed;
            if (f.shieldHp <= 0) {
                f.shieldHp = 0;
                f.shieldTimer = 0.0f;
            }
        }
        f.hp -= amount;
    }

    static void applyBuildingDamage(Building& b, int amount) noexcept {
        if (amount <= 0 || b.hp <= 0) return;
        if (b.shieldTimer > 0.0f && b.shieldHp > 0) {
            const int absorbed = std::min(b.shieldHp, amount);
            b.shieldHp -= absorbed;
            amount -= absorbed;
            if (b.shieldHp <= 0) {
                b.shieldHp = 0;
                b.shieldTimer = 0.0f;
            }
        }
        b.hp -= amount;
    }

    void damageArea(int cx, int cy, int radius, int buildingDamage, int followerDamage) noexcept {
        for (auto& b : buildings_) {
            if (b.hp <= 0) continue;
            if (std::max(std::abs(b.x - cx), std::abs(b.y - cy)) <= radius) {
                applyBuildingDamage(b, buildingDamage);
            }
        }
        for (auto& f : followers_) {
            if (f.hp <= 0) continue;
            if (std::max(std::abs(f.x - cx), std::abs(f.y - cy)) <= radius) {
                applyFollowerDamage(f, followerDamage);
            }
        }
    }

    void clearSwampAt(int x, int y) {
        swamps_.erase(
            std::remove_if(swamps_.begin(), swamps_.end(),
                           [x, y](const SwampTrap& s) { return s.x == x && s.y == y; }),
            swamps_.end());
    }

    static bool stepRandomLand(const TerrainMap& terrain, int& fx, int& fy, std::uint32_t& rng) noexcept {
        constexpr int kDx[4] = {1, -1, 0, 0};
        constexpr int kDy[4] = {0, 0, 1, -1};
        int candidates[4];
        int count = 0;
        for (int dir = 0; dir < 4; ++dir) {
            const int nx = fx + kDx[dir];
            const int ny = fy + kDy[dir];
            if (terrain.inBounds(nx, ny) && !terrain.isWater(nx, ny) && !terrain.isLava(nx, ny)) {
                candidates[count++] = dir;
            }
        }
        if (count == 0) return false;
        const int pick = candidates[nextRand(rng) % static_cast<std::uint32_t>(count)];
        fx += kDx[pick];
        fy += kDy[pick];
        return true;
    }

    static bool stepToward(const TerrainMap& terrain, int& fx, int& fy, int tx, int ty,
                           std::uint32_t& rng) noexcept {
        constexpr int kDx[4] = {1, -1, 0, 0};
        constexpr int kDy[4] = {0, 0, 1, -1};
        const int curDist = std::abs(fx - tx) + std::abs(fy - ty);
        if (curDist == 0) return false;

        int bestDist = curDist;
        int bestDirs[4];
        int bestCount = 0;

        for (int dir = 0; dir < 4; ++dir) {
            const int nx = fx + kDx[dir];
            const int ny = fy + kDy[dir];
            if (!terrain.inBounds(nx, ny) || terrain.isWater(nx, ny) || terrain.isLava(nx, ny)) continue;
            const int d = std::abs(nx - tx) + std::abs(ny - ty);
            if (d < bestDist) {
                bestDist = d;
                bestCount = 0;
                bestDirs[bestCount++] = dir;
            } else if (d == bestDist && d < curDist) {
                bestDirs[bestCount++] = dir;
            }
        }

        if (bestCount > 0) {
            const int pick = bestDirs[nextRand(rng) % static_cast<std::uint32_t>(bestCount)];
            fx += kDx[pick];
            fy += kDy[pick];
            return true;
        }
        return false;
    }

    const Building* findNearestBuildingForFaction(int x, int y, Faction targetFaction,
                                                  bool preferCastle) const noexcept {
        const Building* best = nullptr;
        int bestDist = 1'000'000;
        if (preferCastle) {
            for (const auto& b : buildings_) {
                if (b.faction != targetFaction || b.hp <= 0) continue;
                if (b.type != BuildingType::Castle) continue;
                const int d = std::abs(b.x - x) + std::abs(b.y - y);
                if (d < bestDist) {
                    bestDist = d;
                    best = &b;
                }
            }
            if (best) return best;
        }
        for (const auto& b : buildings_) {
            if (b.faction != targetFaction || b.hp <= 0) continue;
            const int d = std::abs(b.x - x) + std::abs(b.y - y);
            if (d < bestDist) {
                bestDist = d;
                best = &b;
            }
        }
        return best;
    }

    const Building* findNearestEnemyBuilding(int x, int y, bool preferCastle) const noexcept {
        return findNearestBuildingForFaction(x, y, Faction::Enemy, preferCastle);
    }

    Follower* findNearestFollowerForFaction(int x, int y, Faction targetFaction,
                                            int maxChebyshevDist) noexcept {
        Follower* best = nullptr;
        int bestDist = 1'000'000;
        for (auto& f : followers_) {
            if (f.faction != targetFaction || f.hp <= 0) continue;
            const int cheb = std::max(std::abs(f.x - x), std::abs(f.y - y));
            if (cheb > maxChebyshevDist) continue;
            const int manhattan = std::abs(f.x - x) + std::abs(f.y - y);
            if (manhattan < bestDist) {
                bestDist = manhattan;
                best = &f;
            }
        }
        return best;
    }

    const Building* findNearestOpenFriendlyBuilding(int x, int y, Faction faction) const noexcept {
        const Building* best = nullptr;
        int bestDist = 1'000'000;
        for (const auto& b : buildings_) {
            if (b.faction != faction || b.hp <= 0) continue;
            if (b.population >= capacityFor(b.type)) continue;
            const int d = std::abs(b.x - x) + std::abs(b.y - y);
            if (d < bestDist) {
                bestDist = d;
                best = &b;
            }
        }
        return best;
    }

    bool attackAdjacentEnemy(int x, int y, Faction attackerFaction, int damage) noexcept {
        const Faction targetFaction =
            (attackerFaction == Faction::Player) ? Faction::Enemy : Faction::Player;

        for (auto& ef : followers_) {
            if (ef.faction != targetFaction || ef.hp <= 0) continue;
            if (std::max(std::abs(ef.x - x), std::abs(ef.y - y)) <= 1) {
                applyFollowerDamage(ef, damage);
                return true;
            }
        }

        for (auto& eb : buildings_) {
            if (eb.faction != targetFaction || eb.hp <= 0) continue;
            if (std::max(std::abs(eb.x - x), std::abs(eb.y - y)) <= 1) {
                applyBuildingDamage(eb, damage);
                return true;
            }
        }
        return false;
    }

    void reconcileTerrainChanges(const TerrainMap& terrain) {
        if (magnet_.active &&
            (!terrain.inBounds(magnet_.x, magnet_.y) ||
             terrain.isWater(magnet_.x, magnet_.y) ||
             terrain.isLava(magnet_.x, magnet_.y))) {
            magnet_.active = false;
        }

        // Remove buildings submerged by water, buried by lava, or destroyed; downgrade if plateau shrinks.
        for (auto it = buildings_.begin(); it != buildings_.end();) {
            const int support = plateauSupportAt(terrain, it->x, it->y);
            if (support == 0 || terrain.isLava(it->x, it->y) || it->hp <= 0) {
                it = buildings_.erase(it);
                continue;
            }
            while (static_cast<int>(it->type) > static_cast<int>(BuildingType::Tent) &&
                   support < requiredPlateauFor(it->type)) {
                it->type = static_cast<BuildingType>(static_cast<int>(it->type) - 1);
            }
            if (it->type != BuildingType::Castle) {
                it->hasArrowTower = false;
                it->hasCatapult = false;
            }
            it->population = std::min(it->population, capacityFor(it->type));
            it->hp = std::min(it->hp, maxHpFor(*it));
            ++it;
        }

        // Remove wandering followers stranded on water/lava tiles or defeated.
        followers_.erase(
            std::remove_if(followers_.begin(), followers_.end(),
                           [&terrain](const Follower& f) {
                               return f.hp <= 0 || !terrain.inBounds(f.x, f.y) ||
                                      terrain.isWater(f.x, f.y) || terrain.isLava(f.x, f.y);
                           }),
            followers_.end());

        // Remove swamp traps submerged by water, buried by lava, or depleted.
        swamps_.erase(
            std::remove_if(swamps_.begin(), swamps_.end(),
                           [&terrain](const SwampTrap& s) {
                               return s.charges <= 0 || s.remainingDuration <= 0.0f ||
                                      !terrain.inBounds(s.x, s.y) ||
                                      terrain.isWater(s.x, s.y) || terrain.isLava(s.x, s.y);
                           }),
            swamps_.end());
    }

    SwampTrap* mutableSwampAt(int x, int y) noexcept {
        for (auto& s : swamps_) {
            if (s.x == x && s.y == y) return &s;
        }
        return nullptr;
    }

    bool triggerSwampAt(int x, int y) noexcept {
        for (auto& s : swamps_) {
            if (s.x == x && s.y == y && s.charges > 0 && s.remainingDuration > 0.0f) {
                --s.charges;
                return true;
            }
        }
        return false;
    }

    void applyWhirlwindPulse(const TerrainMap& terrain, Whirlwind& w) noexcept {
        for (auto& b : buildings_) {
            if (b.hp <= 0) continue;
            if (std::max(std::abs(b.x - w.x), std::abs(b.y - w.y)) <= 1) {
                applyBuildingDamage(b, kWhirlwindBuildingDamage);
            }
        }

        constexpr int kDx[4] = {1, -1, 0, 0};
        constexpr int kDy[4] = {0, 0, 1, -1};
        for (auto& f : followers_) {
            if (f.hp <= 0) continue;
            if (std::max(std::abs(f.x - w.x), std::abs(f.y - w.y)) <= 1) {
                applyFollowerDamage(f, kWhirlwindFollowerDamage);
                if (f.hp > 0) {
                    const int dir = static_cast<int>(nextRand(w.rngState) % 4u);
                    f.x = std::clamp(f.x + kDx[dir], 0, terrain.width() - 1);
                    f.y = std::clamp(f.y + kDy[dir], 0, terrain.height() - 1);
                    if (terrain.isWater(f.x, f.y) || terrain.isLava(f.x, f.y)) {
                        f.hp = 0;
                    }
                }
            }
        }
    }

    void triggerLightningBolt(const TerrainMap& terrain, LightningStorm& storm) {
        std::vector<std::pair<int, int>> enemyTargets;
        for (const auto& f : followers_) {
            if (f.faction != Faction::Enemy || f.hp <= 0) continue;
            if (std::max(std::abs(f.x - storm.x), std::abs(f.y - storm.y)) <= kLightningStormRadius) {
                enemyTargets.emplace_back(f.x, f.y);
            }
        }
        for (const auto& b : buildings_) {
            if (b.faction != Faction::Enemy || b.hp <= 0) continue;
            if (std::max(std::abs(b.x - storm.x), std::abs(b.y - storm.y)) <= kLightningStormRadius) {
                enemyTargets.emplace_back(b.x, b.y);
            }
        }

        int tx = storm.x;
        int ty = storm.y;
        if (!enemyTargets.empty()) {
            const auto idx = nextRand(storm.rngState) % static_cast<std::uint32_t>(enemyTargets.size());
            tx = enemyTargets[idx].first;
            ty = enemyTargets[idx].second;
        } else {
            const int span = kLightningStormRadius * 2 + 1;
            const int ox = static_cast<int>(nextRand(storm.rngState) % static_cast<std::uint32_t>(span)) - kLightningStormRadius;
            const int oy = static_cast<int>(nextRand(storm.rngState) % static_cast<std::uint32_t>(span)) - kLightningStormRadius;
            tx = std::clamp(storm.x + ox, 0, terrain.width() - 1);
            ty = std::clamp(storm.y + oy, 0, terrain.height() - 1);
        }

        lightningFlashes_.push_back(LightningFlash{tx, ty, 0.25f});
        damageArea(tx, ty, 0, kLightningBuildingDamage, kLightningFollowerDamage);
    }

    void triggerFireRainPulse(const TerrainMap& terrain, FireRainStorm& rain) {
        const int span = kFireRainRadius * 2 + 1;
        for (int drop = 0; drop < kFireRainDropsPerPulse; ++drop) {
            const int ox = static_cast<int>(nextRand(rain.rngState) % static_cast<std::uint32_t>(span)) - kFireRainRadius;
            const int oy = static_cast<int>(nextRand(rain.rngState) % static_cast<std::uint32_t>(span)) - kFireRainRadius;
            const int tx = std::clamp(rain.x + ox, 0, terrain.width() - 1);
            const int ty = std::clamp(rain.y + oy, 0, terrain.height() - 1);
            fireDrops_.push_back(FireDrop{tx, ty, 0.35f});
            clearSwampAt(tx, ty);
            damageArea(tx, ty, kFireRainSplashRadius, kFireRainBuildingDamage, kFireRainFollowerDamage);
        }
    }

    void updateDisasters(const TerrainMap& terrain, float dt) {
        for (auto& s : swamps_) {
            s.remainingDuration -= dt;
        }
        swamps_.erase(
            std::remove_if(swamps_.begin(), swamps_.end(),
                           [](const SwampTrap& s) {
                               return s.remainingDuration <= 0.0f || s.charges <= 0;
                           }),
            swamps_.end());

        for (auto& f : followers_) {
            if (f.hp > 0 && triggerSwampAt(f.x, f.y)) {
                f.hp = 0;
            }
        }

        constexpr int kDx[4] = {1, -1, 0, 0};
        constexpr int kDy[4] = {0, 0, 1, -1};
        for (auto& w : whirlwinds_) {
            w.remainingDuration -= dt;
            if (w.remainingDuration <= 0.0f) continue;

            w.moveTimer += dt;
            while (w.moveTimer >= kWhirlwindMoveInterval) {
                w.moveTimer -= kWhirlwindMoveInterval;
                const Building* target = findNearestEnemyBuilding(w.x, w.y, false);
                if (target && (nextRand(w.rngState) % 2u) == 0u) {
                    const int dx = target->x - w.x;
                    const int dy = target->y - w.y;
                    if (std::abs(dx) >= std::abs(dy) && dx != 0) {
                        w.x = std::clamp(w.x + (dx > 0 ? 1 : -1), 0, terrain.width() - 1);
                    } else if (dy != 0) {
                        w.y = std::clamp(w.y + (dy > 0 ? 1 : -1), 0, terrain.height() - 1);
                    }
                } else {
                    const int dir = static_cast<int>(nextRand(w.rngState) % 4u);
                    w.x = std::clamp(w.x + kDx[dir], 0, terrain.width() - 1);
                    w.y = std::clamp(w.y + kDy[dir], 0, terrain.height() - 1);
                }
            }

            w.pulseTimer += dt;
            while (w.pulseTimer >= kWhirlwindPulseInterval) {
                w.pulseTimer -= kWhirlwindPulseInterval;
                applyWhirlwindPulse(terrain, w);
            }
        }

        for (auto& v : volcanoes_) {
            v.remainingDuration -= dt;
            if (v.remainingDuration <= 0.0f) continue;
            v.pulseTimer += dt;
            while (v.pulseTimer >= kVolcanoPulseInterval) {
                v.pulseTimer -= kVolcanoPulseInterval;
                damageArea(v.x, v.y, 1, kVolcanoPulseBuildingDamage, kVolcanoPulseFollowerDamage);
            }
        }

        for (auto& storm : lightningStorms_) {
            storm.remainingDuration -= dt;
            if (storm.remainingDuration <= 0.0f) continue;
            storm.strikeTimer += dt;
            while (storm.strikeTimer >= kLightningStormInterval) {
                storm.strikeTimer -= kLightningStormInterval;
                triggerLightningBolt(terrain, storm);
            }
        }

        for (auto& rain : fireRains_) {
            rain.remainingDuration -= dt;
            if (rain.remainingDuration <= 0.0f) continue;
            rain.pulseTimer += dt;
            while (rain.pulseTimer >= kFireRainPulseInterval) {
                rain.pulseTimer -= kFireRainPulseInterval;
                triggerFireRainPulse(terrain, rain);
            }
        }

        for (auto& tremor : earthquakeTremors_) tremor.remainingDuration -= dt;
        for (auto& surge : floodSurges_) surge.remainingDuration -= dt;
        for (auto& flash : lightningFlashes_) flash.remainingDuration -= dt;
        for (auto& impact : meteorImpacts_) impact.remainingDuration -= dt;
        for (auto& drop : fireDrops_) drop.remainingDuration -= dt;

        earthquakeTremors_.erase(
            std::remove_if(earthquakeTremors_.begin(), earthquakeTremors_.end(),
                           [](const EarthquakeTremor& t) { return t.remainingDuration <= 0.0f; }),
            earthquakeTremors_.end());
        floodSurges_.erase(
            std::remove_if(floodSurges_.begin(), floodSurges_.end(),
                           [](const FloodSurge& s) { return s.remainingDuration <= 0.0f; }),
            floodSurges_.end());

        whirlwinds_.erase(
            std::remove_if(whirlwinds_.begin(), whirlwinds_.end(),
                           [](const Whirlwind& w) { return w.remainingDuration <= 0.0f; }),
            whirlwinds_.end());
        volcanoes_.erase(
            std::remove_if(volcanoes_.begin(), volcanoes_.end(),
                           [](const VolcanoEruption& v) { return v.remainingDuration <= 0.0f; }),
            volcanoes_.end());
        lightningStorms_.erase(
            std::remove_if(lightningStorms_.begin(), lightningStorms_.end(),
                           [](const LightningStorm& s) { return s.remainingDuration <= 0.0f; }),
            lightningStorms_.end());
        lightningFlashes_.erase(
            std::remove_if(lightningFlashes_.begin(), lightningFlashes_.end(),
                           [](const LightningFlash& f) { return f.remainingDuration <= 0.0f; }),
            lightningFlashes_.end());
        meteorImpacts_.erase(
            std::remove_if(meteorImpacts_.begin(), meteorImpacts_.end(),
                           [](const MeteorImpact& m) { return m.remainingDuration <= 0.0f; }),
            meteorImpacts_.end());
        fireRains_.erase(
            std::remove_if(fireRains_.begin(), fireRains_.end(),
                           [](const FireRainStorm& r) { return r.remainingDuration <= 0.0f; }),
            fireRains_.end());
        fireDrops_.erase(
            std::remove_if(fireDrops_.begin(), fireDrops_.end(),
                           [](const FireDrop& d) { return d.remainingDuration <= 0.0f; }),
            fireDrops_.end());

        swamps_.erase(
            std::remove_if(swamps_.begin(), swamps_.end(),
                           [](const SwampTrap& s) { return s.charges <= 0; }),
            swamps_.end());

        pruneDestroyedEntities();
    }

    void updateFollowers(const TerrainMap& terrain, float dt) {
        constexpr float kMoveInterval = 0.28f;
        constexpr float kChargeMoveInterval = 0.14f;
        constexpr float kKnightMoveInterval = 0.16f;
        constexpr float kAttackInterval = 0.28f;

        std::vector<Follower> remaining;
        remaining.reserve(followers_.size());

        for (std::size_t idx = 0; idx < followers_.size(); ++idx) {
            Follower f = followers_[idx];
            if (f.hp <= 0) continue;

            if (f.shieldTimer > 0.0f) {
                f.shieldTimer = std::max(0.0f, f.shieldTimer - dt);
                if (f.shieldTimer <= 0.0f) {
                    f.shieldHp = 0;
                }
            }
            if (f.speedTimer > 0.0f) {
                f.speedTimer = std::max(0.0f, f.speedTimer - dt);
            }
            const float effDt = dt * (f.speedTimer > 0.0f ? kSpeedMarchMultiplier : 1.0f);

            // Neutral Wildmen wander peacefully without settling or fighting.
            if (f.faction == Faction::Wild) {
                f.moveTimer += effDt;
                if (f.moveTimer >= kMoveInterval) {
                    f.moveTimer -= kMoveInterval;
                    stepRandomLand(terrain, f.x, f.y, f.rngState);
                }
                if (triggerSwampAt(f.x, f.y)) {
                    f.hp = 0;
                }
                remaining.push_back(f);
                continue;
            }

            // Armageddon End-Game: both tribes charge to the center and fight to the last follower.
            if (armageddonActive_) {
                const Faction targetFaction =
                    (f.faction == Faction::Player) ? Faction::Enemy : Faction::Player;
                f.actionTimer += effDt;
                bool engaged = false;
                if (f.actionTimer >= kAttackInterval) {
                    if (attackAdjacentEnemy(f.x, f.y, f.faction, f.strength)) {
                        f.actionTimer -= kAttackInterval;
                        engaged = true;
                    } else {
                        f.actionTimer = kAttackInterval;
                    }
                }
                if (!engaged) {
                    f.moveTimer += effDt;
                    if (f.moveTimer >= kChargeMoveInterval) {
                        f.moveTimer -= kChargeMoveInterval;
                        const int distToCenter = std::max(
                            std::abs(f.x - armageddonCenterX_),
                            std::abs(f.y - armageddonCenterY_));
                        const Follower* ef = findNearestFollowerForFaction(f.x, f.y, targetFaction, 1'000'000);
                        bool stepped = false;
                        if (ef != nullptr) {
                            const int distToEnemy = std::max(
                                std::abs(f.x - ef->x),
                                std::abs(f.y - ef->y));
                            if (distToEnemy <= 4 || distToCenter <= 3) {
                                stepped = stepToward(terrain, f.x, f.y, ef->x, ef->y, f.rngState);
                            }
                        }
                        if (!stepped && distToCenter > 0) {
                            stepped = stepToward(terrain, f.x, f.y, armageddonCenterX_, armageddonCenterY_, f.rngState);
                        }
                        if (!stepped) {
                            stepRandomLand(terrain, f.x, f.y, f.rngState);
                        }
                    }
                }
                if (triggerSwampAt(f.x, f.y)) {
                    f.hp = 0;
                }
                remaining.push_back(f);
                continue;
            }

            // Paladin/Knight behavior: autonomous crusade to burn rival settlements.
            if (f.role == FollowerRole::Knight) {
                const Faction targetFaction =
                    (f.faction == Faction::Player) ? Faction::Enemy : Faction::Player;
                f.actionTimer += effDt;
                bool engaged = false;
                if (f.actionTimer >= kAttackInterval) {
                    if (attackAdjacentEnemy(f.x, f.y, f.faction, f.strength)) {
                        f.actionTimer -= kAttackInterval;
                        engaged = true;
                    } else {
                        f.actionTimer = kAttackInterval;
                    }
                }
                if (!engaged) {
                    f.moveTimer += effDt;
                    if (f.moveTimer >= kKnightMoveInterval) {
                        f.moveTimer -= kKnightMoveInterval;
                        int targetX = 0;
                        int targetY = 0;
                        bool hasTarget = false;
                        if (const Building* eb = findNearestBuildingForFaction(f.x, f.y, targetFaction, false)) {
                            targetX = eb->x;
                            targetY = eb->y;
                            hasTarget = true;
                        } else if (const Follower* ef = findNearestFollowerForFaction(f.x, f.y, targetFaction, 1'000'000)) {
                            targetX = ef->x;
                            targetY = ef->y;
                            hasTarget = true;
                        }
                        if (hasTarget) {
                            if (!stepToward(terrain, f.x, f.y, targetX, targetY, f.rngState)) {
                                stepRandomLand(terrain, f.x, f.y, f.rngState);
                            }
                        } else if (f.faction == Faction::Player && magnet_.active &&
                                   std::max(std::abs(f.x - magnet_.x), std::abs(f.y - magnet_.y)) > 1) {
                            stepToward(terrain, f.x, f.y, magnet_.x, magnet_.y, f.rngState);
                        } else {
                            stepRandomLand(terrain, f.x, f.y, f.rngState);
                        }
                    }
                }
                if (triggerSwampAt(f.x, f.y)) {
                    f.hp = 0;
                }
                remaining.push_back(f);
                continue;
            }

            if (f.faction == Faction::Player && f.charging) {
                const Building* target = findNearestEnemyBuilding(f.x, f.y, true);
                if (!target) {
                    f.charging = false;
                    f.whistled = false;
                } else {
                    const int distToTarget = std::max(std::abs(f.x - target->x), std::abs(f.y - target->y));
                    f.actionTimer += effDt;
                    if (distToTarget <= 1 && f.actionTimer >= kAttackInterval) {
                        f.actionTimer -= kAttackInterval;
                        if (Building* tb = mutableBuildingAt(target->x, target->y)) {
                            applyBuildingDamage(*tb, 2);
                        }
                    } else if (distToTarget > 1) {
                        f.actionTimer = kAttackInterval;
                    }

                    f.moveTimer += effDt;
                    if (f.moveTimer >= kChargeMoveInterval) {
                        f.moveTimer -= kChargeMoveInterval;
                        if (distToTarget > 1) {
                            if (!stepToward(terrain, f.x, f.y, target->x, target->y, f.rngState)) {
                                stepRandomLand(terrain, f.x, f.y, f.rngState);
                            }
                        }
                    }
                    if (triggerSwampAt(f.x, f.y)) {
                        f.hp = 0;
                    }
                    remaining.push_back(f);
                    continue;
                }
            }

            if (f.faction == Faction::Player) {
                if (tribeMode_ == TribeMode::Settle) {
                    if (Building* existing = mutableBuildingAt(f.x, f.y)) {
                        if (existing->faction == Faction::Player &&
                            existing->population < capacityFor(existing->type)) {
                            ++existing->population;
                            continue;
                        }
                    }
                    if (canPlaceBuildingAt(terrain, f.x, f.y)) {
                        Building b;
                        b.id = nextId_++;
                        b.x = f.x;
                        b.y = f.y;
                        b.type = BuildingType::Tent;
                        b.faction = Faction::Player;
                        b.population = 1;
                        b.hp = maxHpFor(BuildingType::Tent);
                        b.growthProgress = 0.0f;
                        buildings_.push_back(b);
                        continue;
                    }
                    f.moveTimer += effDt;
                    if (f.moveTimer >= kMoveInterval) {
                        f.moveTimer -= kMoveInterval;
                        if (magnet_.active &&
                            std::max(std::abs(f.x - magnet_.x), std::abs(f.y - magnet_.y)) > 1) {
                            if (!stepToward(terrain, f.x, f.y, magnet_.x, magnet_.y, f.rngState)) {
                                stepRandomLand(terrain, f.x, f.y, f.rngState);
                            }
                        } else {
                            stepRandomLand(terrain, f.x, f.y, f.rngState);
                        }
                    }
                } else if (tribeMode_ == TribeMode::Gather) {
                    if (Building* existing = mutableBuildingAt(f.x, f.y)) {
                        if (existing->faction == Faction::Player &&
                            existing->population < capacityFor(existing->type)) {
                            ++existing->population;
                            continue;
                        }
                    }
                    f.moveTimer += effDt;
                    if (f.moveTimer >= kMoveInterval) {
                        f.moveTimer -= kMoveInterval;
                        if (magnet_.active) {
                            if (f.x != magnet_.x || f.y != magnet_.y) {
                                if (!stepToward(terrain, f.x, f.y, magnet_.x, magnet_.y, f.rngState)) {
                                    stepRandomLand(terrain, f.x, f.y, f.rngState);
                                }
                            }
                        } else if (const Building* open = findNearestOpenFriendlyBuilding(f.x, f.y, Faction::Player)) {
                            if (!stepToward(terrain, f.x, f.y, open->x, open->y, f.rngState)) {
                                stepRandomLand(terrain, f.x, f.y, f.rngState);
                            }
                        } else {
                            stepRandomLand(terrain, f.x, f.y, f.rngState);
                        }
                    }
                } else if (tribeMode_ == TribeMode::Fight) {
                    f.actionTimer += effDt;
                    bool engaged = false;
                    if (f.actionTimer >= kAttackInterval) {
                        if (attackAdjacentEnemy(f.x, f.y, Faction::Player, 1)) {
                            f.actionTimer -= kAttackInterval;
                            engaged = true;
                        } else {
                            f.actionTimer = kAttackInterval;
                        }
                    }
                    if (!engaged) {
                        f.moveTimer += effDt;
                        if (f.moveTimer >= kMoveInterval) {
                            f.moveTimer -= kMoveInterval;
                            int targetX = 0;
                            int targetY = 0;
                            bool hasTarget = false;
                            int bestDist = 1'000'000;
                            for (const auto& ef : followers_) {
                                if (ef.faction != Faction::Enemy || ef.hp <= 0) continue;
                                const int d = std::abs(ef.x - f.x) + std::abs(ef.y - f.y);
                                if (d < bestDist) {
                                    bestDist = d;
                                    targetX = ef.x;
                                    targetY = ef.y;
                                    hasTarget = true;
                                }
                            }
                            if (!hasTarget) {
                                if (const Building* eb = findNearestEnemyBuilding(f.x, f.y, false)) {
                                    targetX = eb->x;
                                    targetY = eb->y;
                                    hasTarget = true;
                                }
                            }
                            if (hasTarget) {
                                if (!stepToward(terrain, f.x, f.y, targetX, targetY, f.rngState)) {
                                    stepRandomLand(terrain, f.x, f.y, f.rngState);
                                }
                            } else if (magnet_.active &&
                                       std::max(std::abs(f.x - magnet_.x), std::abs(f.y - magnet_.y)) > 1) {
                                stepToward(terrain, f.x, f.y, magnet_.x, magnet_.y, f.rngState);
                            } else {
                                stepRandomLand(terrain, f.x, f.y, f.rngState);
                            }
                        }
                    }
                } else { // TribeMode::GoToMagnet
                    f.moveTimer += effDt;
                    if (f.moveTimer >= kMoveInterval) {
                        f.moveTimer -= kMoveInterval;
                        if (magnet_.active) {
                            if (std::max(std::abs(f.x - magnet_.x), std::abs(f.y - magnet_.y)) > 1) {
                                if (!stepToward(terrain, f.x, f.y, magnet_.x, magnet_.y, f.rngState)) {
                                    stepRandomLand(terrain, f.x, f.y, f.rngState);
                                }
                            }
                        } else {
                            stepRandomLand(terrain, f.x, f.y, f.rngState);
                        }
                    }
                }
                if (triggerSwampAt(f.x, f.y)) {
                    f.hp = 0;
                }
                remaining.push_back(f);
                continue;
            }

            // Enemy follower behavior: settle or wander
            if (Building* existing = mutableBuildingAt(f.x, f.y)) {
                if (existing->faction == Faction::Enemy &&
                    existing->population < capacityFor(existing->type)) {
                    ++existing->population;
                    continue;
                }
            }
            if (canPlaceBuildingAt(terrain, f.x, f.y)) {
                Building b;
                b.id = nextId_++;
                b.x = f.x;
                b.y = f.y;
                b.type = BuildingType::Tent;
                b.faction = Faction::Enemy;
                b.population = 1;
                b.hp = maxHpFor(BuildingType::Tent);
                b.growthProgress = 0.0f;
                buildings_.push_back(b);
                continue;
            }
            f.moveTimer += effDt;
            if (f.moveTimer >= kMoveInterval) {
                f.moveTimer -= kMoveInterval;
                stepRandomLand(terrain, f.x, f.y, f.rngState);
            }
            if (triggerSwampAt(f.x, f.y)) {
                f.hp = 0;
            }
            remaining.push_back(f);
        }

        // Preserve any hp/shield reductions applied to followers during combat
        for (auto& r : remaining) {
            for (const auto& orig : followers_) {
                if (orig.id == r.id) {
                    r.hp = std::min(r.hp, orig.hp);
                    r.shieldHp = std::min(r.shieldHp, orig.shieldHp);
                    if (r.shieldHp <= 0) r.shieldTimer = 0.0f;
                    break;
                }
            }
        }
        remaining.erase(
            std::remove_if(remaining.begin(), remaining.end(),
                           [](const Follower& f) { return f.hp <= 0; }),
            remaining.end());

        followers_ = std::move(remaining);

        // Remove destroyed buildings and defeated followers
        pruneDestroyedEntities();
    }

    void pruneDestroyedEntities() {
        followers_.erase(
            std::remove_if(followers_.begin(), followers_.end(),
                           [](const Follower& f) { return f.hp <= 0; }),
            followers_.end());
        buildings_.erase(
            std::remove_if(buildings_.begin(), buildings_.end(),
                           [](const Building& b) { return b.hp <= 0; }),
            buildings_.end());
    }

    void updateBastionDefenses(Building& b, float dt) noexcept {
        if (b.type != BuildingType::Castle || b.hp <= 0) return;
        const Faction targetFaction =
            (b.faction == Faction::Player) ? Faction::Enemy : Faction::Player;

        if (b.hasArrowTower) {
            b.arrowTowerTimer += dt;
            if (b.arrowTowerTimer >= kArrowTowerInterval) {
                if (Follower* target = findNearestFollowerForFaction(b.x, b.y, targetFaction, kArrowTowerRange)) {
                    applyFollowerDamage(*target, kArrowTowerDamage);
                    b.arrowTowerTimer -= kArrowTowerInterval;
                } else {
                    b.arrowTowerTimer = kArrowTowerInterval;
                }
            }
        }

        if (b.hasCatapult) {
            b.catapultTimer += dt;
            if (b.catapultTimer >= kCatapultInterval) {
                Building* bestTargetBuilding = nullptr;
                int bestDist = 1'000'000;
                for (auto& eb : buildings_) {
                    if (eb.faction != targetFaction || eb.hp <= 0) continue;
                    const int cheb = std::max(std::abs(eb.x - b.x), std::abs(eb.y - b.y));
                    if (cheb > kCatapultRange) continue;
                    const int manhattan = std::abs(eb.x - b.x) + std::abs(eb.y - b.y);
                    // Prefer castles, otherwise nearest enemy building in range
                    const int score = manhattan - ((eb.type == BuildingType::Castle) ? 100 : 0);
                    if (score < bestDist) {
                        bestDist = score;
                        bestTargetBuilding = &eb;
                    }
                }
                if (bestTargetBuilding) {
                    applyBuildingDamage(*bestTargetBuilding, kCatapultDamage);
                    b.catapultTimer -= kCatapultInterval;
                } else if (Follower* ef = findNearestFollowerForFaction(b.x, b.y, targetFaction, kCatapultRange)) {
                    applyFollowerDamage(*ef, kCatapultDamage);
                    b.catapultTimer -= kCatapultInterval;
                } else {
                    b.catapultTimer = kCatapultInterval;
                }
            }
        }
    }

    void updateBuildingsAndMana(const TerrainMap& terrain, float dt) {
        // Iterate by index because spawning followers does not mutate buildings_,
        // and we do not add buildings inside this loop.
        for (std::size_t idx = 0; idx < buildings_.size(); ++idx) {
            auto& b = buildings_[idx];
            if (b.hp <= 0) continue;

            if (b.shieldTimer > 0.0f) {
                b.shieldTimer = std::max(0.0f, b.shieldTimer - dt);
                if (b.shieldTimer <= 0.0f) {
                    b.shieldHp = 0;
                }
            }

            // 0. Siege Bastion defenses (Arrow Tower & Catapult).
            updateBastionDefenses(b, dt);

            const bool isFertile = terrain.isFertile(b.x, b.y);

            // 1. Mana generation from praying player followers.
            if (b.faction == Faction::Player) {
                const float manaMult = isFertile ? kFertileManaMultiplier : 1.0f;
                mana_ = std::min(kMaxMana, mana_ + static_cast<float>(b.population) * manaRateFor(b.type) * manaMult * dt);
            }

            // 2. Population growth.
            const float popFactor = 0.6f + 0.15f * static_cast<float>(b.population);
            const float growthMult = isFertile ? kFertileGrowthMultiplier : 1.0f;
            b.growthProgress += growthRateFor(b.type) * popFactor * growthMult * dt;

            while (b.growthProgress >= 1.0f) {
                b.growthProgress -= 1.0f;
                const int cap = capacityFor(b.type);
                if (b.population < cap) {
                    ++b.population;
                } else {
                    // Full dwelling sends out a new wandering follower to expand.
                    spawnFollower(terrain, b.x, b.y, b.faction);
                }
            }

            // 3. Automatic dwelling upgrades when population & flat plateau support it.
            const int support = plateauSupportAt(terrain, b.x, b.y);
            if (b.type == BuildingType::Tent &&
                b.population >= capacityFor(BuildingType::Tent) &&
                support >= requiredPlateauFor(BuildingType::Hut)) {
                b.type = BuildingType::Hut;
                b.hp = maxHpFor(BuildingType::Hut);
            }
            if (b.type == BuildingType::Hut &&
                b.population >= capacityFor(BuildingType::Hut) &&
                support >= requiredPlateauFor(BuildingType::Farm)) {
                b.type = BuildingType::Farm;
                b.hp = maxHpFor(BuildingType::Farm);
            }
            if (b.type == BuildingType::Farm &&
                b.population >= capacityFor(BuildingType::Farm) &&
                support >= requiredPlateauFor(BuildingType::Castle)) {
                b.type = BuildingType::Castle;
                b.hp = maxHpFor(BuildingType::Castle);
            }
        }

        pruneDestroyedEntities();
    }

    Building* mutableBuildingAt(int x, int y) noexcept {
        for (auto& b : buildings_) {
            if (b.x == x && b.y == y) return &b;
        }
        return nullptr;
    }

    bool spawnFollowerWithCap(const TerrainMap& terrain, int x, int y, Faction faction, int maxFollowers) {
        if (!terrain.inBounds(x, y) || terrain.isWater(x, y) || terrain.isLava(x, y)) return false;
        if (static_cast<int>(followers_.size()) >= maxFollowers) return false;

        Follower f;
        f.id = nextId_++;
        f.x = x;
        f.y = y;
        f.faction = faction;
        f.hp = 3;
        f.whistled = false;
        f.charging = false;
        f.moveTimer = 0.0f;
        f.actionTimer = 0.0f;
        f.rngState = deriveSeed(f.id);
        followers_.push_back(f);
        return true;
    }

    void resolveArmageddonOutcome() noexcept {
        int playerAlive = 0;
        int enemyAlive = 0;
        for (const auto& f : followers_) {
            if (f.hp <= 0) continue;
            if (f.faction == Faction::Player) ++playerAlive;
            else if (f.faction == Faction::Enemy) ++enemyAlive;
        }
        if (playerAlive > 0 && enemyAlive == 0) {
            armageddonOutcome_ = ArmageddonOutcome::PlayerVictory;
            armageddonActive_ = false;
        } else if (enemyAlive > 0 && playerAlive == 0) {
            armageddonOutcome_ = ArmageddonOutcome::EnemyVictory;
            armageddonActive_ = false;
        } else if (playerAlive == 0 && enemyAlive == 0) {
            armageddonOutcome_ = ArmageddonOutcome::Draw;
            armageddonActive_ = false;
        }
    }

    std::vector<Building> buildings_;
    std::vector<Follower> followers_;
    std::vector<SwampTrap> swamps_;
    std::vector<Whirlwind> whirlwinds_;
    std::vector<EarthquakeTremor> earthquakeTremors_;
    std::vector<FloodSurge> floodSurges_;
    std::vector<VolcanoEruption> volcanoes_;
    std::vector<LightningStorm> lightningStorms_;
    std::vector<LightningFlash> lightningFlashes_;
    std::vector<MeteorImpact> meteorImpacts_;
    std::vector<FireRainStorm> fireRains_;
    std::vector<FireDrop> fireDrops_;
    PapalMagnet magnet_{};
    TribeMode tribeMode_ = TribeMode::Settle;
    MiracleType selectedMiracle_ = MiracleType::Swamp;
    std::array<float, kMiracleCount> miracleCooldowns_{};
    float mana_ = 0.0f;
    bool armageddonActive_ = false;
    ArmageddonOutcome armageddonOutcome_ = ArmageddonOutcome::None;
    int armageddonCenterX_ = 0;
    int armageddonCenterY_ = 0;
    std::uint32_t nextId_ = 1;
    std::uint32_t rngSeed_ = 0x9E3779B9u;
};

} // namespace populous
