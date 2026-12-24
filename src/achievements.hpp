#pragma once

#include <cctype>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace populous {

struct AchievementContext {
    int sculptCount = 0;
    int miraclesCast = 0;
    int volcanoesCast = 0;
    int castles = 0;
    int knights = 0;
};

struct AchievementDef {
    std::string id;
    std::string title;
    std::string description;
    bool (*predicate)(const AchievementContext&) = nullptr;
};

struct AchievementState {
    std::string id;
    bool unlocked = false;
    std::uint64_t unlockedAtEpochSec = 0;
};

class AchievementStore {
public:
    explicit AchievementStore(std::string filePath = {})
        : filePath_(std::move(filePath)) {
        initDefinitions();
    }

    const std::string& filePath() const noexcept { return filePath_; }
    void setFilePath(std::string path) { filePath_ = std::move(path); }

    const std::vector<AchievementDef>& definitions() const noexcept { return defs_; }
    const std::vector<AchievementState>& states() const noexcept { return states_; }

    int persistedSculptCount() const noexcept { return persistedSculpts_; }
    int persistedMiraclesCast() const noexcept { return persistedMiracles_; }
    int persistedVolcanoesCast() const noexcept { return persistedVolcanoes_; }

    bool isUnlocked(std::string_view id) const noexcept {
        for (const auto& s : states_) {
            if (s.id == id) return s.unlocked;
        }
        return false;
    }

    std::size_t unlockedCount() const noexcept {
        std::size_t count = 0;
        for (const auto& s : states_) {
            if (s.unlocked) ++count;
        }
        return count;
    }

    std::size_t totalCount() const noexcept { return defs_.size(); }

    std::vector<AchievementDef> evaluate(
        const AchievementContext& ctx,
        std::uint64_t nowEpochSec = 0) {
        if (nowEpochSec == 0) {
            const std::time_t t = std::time(nullptr);
            nowEpochSec = t > 0 ? static_cast<std::uint64_t>(t) : 1;
        }

        if (ctx.sculptCount > persistedSculpts_) persistedSculpts_ = ctx.sculptCount;
        if (ctx.miraclesCast > persistedMiracles_) persistedMiracles_ = ctx.miraclesCast;
        if (ctx.volcanoesCast > persistedVolcanoes_) persistedVolcanoes_ = ctx.volcanoesCast;

        std::vector<AchievementDef> newlyUnlocked;
        for (std::size_t i = 0; i < defs_.size(); ++i) {
            if (states_[i].unlocked) continue;
            if (defs_[i].predicate && defs_[i].predicate(ctx)) {
                states_[i].unlocked = true;
                states_[i].unlockedAtEpochSec = nowEpochSec;
                newlyUnlocked.push_back(defs_[i]);
            }
        }
        return newlyUnlocked;
    }

    std::string toJson() const {
        std::ostringstream out;
        out << "{\n";
        out << "  \"version\": 1,\n";
        out << "  \"stats\": {\n";
        out << "    \"sculptCount\": " << persistedSculpts_ << ",\n";
        out << "    \"miraclesCast\": " << persistedMiracles_ << ",\n";
        out << "    \"volcanoesCast\": " << persistedVolcanoes_ << "\n";
        out << "  },\n";
        out << "  \"unlocked\": {";
        bool first = true;
        for (const auto& s : states_) {
            if (!s.unlocked) continue;
            if (!first) out << ",";
            out << "\n    \"" << escapeJson(s.id) << "\": " << s.unlockedAtEpochSec;
            first = false;
        }
        if (!first) out << "\n  ";
        out << "}\n";
        out << "}\n";
        return out.str();
    }

    bool fromJson(std::string_view json) {
        std::size_t pos = 0;
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] != '{') return false;
        ++pos;

        int parsedSculpts = persistedSculpts_;
        int parsedMiracles = persistedMiracles_;
        int parsedVolcanoes = persistedVolcanoes_;
        std::vector<AchievementState> parsedStates = states_;

        while (pos < json.size()) {
            skipWs(json, pos);
            if (pos < json.size() && json[pos] == '}') {
                ++pos;
                persistedSculpts_ = parsedSculpts;
                persistedMiracles_ = parsedMiracles;
                persistedVolcanoes_ = parsedVolcanoes;
                states_ = std::move(parsedStates);
                return true;
            }
            std::string key;
            if (!parseString(json, pos, key)) return false;
            skipWs(json, pos);
            if (pos >= json.size() || json[pos] != ':') return false;
            ++pos;
            skipWs(json, pos);

            if (key == "stats") {
                if (!parseStatsObject(json, pos, parsedSculpts, parsedMiracles, parsedVolcanoes)) {
                    return false;
                }
            } else if (key == "unlocked") {
                if (!parseUnlockedObject(json, pos, parsedStates)) {
                    return false;
                }
            } else {
                if (!skipValue(json, pos)) return false;
            }

            skipWs(json, pos);
            if (pos < json.size() && json[pos] == ',') {
                ++pos;
            }
        }
        return false;
    }

    bool load() {
        if (filePath_.empty()) return false;
        std::ifstream in(filePath_, std::ios::in | std::ios::binary);
        if (!in.is_open()) return false;
        std::ostringstream buf;
        buf << in.rdbuf();
        return fromJson(buf.str());
    }

    bool save() const {
        if (filePath_.empty()) return false;
        std::ofstream out(filePath_, std::ios::out | std::ios::binary | std::ios::trunc);
        if (!out.is_open()) return false;
        const std::string payload = toJson();
        out.write(payload.data(), static_cast<std::streamsize>(payload.size()));
        return out.good();
    }

private:
    void initDefinitions() {
        defs_ = {
            {
                "world_shaper",
                "World Shaper",
                "Sculpt terrain 10 times",
                [](const AchievementContext& ctx) { return ctx.sculptCount >= 10; }
            },
            {
                "first_castle",
                "Lord of the Keep",
                "Build a stone Castle",
                [](const AchievementContext& ctx) { return ctx.castles >= 1; }
            },
            {
                "knight_commander",
                "Paladin's Oath",
                "Promote a follower to Knight",
                [](const AchievementContext& ctx) { return ctx.knights >= 1; }
            },
            {
                "volcano_architect",
                "Volcano Architect",
                "Unleash a Volcano eruption",
                [](const AchievementContext& ctx) { return ctx.volcanoesCast >= 1; }
            },
            {
                "miracle_worker",
                "Voice of the Gods",
                "Cast 3 miracles",
                [](const AchievementContext& ctx) { return ctx.miraclesCast >= 3; }
            }
        };
        states_.clear();
        states_.reserve(defs_.size());
        for (const auto& d : defs_) {
            states_.push_back(AchievementState{d.id, false, 0});
        }
    }

    static std::string escapeJson(std::string_view s) {
        std::string out;
        out.reserve(s.size());
        for (char c : s) {
            switch (c) {
                case '"': out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default: out += c; break;
            }
        }
        return out;
    }

    static void skipWs(std::string_view s, std::size_t& pos) {
        while (pos < s.size() && std::isspace(static_cast<unsigned char>(s[pos]))) {
            ++pos;
        }
    }

    static bool parseString(std::string_view s, std::size_t& pos, std::string& out) {
        skipWs(s, pos);
        if (pos >= s.size() || s[pos] != '"') return false;
        ++pos;
        out.clear();
        while (pos < s.size()) {
            char c = s[pos++];
            if (c == '"') return true;
            if (c == '\\') {
                if (pos >= s.size()) return false;
                char esc = s[pos++];
                switch (esc) {
                    case '"': out += '"'; break;
                    case '\\': out += '\\'; break;
                    case '/': out += '/'; break;
                    case 'n': out += '\n'; break;
                    case 'r': out += '\r'; break;
                    case 't': out += '\t'; break;
                    default: out += esc; break;
                }
            } else {
                out += c;
            }
        }
        return false;
    }

    static bool parseUInt64(std::string_view s, std::size_t& pos, std::uint64_t& out) {
        skipWs(s, pos);
        if (pos >= s.size() || !std::isdigit(static_cast<unsigned char>(s[pos]))) return false;
        std::uint64_t val = 0;
        while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) {
            val = val * 10 + static_cast<std::uint64_t>(s[pos] - '0');
            ++pos;
        }
        out = val;
        return true;
    }

    static bool skipValue(std::string_view s, std::size_t& pos) {
        skipWs(s, pos);
        if (pos >= s.size()) return false;
        const char c = s[pos];
        if (c == '"') {
            std::string dummy;
            return parseString(s, pos, dummy);
        }
        if (c == '{') {
            ++pos;
            while (pos < s.size()) {
                skipWs(s, pos);
                if (pos < s.size() && s[pos] == '}') { ++pos; return true; }
                std::string k;
                if (!parseString(s, pos, k)) return false;
                skipWs(s, pos);
                if (pos >= s.size() || s[pos] != ':') return false;
                ++pos;
                if (!skipValue(s, pos)) return false;
                skipWs(s, pos);
                if (pos < s.size() && s[pos] == ',') ++pos;
            }
            return false;
        }
        if (c == '[') {
            ++pos;
            while (pos < s.size()) {
                skipWs(s, pos);
                if (pos < s.size() && s[pos] == ']') { ++pos; return true; }
                if (!skipValue(s, pos)) return false;
                skipWs(s, pos);
                if (pos < s.size() && s[pos] == ',') ++pos;
            }
            return false;
        }
        while (pos < s.size()) {
            const char ch = s[pos];
            if (ch == ',' || ch == '}' || ch == ']' || std::isspace(static_cast<unsigned char>(ch))) {
                return true;
            }
            ++pos;
        }
        return true;
    }

    static bool parseStatsObject(
        std::string_view s, std::size_t& pos,
        int& sculpts, int& miracles, int& volcanoes) {
        skipWs(s, pos);
        if (pos >= s.size() || s[pos] != '{') return false;
        ++pos;
        while (pos < s.size()) {
            skipWs(s, pos);
            if (pos < s.size() && s[pos] == '}') { ++pos; return true; }
            std::string key;
            if (!parseString(s, pos, key)) return false;
            skipWs(s, pos);
            if (pos >= s.size() || s[pos] != ':') return false;
            ++pos;
            std::uint64_t val = 0;
            if (key == "sculptCount" || key == "miraclesCast" || key == "volcanoesCast") {
                if (!parseUInt64(s, pos, val)) return false;
                if (key == "sculptCount") sculpts = static_cast<int>(val);
                else if (key == "miraclesCast") miracles = static_cast<int>(val);
                else volcanoes = static_cast<int>(val);
            } else {
                if (!skipValue(s, pos)) return false;
            }
            skipWs(s, pos);
            if (pos < s.size() && s[pos] == ',') ++pos;
        }
        return false;
    }

    static bool parseUnlockedObject(
        std::string_view s, std::size_t& pos,
        std::vector<AchievementState>& states) {
        skipWs(s, pos);
        if (pos >= s.size() || s[pos] != '{') return false;
        ++pos;
        while (pos < s.size()) {
            skipWs(s, pos);
            if (pos < s.size() && s[pos] == '}') { ++pos; return true; }
            std::string id;
            if (!parseString(s, pos, id)) return false;
            skipWs(s, pos);
            if (pos >= s.size() || s[pos] != ':') return false;
            ++pos;
            skipWs(s, pos);
            std::uint64_t ts = 0;
            if (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) {
                if (!parseUInt64(s, pos, ts)) return false;
                for (auto& st : states) {
                    if (st.id == id) {
                        st.unlocked = true;
                        st.unlockedAtEpochSec = ts;
                        break;
                    }
                }
            } else if (!skipValue(s, pos)) {
                return false;
            }
            skipWs(s, pos);
            if (pos < s.size() && s[pos] == ',') ++pos;
        }
        return false;
    }

    std::string filePath_;
    std::vector<AchievementDef> defs_;
    std::vector<AchievementState> states_;
    int persistedSculpts_ = 0;
    int persistedMiracles_ = 0;
    int persistedVolcanoes_ = 0;
};

} // namespace populous
