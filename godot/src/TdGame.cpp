#include "TdGame.h"

#include <cmath>
#include <exception>

#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/vector2i.hpp>

using namespace godot;

namespace td_godot {

namespace {

String toGodot(const std::string& s) { return String::utf8(s.c_str()); }
std::string fromGodot(const String& s) { return std::string(s.utf8().get_data()); }

template <typename F>
void guarded(const char* where, F&& body) {
    try {
        body();
    } catch (const std::exception& e) {
        UtilityFunctions::push_error(String("TdGame.") + where + ": " + e.what());
    } catch (...) {
        UtilityFunctions::push_error(String("TdGame.") + where + ": unknown error");
    }
}

bool isNumber(const Variant& v) { return v.get_type() == Variant::FLOAT || v.get_type() == Variant::INT; }

struct Reader {
    Array errors;

    void bad(const String& path, const String& what) { errors.push_back(path + String(": ") + what); }

    Dictionary dict(const Dictionary& d, const char* key, const String& path) {
        const String full = path + String(key);
        if (!d.has(key) || d[key].get_type() != Variant::DICTIONARY) {
            bad(full, "missing or not an object");
            return Dictionary();
        }
        return d[key];
    }
    Array array(const Dictionary& d, const char* key, const String& path) {
        const String full = path + String(key);
        if (!d.has(key) || d[key].get_type() != Variant::ARRAY) {
            bad(full, "missing or not a list");
            return Array();
        }
        return d[key];
    }
    double num(const Dictionary& d, const char* key, const String& path) {
        if (!d.has(key) || !isNumber(d[key])) {
            bad(path + String(key), "missing or not a number");
            return 0;
        }
        const double v = d[key];
        if (!std::isfinite(v)) {
            bad(path + String(key), "not a finite number");
            return 0;
        }
        return v;
    }
    int whole(const Dictionary& d, const char* key, const String& path) {
        const double v = num(d, key, path);
        if (v != std::floor(v) || std::fabs(v) > 1e9) {
            bad(path + String(key), "must be a whole number");
            return 0;
        }
        return static_cast<int>(v);
    }
    std::string text(const Dictionary& d, const char* key, const String& path) {
        if (!d.has(key) || d[key].get_type() != Variant::STRING) {
            bad(path + String(key), "missing or not a text");
            return "";
        }
        return fromGodot(d[key]);
    }
};
}

TdGame::TdGame() : session_(std::make_unique<td::api::GameSession>()) {}

void TdGame::_bind_methods() {
    ClassDB::bind_method(D_METHOD("load_level", "level"), &TdGame::load_level);
    ClassDB::bind_method(D_METHOD("get_info"), &TdGame::get_info);
    ClassDB::bind_method(D_METHOD("build", "structure_id", "q", "r"), &TdGame::build);
    ClassDB::bind_method(D_METHOD("update", "delta"), &TdGame::update);
    ClassDB::bind_method(D_METHOD("tick"), &TdGame::tick);
    ClassDB::bind_method(D_METHOD("get_snapshot"), &TdGame::get_snapshot);
}

Array TdGame::load_level(const Dictionary& level) {
    Array problems;
    guarded("load_level", [&] {
        Reader rd;
        td::api::LevelConfig cfg;
        cfg.name = level.has("name") && level["name"].get_type() == Variant::STRING ? fromGodot(level["name"]) : "level";

        const Dictionary map = rd.dict(level, "map", "");
        cfg.width = rd.whole(map, "width", "map.");
        cfg.height = rd.whole(map, "height", "map.");
        const Array road = rd.array(map, "road", "map.");
        for (int i = 0; i < road.size(); ++i) {
            const Variant cell = road[i];
            const String at = String("map.road[") + String::num_int64(i) + "]";
            if (cell.get_type() != Variant::ARRAY || Array(cell).size() != 2 || !isNumber(Array(cell)[0]) ||
                !isNumber(Array(cell)[1])) {
                rd.bad(at, "must be a pair [q, r]");
                continue;
            }
            const Array pair = cell;
            cfg.road.push_back({static_cast<int>(double(pair[0])), static_cast<int>(double(pair[1]))});
        }

        const Dictionary economy = rd.dict(level, "economy", "");
        cfg.startCoins = rd.whole(economy, "startCoins", "economy.");
        cfg.goalHealth = rd.whole(economy, "goalHealth", "economy.");

        const Dictionary structures = rd.dict(level, "structures", "");
        const Array structureIds = structures.keys();
        for (int i = 0; i < structureIds.size(); ++i) {
            const String id = structureIds[i];
            const String at = "structures." + id + ".";
            const Dictionary d = rd.dict(structures, id.utf8().get_data(), "structures.");
            td::api::StructureDef def;
            def.id = fromGodot(id);
            def.cost = rd.whole(d, "cost", at);
            if (d.has("kind")) def.kind = rd.text(d, "kind", at);
            if (def.kind == "barricade") {
                def.hp = rd.num(d, "hp", at);
                if (d.has("unitHp")) {
                    def.unitHp = rd.num(d, "unitHp", at);
                    def.unitDamage = rd.num(d, "unitDamage", at);
                }
            } else if (def.kind == "spawner") {
                def.hp = rd.num(d, "hp", at);
                def.unitHp = rd.num(d, "unitHp", at);
                def.unitDamage = rd.num(d, "unitDamage", at);
                def.unitCount = rd.whole(d, "unitCount", at);
                def.spawnInterval = rd.num(d, "spawnInterval", at);
            } else {
                def.range = rd.num(d, "range", at);
                def.damage = rd.num(d, "damage", at);
                def.interval = rd.num(d, "interval", at);
                if (d.has("projectileSpeed")) def.projectileSpeed = rd.num(d, "projectileSpeed", at);
                if (d.has("splashRadius")) def.splashRadius = rd.num(d, "splashRadius", at);
            }
            cfg.structures.push_back(def);
        }

        const Dictionary enemies = rd.dict(level, "enemies", "");
        const Array enemyIds = enemies.keys();
        for (int i = 0; i < enemyIds.size(); ++i) {
            const String id = enemyIds[i];
            const String at = "enemies." + id + ".";
            const Dictionary d = rd.dict(enemies, id.utf8().get_data(), "enemies.");
            td::api::EnemyDef def;
            def.id = fromGodot(id);
            def.health = rd.num(d, "health", at);
            def.speed = rd.num(d, "speed", at);
            def.reward = rd.whole(d, "reward", at);
            if (d.has("damage")) def.damage = rd.num(d, "damage", at);
            if (d.has("dodge")) {
                const Dictionary dodge = rd.dict(d, "dodge", at);
                const String dodgeAt = at + String("dodge.");
                def.canDodge = true;
                def.dodgeReaction = rd.num(dodge, "reaction", dodgeAt);
                def.dodgeDistance = rd.num(dodge, "distance", dodgeAt);
                def.dodgeCooldown = rd.num(dodge, "cooldown", dodgeAt);
            }
            cfg.enemies.push_back(def);
        }

        const Array waves = rd.array(level, "waves", "");
        for (int i = 0; i < waves.size(); ++i) {
            const String at = String("waves[") + String::num_int64(i) + "].";
            if (waves[i].get_type() != Variant::DICTIONARY) {
                rd.bad(at, "must be an object");
                continue;
            }
            const Dictionary d = waves[i];
            td::api::WaveDef w;
            w.enemy = rd.text(d, "enemy", at);
            w.count = rd.whole(d, "count", at);
            w.interval = rd.num(d, "interval", at);
            if (d.has("delay")) w.startAt = rd.num(d, "delay", at);
            cfg.waves.push_back(w);
        }

        if (level.has("placed")) {
            const Array placed = rd.array(level, "placed", "");
            for (int i = 0; i < placed.size(); ++i) {
                const String at = String("placed[") + String::num_int64(i) + "].";
                if (placed[i].get_type() != Variant::DICTIONARY) {
                    rd.bad(at, "must be an object");
                    continue;
                }
                const Dictionary d = placed[i];
                td::api::PlacedDef item;
                item.id = rd.text(d, "id", at);
                item.q = rd.whole(d, "q", at);
                item.r = rd.whole(d, "r", at);
                cfg.placed.push_back(item);
            }
        }

        if (!rd.errors.is_empty()) {
            problems = rd.errors;
            return;
        }
        for (const std::string& p : session_->loadLevel(cfg)) problems.push_back(toGodot(p));
    });
    return problems;
}

Dictionary TdGame::get_info() const {
    Dictionary out;
    guarded("get_info", [&] {
        const td::api::LevelInfo i = session_->levelInfo();
        out["name"] = toGodot(i.name);
        out["cells"] = i.cells;
        out["road_length"] = i.roadLength;
        out["structures"] = i.structures;
        out["enemies"] = i.enemies;
        out["waves"] = i.waves;
        out["start_coins"] = i.startCoins;
        out["goal_health"] = i.goalHealth;

        Array mapCells;
        for (const td::api::CellView& c : i.mapCells) mapCells.push_back(Vector2i(c.q, c.r));
        out["map_cells"] = mapCells;
        Array road;
        for (const td::api::CellView& c : i.road) road.push_back(Vector2i(c.q, c.r));
        out["road"] = road;

        Array defs;
        for (const td::api::StructureDef& s : i.structureDefs) {
            Dictionary d;
            d["id"] = toGodot(s.id);
            d["cost"] = s.cost;
            d["range"] = s.range;
            d["projectile_speed"] = s.projectileSpeed;
            d["kind"] = toGodot(s.kind);
            d["splash_radius"] = s.splashRadius;
            defs.push_back(d);
        }
        out["structure_defs"] = defs;

        Array enemyDefs;
        for (const td::api::EnemyDef& e : i.enemyDefs) {
            Dictionary d;
            d["id"] = toGodot(e.id);
            d["health"] = e.health;
            d["speed"] = e.speed;
            d["can_dodge"] = e.canDodge;
            enemyDefs.push_back(d);
        }
        out["enemy_defs"] = enemyDefs;
    });
    return out;
}

String TdGame::build(const String& structure_id, int q, int r) {
    String problem;
    guarded("build", [&] { problem = toGodot(session_->build(fromGodot(structure_id), q, r)); });
    return problem;
}

void TdGame::update(double delta) {
    guarded("update", [&] { session_->update(delta); });
}

void TdGame::tick() {
    guarded("tick", [&] { session_->tick(); });
}

Dictionary TdGame::get_snapshot() const {
    Dictionary out;
    guarded("get_snapshot", [&] {
        const td::api::Snapshot s = session_->snapshot();
        out["tick"] = static_cast<int64_t>(s.tick);
        out["coins"] = s.coins;
        out["lives"] = s.lives;
        out["outcome"] = toGodot(s.outcome);

        Array enemies;
        for (const td::api::EnemyView& e : s.enemies) {
            Dictionary d;
            d["id"] = e.id;
            d["type"] = toGodot(e.type);
            d["x"] = e.x;
            d["y"] = e.y;
            d["health"] = e.health;
            d["max_health"] = e.maxHealth;
            d["angle"] = e.angle;
            d["dodging"] = e.dodging;
            enemies.push_back(d);
        }
        out["enemies"] = enemies;

        Array structures;
        for (const td::api::StructureView& v : s.structures) {
            Dictionary d;
            d["id"] = v.id;
            d["type"] = toGodot(v.type);
            d["q"] = v.q;
            d["r"] = v.r;
            d["x"] = v.x;
            d["y"] = v.y;
            d["angle"] = v.angle;
            d["health"] = v.health;
            d["max_health"] = v.maxHealth;
            structures.push_back(d);
        }
        out["structures"] = structures;

        Array projectiles;
        for (const td::api::ProjectileView& p : s.projectiles) {
            Dictionary d;
            d["id"] = p.id;
            d["type"] = toGodot(p.type);
            d["x"] = p.x;
            d["y"] = p.y;
            d["angle"] = p.angle;
            projectiles.push_back(d);
        }
        out["projectiles"] = projectiles;

        Array units;
        for (const td::api::UnitView& u : s.units) {
            Dictionary d;
            d["id"] = u.id;
            d["type"] = toGodot(u.type);
            d["x"] = u.x;
            d["y"] = u.y;
            d["health"] = u.health;
            d["max_health"] = u.maxHealth;
            units.push_back(d);
        }
        out["units"] = units;

        Array messages;
        for (const std::string& m : s.messages) messages.push_back(toGodot(m));
        out["messages"] = messages;
    });
    return out;
}
}
