#pragma once

#include "settlement_sim.hpp"
#include "terrain_sim.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <istream>
#include <ostream>
#include <string>
#include <vector>

namespace populous::xbox {

struct SafeRect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
};

/// 10-foot TV safe-zone geometry helpers for Xbox XR compliance.
/// Title-safe uses a 90% inner box (5% margin on every edge).
/// Action-safe uses a 93% inner box (3.5% margin on every edge).
class TvSafeZone {
public:
    static SafeRect titleSafeRect(int screenW, int screenH) noexcept {
        if (screenW <= 0 || screenH <= 0) return {};
        const int marginX = (screenW * 5) / 100;
        const int marginY = (screenH * 5) / 100;
        return SafeRect{
            marginX,
            marginY,
            std::max(1, screenW - marginX * 2),
            std::max(1, screenH - marginY * 2)
        };
    }

    static SafeRect actionSafeRect(int screenW, int screenH) noexcept {
        if (screenW <= 0 || screenH <= 0) return {};
        const int marginX = (screenW * 35) / 1000;
        const int marginY = (screenH * 35) / 1000;
        return SafeRect{
            marginX,
            marginY,
            std::max(1, screenW - marginX * 2),
            std::max(1, screenH - marginY * 2)
        };
    }

    static bool isInsideTitleSafe(const SafeRect& rect, int screenW, int screenH) noexcept {
        if (rect.w <= 0 || rect.h <= 0) return false;
        const SafeRect safe = titleSafeRect(screenW, screenH);
        return rect.x >= safe.x &&
               rect.y >= safe.y &&
               (rect.x + rect.w) <= (safe.x + safe.w) &&
               (rect.y + rect.h) <= (safe.y + safe.h);
    }

    static SafeRect clampToTitleSafe(SafeRect rect, int screenW, int screenH) noexcept {
        const SafeRect safe = titleSafeRect(screenW, screenH);
        rect.w = std::clamp(rect.w, 1, safe.w);
        rect.h = std::clamp(rect.h, 1, safe.h);
        rect.x = std::clamp(rect.x, safe.x, safe.x + safe.w - rect.w);
        rect.y = std::clamp(rect.y, safe.y, safe.y + safe.h - rect.h);
        return rect;
    }
};

/// Tracks gamepad connection state and auto-pause prompt for Xbox XR.
class ControllerPromptState {
public:
    void onControllerConnected() noexcept {
        controllerConnected_ = true;
        hadController_ = true;
        disconnectPromptActive_ = false;
    }

    void onControllerDisconnected(bool hasFallbackController) noexcept {
        if (hasFallbackController) {
            controllerConnected_ = true;
            disconnectPromptActive_ = false;
            return;
        }
        controllerConnected_ = false;
        if (hadController_) {
            disconnectPromptActive_ = true;
        }
    }

    bool dismissIfConnected() noexcept {
        if (controllerConnected_) {
            disconnectPromptActive_ = false;
            return true;
        }
        return false;
    }

    bool controllerConnected() const noexcept { return controllerConnected_; }
    bool hadController() const noexcept { return hadController_; }
    bool disconnectPromptActive() const noexcept { return disconnectPromptActive_; }
    bool shouldPauseSimulation() const noexcept { return disconnectPromptActive_; }

private:
    bool controllerConnected_ = false;
    bool hadController_ = false;
    bool disconnectPromptActive_ = false;
};

/// Tracks Xbox Store & Certification readiness gates (Issue #17).
struct XboxCertChecklist {
    bool ciUwpBuild = true;
    bool devModeSideloading = false;
    bool xrControllerDisconnect = true;
    bool xrSuspendResume = true;
    bool xrTvSafeZone = true;
    bool publicStoreEligibility = false;
    bool ipNamingClearance = false;

    int completedCount() const noexcept {
        return static_cast<int>(ciUwpBuild) +
               static_cast<int>(devModeSideloading) +
               static_cast<int>(xrControllerDisconnect) +
               static_cast<int>(xrSuspendResume) +
               static_cast<int>(xrTvSafeZone) +
               static_cast<int>(publicStoreEligibility) +
               static_cast<int>(ipNamingClearance);
    }

    static constexpr int totalCount() noexcept { return 7; }

    bool isXrReady() const noexcept {
        return xrControllerDisconnect && xrSuspendResume && xrTvSafeZone;
    }

    bool isStoreReady() const noexcept {
        return completedCount() == totalCount();
    }
};

struct SuspendSnapshot {
    int cursorX = 0;
    int cursorY = 0;
    int simSpeedIndex = 1;
    bool showPlateaus = true;
    TerrainMap terrain{32, 18, 0};
    SettlementSim settlements{};
};

namespace detail {

template <typename T>
bool writePod(std::ostream& os, const T& val) {
    os.write(reinterpret_cast<const char*>(&val), sizeof(T));
    return static_cast<bool>(os);
}

template <typename T>
bool readPod(std::istream& is, T& val) {
    is.read(reinterpret_cast<char*>(&val), sizeof(T));
    return static_cast<bool>(is);
}

} // namespace detail

inline bool serializeSuspendSnapshot(std::ostream& os, const SuspendSnapshot& snap) {
    constexpr std::uint32_t kMagic = 0x53585250u; // "PRXS"
    constexpr std::uint32_t kVersion = 1u;

    if (!detail::writePod(os, kMagic)) return false;
    if (!detail::writePod(os, kVersion)) return false;

    const std::int32_t cx = snap.cursorX;
    const std::int32_t cy = snap.cursorY;
    const std::int32_t speedIdx = snap.simSpeedIndex;
    const std::uint8_t showPlat = snap.showPlateaus ? 1u : 0u;
    if (!detail::writePod(os, cx)) return false;
    if (!detail::writePod(os, cy)) return false;
    if (!detail::writePod(os, speedIdx)) return false;
    if (!detail::writePod(os, showPlat)) return false;

    const std::int32_t w = snap.terrain.width();
    const std::int32_t h = snap.terrain.height();
    const std::int32_t wl = snap.terrain.waterline();
    if (!detail::writePod(os, w)) return false;
    if (!detail::writePod(os, h)) return false;
    if (!detail::writePod(os, wl)) return false;

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const std::uint8_t th = static_cast<std::uint8_t>(snap.terrain.heightAt(x, y));
            const std::uint8_t flags =
                (snap.terrain.isLava(x, y) ? 1u : 0u) |
                (snap.terrain.isFertile(x, y) ? 2u : 0u);
            if (!detail::writePod(os, th)) return false;
            if (!detail::writePod(os, flags)) return false;
        }
    }

    const float mana = snap.settlements.mana();
    const std::uint8_t tribeMode = static_cast<std::uint8_t>(snap.settlements.tribeMode());
    const std::uint8_t selMiracle = static_cast<std::uint8_t>(snap.settlements.selectedMiracle());
    const auto magnet = snap.settlements.magnet();
    const std::uint8_t magnetActive = magnet.active ? 1u : 0u;
    const std::int32_t magnetX = magnet.x;
    const std::int32_t magnetY = magnet.y;
    const std::uint32_t nextId = snap.settlements.nextId();
    const std::uint32_t rngSeed = snap.settlements.rngSeed();

    if (!detail::writePod(os, mana)) return false;
    if (!detail::writePod(os, tribeMode)) return false;
    if (!detail::writePod(os, selMiracle)) return false;
    if (!detail::writePod(os, magnetActive)) return false;
    if (!detail::writePod(os, magnetX)) return false;
    if (!detail::writePod(os, magnetY)) return false;
    if (!detail::writePod(os, nextId)) return false;
    if (!detail::writePod(os, rngSeed)) return false;

    const auto& cooldowns = snap.settlements.miracleCooldowns();
    for (float cd : cooldowns) {
        if (!detail::writePod(os, cd)) return false;
    }

    const auto& buildings = snap.settlements.buildings();
    const std::uint32_t bCount = static_cast<std::uint32_t>(buildings.size());
    if (!detail::writePod(os, bCount)) return false;
    for (const auto& b : buildings) {
        if (!detail::writePod(os, b.id)) return false;
        if (!detail::writePod(os, static_cast<std::int32_t>(b.x))) return false;
        if (!detail::writePod(os, static_cast<std::int32_t>(b.y))) return false;
        if (!detail::writePod(os, static_cast<std::uint8_t>(b.type))) return false;
        if (!detail::writePod(os, static_cast<std::uint8_t>(b.faction))) return false;
        if (!detail::writePod(os, static_cast<std::int32_t>(b.population))) return false;
        if (!detail::writePod(os, static_cast<std::int32_t>(b.hp))) return false;
        if (!detail::writePod(os, b.growthProgress)) return false;
        if (!detail::writePod(os, static_cast<std::uint8_t>(b.hasArrowTower ? 1 : 0))) return false;
        if (!detail::writePod(os, static_cast<std::uint8_t>(b.hasCatapult ? 1 : 0))) return false;
        if (!detail::writePod(os, b.arrowTowerTimer)) return false;
        if (!detail::writePod(os, b.catapultTimer)) return false;
        if (!detail::writePod(os, b.shieldTimer)) return false;
        if (!detail::writePod(os, static_cast<std::int32_t>(b.shieldHp))) return false;
    }

    const auto& followers = snap.settlements.followers();
    const std::uint32_t fCount = static_cast<std::uint32_t>(followers.size());
    if (!detail::writePod(os, fCount)) return false;
    for (const auto& f : followers) {
        if (!detail::writePod(os, f.id)) return false;
        if (!detail::writePod(os, static_cast<std::int32_t>(f.x))) return false;
        if (!detail::writePod(os, static_cast<std::int32_t>(f.y))) return false;
        if (!detail::writePod(os, static_cast<std::uint8_t>(f.faction))) return false;
        if (!detail::writePod(os, static_cast<std::uint8_t>(f.role))) return false;
        if (!detail::writePod(os, static_cast<std::int32_t>(f.hp))) return false;
        if (!detail::writePod(os, static_cast<std::int32_t>(f.strength))) return false;
        if (!detail::writePod(os, static_cast<std::uint8_t>(f.whistled ? 1 : 0))) return false;
        if (!detail::writePod(os, static_cast<std::uint8_t>(f.charging ? 1 : 0))) return false;
        if (!detail::writePod(os, f.moveTimer)) return false;
        if (!detail::writePod(os, f.actionTimer)) return false;
        if (!detail::writePod(os, f.shieldTimer)) return false;
        if (!detail::writePod(os, static_cast<std::int32_t>(f.shieldHp))) return false;
        if (!detail::writePod(os, f.speedTimer)) return false;
        if (!detail::writePod(os, f.rngState)) return false;
    }

    return static_cast<bool>(os);
}

inline bool deserializeSuspendSnapshot(std::istream& is, SuspendSnapshot& out) {
    constexpr std::uint32_t kMagic = 0x53585250u;
    constexpr std::uint32_t kVersion = 1u;
    constexpr std::int32_t kMaxDim = 256;
    constexpr std::uint32_t kMaxBuildings = 4096u;
    constexpr std::uint32_t kMaxFollowers = 8192u;

    std::uint32_t magic = 0;
    std::uint32_t version = 0;
    if (!detail::readPod(is, magic) || magic != kMagic) return false;
    if (!detail::readPod(is, version) || version != kVersion) return false;

    std::int32_t cx = 0;
    std::int32_t cy = 0;
    std::int32_t speedIdx = 1;
    std::uint8_t showPlat = 1;
    if (!detail::readPod(is, cx)) return false;
    if (!detail::readPod(is, cy)) return false;
    if (!detail::readPod(is, speedIdx)) return false;
    if (!detail::readPod(is, showPlat)) return false;

    std::int32_t w = 0;
    std::int32_t h = 0;
    std::int32_t wl = 0;
    if (!detail::readPod(is, w) || w <= 0 || w > kMaxDim) return false;
    if (!detail::readPod(is, h) || h <= 0 || h > kMaxDim) return false;
    if (!detail::readPod(is, wl)) return false;

    TerrainMap terrain(w, h, wl);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            std::uint8_t th = 0;
            std::uint8_t flags = 0;
            if (!detail::readPod(is, th)) return false;
            if (!detail::readPod(is, flags)) return false;
            terrain.setHeight(x, y, static_cast<int>(th));
            terrain.setLava(x, y, (flags & 1u) != 0);
            terrain.setFertile(x, y, (flags & 2u) != 0);
        }
    }

    float mana = 0.0f;
    std::uint8_t tribeModeRaw = 0;
    std::uint8_t selMiracleRaw = 0;
    std::uint8_t magnetActive = 0;
    std::int32_t magnetX = 0;
    std::int32_t magnetY = 0;
    std::uint32_t nextId = 1;
    std::uint32_t rngSeed = 1;

    if (!detail::readPod(is, mana)) return false;
    if (!detail::readPod(is, tribeModeRaw)) return false;
    if (!detail::readPod(is, selMiracleRaw)) return false;
    if (!detail::readPod(is, magnetActive)) return false;
    if (!detail::readPod(is, magnetX)) return false;
    if (!detail::readPod(is, magnetY)) return false;
    if (!detail::readPod(is, nextId)) return false;
    if (!detail::readPod(is, rngSeed)) return false;

    std::array<float, SettlementSim::kMiracleCount> cooldowns{};
    for (float& cd : cooldowns) {
        if (!detail::readPod(is, cd)) return false;
        if (cd < 0.0f) cd = 0.0f;
    }

    std::uint32_t bCount = 0;
    if (!detail::readPod(is, bCount) || bCount > kMaxBuildings) return false;
    std::vector<Building> buildings;
    buildings.reserve(bCount);
    for (std::uint32_t i = 0; i < bCount; ++i) {
        Building b{};
        std::int32_t bx = 0, by = 0, bpop = 1, bhp = 1, bshieldHp = 0;
        std::uint8_t btype = 0, bfac = 0, bArrow = 0, bCat = 0;
        if (!detail::readPod(is, b.id)) return false;
        if (!detail::readPod(is, bx)) return false;
        if (!detail::readPod(is, by)) return false;
        if (!detail::readPod(is, btype)) return false;
        if (!detail::readPod(is, bfac)) return false;
        if (!detail::readPod(is, bpop)) return false;
        if (!detail::readPod(is, bhp)) return false;
        if (!detail::readPod(is, b.growthProgress)) return false;
        if (!detail::readPod(is, bArrow)) return false;
        if (!detail::readPod(is, bCat)) return false;
        if (!detail::readPod(is, b.arrowTowerTimer)) return false;
        if (!detail::readPod(is, b.catapultTimer)) return false;
        if (!detail::readPod(is, b.shieldTimer)) return false;
        if (!detail::readPod(is, bshieldHp)) return false;

        b.x = std::clamp(static_cast<int>(bx), 0, w - 1);
        b.y = std::clamp(static_cast<int>(by), 0, h - 1);
        b.type = static_cast<BuildingType>(std::min<int>(btype, static_cast<int>(BuildingType::Castle)));
        b.faction = static_cast<Faction>(std::min<int>(bfac, static_cast<int>(Faction::Wild)));
        b.population = std::max(0, static_cast<int>(bpop));
        b.hp = std::max(0, static_cast<int>(bhp));
        b.hasArrowTower = (bArrow != 0);
        b.hasCatapult = (bCat != 0);
        b.shieldHp = std::max(0, static_cast<int>(bshieldHp));
        buildings.push_back(b);
    }

    std::uint32_t fCount = 0;
    if (!detail::readPod(is, fCount) || fCount > kMaxFollowers) return false;
    std::vector<Follower> followers;
    followers.reserve(fCount);
    for (std::uint32_t i = 0; i < fCount; ++i) {
        Follower f{};
        std::int32_t fx = 0, fy = 0, fhp = 1, fstr = 1, fshieldHp = 0;
        std::uint8_t ffac = 0, frole = 0, fwhistle = 0, fcharge = 0;
        if (!detail::readPod(is, f.id)) return false;
        if (!detail::readPod(is, fx)) return false;
        if (!detail::readPod(is, fy)) return false;
        if (!detail::readPod(is, ffac)) return false;
        if (!detail::readPod(is, frole)) return false;
        if (!detail::readPod(is, fhp)) return false;
        if (!detail::readPod(is, fstr)) return false;
        if (!detail::readPod(is, fwhistle)) return false;
        if (!detail::readPod(is, fcharge)) return false;
        if (!detail::readPod(is, f.moveTimer)) return false;
        if (!detail::readPod(is, f.actionTimer)) return false;
        if (!detail::readPod(is, f.shieldTimer)) return false;
        if (!detail::readPod(is, fshieldHp)) return false;
        if (!detail::readPod(is, f.speedTimer)) return false;
        if (!detail::readPod(is, f.rngState)) return false;

        f.x = std::clamp(static_cast<int>(fx), 0, w - 1);
        f.y = std::clamp(static_cast<int>(fy), 0, h - 1);
        f.faction = static_cast<Faction>(std::min<int>(ffac, static_cast<int>(Faction::Wild)));
        f.role = static_cast<FollowerRole>(std::min<int>(frole, static_cast<int>(FollowerRole::Knight)));
        f.hp = std::max(0, static_cast<int>(fhp));
        f.strength = std::max(1, static_cast<int>(fstr));
        f.whistled = (fwhistle != 0);
        f.charging = (fcharge != 0);
        f.shieldHp = std::max(0, static_cast<int>(fshieldHp));
        followers.push_back(f);
    }

    out.cursorX = std::clamp(static_cast<int>(cx), 0, w - 1);
    out.cursorY = std::clamp(static_cast<int>(cy), 0, h - 1);
    out.simSpeedIndex = std::clamp(static_cast<int>(speedIdx), 0, 3);
    out.showPlateaus = (showPlat != 0);
    out.terrain = std::move(terrain);

    PapalMagnet magnet{};
    magnet.active = (magnetActive != 0);
    magnet.x = std::clamp(static_cast<int>(magnetX), 0, w - 1);
    magnet.y = std::clamp(static_cast<int>(magnetY), 0, h - 1);

    const auto tribeMode = static_cast<TribeMode>(
        std::min<int>(tribeModeRaw, static_cast<int>(TribeMode::GoToMagnet)));
    const auto selMiracle = static_cast<MiracleType>(
        std::min<int>(selMiracleRaw, SettlementSim::kMiracleCount - 1));

    out.settlements.restoreSnapshotState(
        std::move(buildings),
        std::move(followers),
        magnet,
        tribeMode,
        selMiracle,
        cooldowns,
        mana,
        nextId,
        rngSeed);
    return true;
}

inline bool saveSnapshotToFile(const std::string& path, const SuspendSnapshot& snap) {
    if (path.empty()) return false;
    std::ofstream ofs(path, std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) return false;
    return serializeSuspendSnapshot(ofs, snap);
}

inline bool loadSnapshotFromFile(const std::string& path, SuspendSnapshot& out) {
    if (path.empty()) return false;
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs.is_open()) return false;
    return deserializeSuspendSnapshot(ifs, out);
}

} // namespace populous::xbox
