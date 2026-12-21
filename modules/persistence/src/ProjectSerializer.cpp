#include "td/persistence/ProjectSerializer.h"

#include <nlohmann/json.hpp>

#include "td/core/Diagnostic.h"

namespace td::persistence {

using json = nlohmann::json;
using td::core::Diagnostic;
using td::core::Result;
using namespace td::defs;

namespace {

struct ParseError {
    std::string path;
    std::string message;
};

const json& field(const json& obj, const char* key, const std::string& path) {
    if (!obj.is_object() || !obj.contains(key))
        throw ParseError{path + "." + key, std::string("field \"") + key + "\" is missing"};
    return obj.at(key);
}

std::string getString(const json& obj, const char* key, const std::string& path) {
    const json& v = field(obj, key, path);
    if (!v.is_string()) throw ParseError{path + "." + key, "must be a string"};
    return v.get<std::string>();
}

double getNumber(const json& obj, const char* key, const std::string& path) {
    const json& v = field(obj, key, path);
    if (!v.is_number()) throw ParseError{path + "." + key, "must be a number"};
    return v.get<double>();
}

int getInt(const json& obj, const char* key, const std::string& path) {
    const json& v = field(obj, key, path);
    if (!v.is_number_integer()) throw ParseError{path + "." + key, "must be an integer"};
    return v.get<int>();
}

const json& getArray(const json& obj, const char* key, const std::string& path) {
    const json& v = field(obj, key, path);
    if (!v.is_array()) throw ParseError{path + "." + key, "must be an array"};
    return v;
}

std::map<std::string, double> getNumberMap(const json& obj, const char* key, const std::string& path) {
    const json& v = field(obj, key, path);
    if (!v.is_object()) throw ParseError{path + "." + key, "must be an object"};
    std::map<std::string, double> out;
    for (auto it = v.begin(); it != v.end(); ++it) {
        if (!it.value().is_number()) throw ParseError{path + "." + key + "." + it.key(), "must be a number"};
        out[it.key()] = it.value().get<double>();
    }
    return out;
}

template <class Id>
Id parseId(const std::string& text, const std::string& path) {
    auto r = Id::tryParse(text);
    if (!r.isOk()) throw ParseError{path, r.error().message()};
    return r.value();
}

StructureType readStructure(const json& j, const std::string& path) {
    StructureId id = parseId<StructureId>(getString(j, "id", path), path + ".id");
    std::string kind = getString(j, "kind", path);
    int cost = getInt(j, "cost", path);
    std::string damageType = getString(j, "damageType", path);
    auto fire = parseId<td::core::MechanicId>(getString(j, "fireMechanic", path), path + ".fireMechanic");
    auto damage = parseId<td::core::MechanicId>(getString(j, "damageMechanic", path), path + ".damageMechanic");
    auto params = getNumberMap(j, "params", path);
    return StructureType(std::move(id), std::move(kind), cost, std::move(damageType), std::move(fire),
                         std::move(damage), std::move(params));
}

std::optional<DodgeSkill> readDodge(const json& j, const std::string& path) {
    if (!j.contains("dodge")) return std::nullopt;
    const json& d = j.at("dodge");
    const std::string dodgePath = path + ".dodge";
    if (!d.is_object()) throw ParseError{dodgePath, "must be an object"};
    DodgeSkill skill;
    skill.reactionRadius = getNumber(d, "reaction", dodgePath);
    skill.sidestep = getNumber(d, "distance", dodgePath);
    skill.cooldownSeconds = getNumber(d, "cooldown", dodgePath);
    return skill;
}

EnemyType readEnemy(const json& j, const std::string& path) {
    EnemyId id = parseId<EnemyId>(getString(j, "id", path), path + ".id");
    double maxHealth = getNumber(j, "maxHealth", path);
    double speed = getNumber(j, "speed", path);
    int reward = getInt(j, "reward", path);
    auto resistances = getNumberMap(j, "resistances", path);
    auto dodge = readDodge(j, path);
    const double damage = j.contains("damage") ? getNumber(j, "damage", path) : 5;
    return EnemyType(std::move(id), maxHealth, speed, reward, std::move(resistances), dodge, damage);
}

LevelDefinition readLevel(const json& j, const std::string& path) {
    LevelId id = parseId<LevelId>(getString(j, "id", path), path + ".id");
    std::string name = getString(j, "name", path);
    LevelDefinition level(std::move(id), std::move(name));
    level.width = getInt(j, "width", path);
    level.height = getInt(j, "height", path);
    level.startCoins = getInt(j, "startCoins", path);
    level.lives = getInt(j, "lives", path);

    const json& road = getArray(j, "road", path);
    for (std::size_t i = 0; i < road.size(); ++i) {
        const json& c = road[i];
        const std::string cellPath = path + ".road[" + std::to_string(i) + "]";
        if (!c.is_array() || c.size() != 2 || !c[0].is_number_integer() || !c[1].is_number_integer())
            throw ParseError{cellPath, "must be a pair of integers [q, r]"};
        level.road.emplace_back(c[0].get<int>(), c[1].get<int>());
    }

    const json& waves = getArray(j, "waves", path);
    for (std::size_t i = 0; i < waves.size(); ++i) {
        const std::string wavePath = path + ".waves[" + std::to_string(i) + "]";
        const json& w = waves[i];
        const double startAt = getNumber(w, "startAt", wavePath);
        EnemyId enemy = parseId<EnemyId>(getString(w, "enemy", wavePath), wavePath + ".enemy");
        const int count = getInt(w, "count", wavePath);
        const double interval = getNumber(w, "interval", wavePath);
        level.waves.emplace_back(startAt, std::move(enemy), count, interval);
    }

    if (j.contains("placed")) {
        const json& placed = getArray(j, "placed", path);
        for (std::size_t i = 0; i < placed.size(); ++i) {
            const std::string at = path + ".placed[" + std::to_string(i) + "]";
            StructureId type = parseId<StructureId>(getString(placed[i], "id", at), at + ".id");
            const int q = getInt(placed[i], "q", at);
            const int r = getInt(placed[i], "r", at);
            level.placed.push_back({std::move(type), td::core::HexCoord(q, r)});
        }
    }
    return level;
}

void check(const Result<void>& r) {
    if (!r.isOk()) throw ParseError{r.error().fieldPath(), r.error().message()};
}
}

std::string ProjectSerializer::toJson(const GameProject& project) {
    json root;
    root["name"] = project.name();

    root["structures"] = json::array();
    for (const auto& item : project.structures()) {
        const StructureType& s = item.second;
        json j;
        j["id"] = s.id().str();
        j["kind"] = s.kind();
        j["cost"] = s.getCost();
        j["damageType"] = s.damageType();
        j["fireMechanic"] = s.fireMechanicId().str();
        j["damageMechanic"] = s.damageMechanicId().str();
        j["params"] = s.params();
        root["structures"].push_back(j);
    }

    root["enemies"] = json::array();
    for (const auto& item : project.enemies()) {
        const EnemyType& e = item.second;
        json j;
        j["id"] = e.id().str();
        j["maxHealth"] = e.maxHealth();
        j["speed"] = e.speed();
        j["reward"] = e.reward();
        j["damage"] = e.attackDamage();
        j["resistances"] = e.resistances();
        if (e.dodge()) {
            j["dodge"]["reaction"] = e.dodge()->reactionRadius;
            j["dodge"]["distance"] = e.dodge()->sidestep;
            j["dodge"]["cooldown"] = e.dodge()->cooldownSeconds;
        }
        root["enemies"].push_back(j);
    }

    root["levels"] = json::array();
    for (const auto& item : project.levels()) {
        const LevelDefinition& l = item.second;
        json j;
        j["id"] = l.id.str();
        j["name"] = l.name;
        j["width"] = l.width;
        j["height"] = l.height;
        j["startCoins"] = l.startCoins;
        j["lives"] = l.lives;
        j["road"] = json::array();
        for (const auto& c : l.road) j["road"].push_back(json::array({c.q(), c.r()}));
        j["waves"] = json::array();
        for (const auto& w : l.waves)
            j["waves"].push_back({{"startAt", w.startAtSeconds},
                                  {"enemy", w.enemyId.str()},
                                  {"count", w.count},
                                  {"interval", w.intervalSeconds}});
        for (const auto& item : l.placed)
            j["placed"].push_back({{"id", item.structureId.str()}, {"q", item.cell.q()}, {"r", item.cell.r()}});
        root["levels"].push_back(j);
    }
    return root.dump(2) + "\n";
}

Result<GameProject> ProjectSerializer::parse(const std::string& text) {
    try {
        const json root = json::parse(text);
        const std::string rootPath;
        GameProject project(getString(root, "name", rootPath));

        const json& structures = getArray(root, "structures", rootPath);
        for (std::size_t i = 0; i < structures.size(); ++i)
            check(project.addStructure(readStructure(structures[i], "structures[" + std::to_string(i) + "]")));

        const json& enemies = getArray(root, "enemies", rootPath);
        for (std::size_t i = 0; i < enemies.size(); ++i)
            check(project.addEnemy(readEnemy(enemies[i], "enemies[" + std::to_string(i) + "]")));

        const json& levels = getArray(root, "levels", rootPath);
        for (std::size_t i = 0; i < levels.size(); ++i)
            check(project.addLevel(readLevel(levels[i], "levels[" + std::to_string(i) + "]")));

        return Result<GameProject>::success(std::move(project));
    } catch (const ParseError& e) {
        return Result<GameProject>::failure(Diagnostic::error("invalidProject", e.path, e.message));
    } catch (const json::exception& e) {
        return Result<GameProject>::failure(Diagnostic::error("invalidJson", "", e.what()));
    }
}
}
