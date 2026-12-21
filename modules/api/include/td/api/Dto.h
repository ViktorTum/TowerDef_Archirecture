#pragma once
#include <string>
#include <vector>

namespace td::api {

struct CellView {
    int q = 0;
    int r = 0;
};

struct StructureDef {
    std::string id;
    int cost = 0;
    double range = 0;
    double damage = 0;
    double interval = 0;
    double projectileSpeed = 0;
    std::string kind = "tower";
    double splashRadius = 0;
    double hp = 0;
    double unitHp = 0;
    double unitDamage = 0;
    double spawnInterval = 0;
    int unitCount = 0;
};

struct EnemyDef {
    std::string id;
    double health = 0;
    double speed = 0;
    int reward = 0;
    bool canDodge = false;
    double dodgeReaction = 0;
    double dodgeDistance = 0;
    double dodgeCooldown = 0;
    double damage = 5;
};

struct PlacedDef {
    std::string id;
    int q = 0;
    int r = 0;
};

struct WaveDef {
    std::string enemy;
    int count = 0;
    double interval = 0;
    double startAt = 0;
};

struct LevelConfig {
    std::string name = "level";
    int width = 0;
    int height = 0;
    std::vector<CellView> road;
    int startCoins = 0;
    int goalHealth = 0;
    std::vector<StructureDef> structures;
    std::vector<EnemyDef> enemies;
    std::vector<WaveDef> waves;
    std::vector<PlacedDef> placed;
};

struct LevelInfo {
    std::string name;
    int cells = 0;
    int roadLength = 0;
    int structures = 0;
    int enemies = 0;
    int waves = 0;
    int startCoins = 0;
    int goalHealth = 0;
    std::vector<CellView> mapCells;
    std::vector<CellView> road;
    std::vector<StructureDef> structureDefs;
    std::vector<EnemyDef> enemyDefs;
};

struct EnemyView {
    int id = 0;
    std::string type;
    double x = 0;
    double y = 0;
    double health = 0;
    double maxHealth = 0;
    double angle = 0;
    bool dodging = false;
};

struct StructureView {
    int id = 0;
    std::string type;
    int q = 0;
    int r = 0;
    double x = 0;
    double y = 0;
    double angle = 0;
    double health = 0;
    double maxHealth = 0;
};

struct UnitView {
    int id = 0;
    std::string type;
    double x = 0;
    double y = 0;
    double health = 0;
    double maxHealth = 0;
};

struct ProjectileView {
    int id = 0;
    std::string type;
    double x = 0;
    double y = 0;
    double angle = 0;
};

struct Snapshot {
    long long tick = 0;
    int coins = 0;
    int lives = 0;
    std::string outcome = "running";
    std::vector<EnemyView> enemies;
    std::vector<StructureView> structures;
    std::vector<ProjectileView> projectiles;
    std::vector<UnitView> units;

    std::vector<std::string> messages;
};
}
