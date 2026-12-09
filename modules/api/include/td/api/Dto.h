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
};

struct EnemyDef {
    std::string id;
    double health = 0;
    double speed = 0;
    int reward = 0;
};

struct WaveDef {
    std::string enemy;
    int count = 0;
    double interval = 0;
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
};

struct LevelInfo {
    std::string name;
    int cells = 0;
    int roadLength = 0;
    int structures = 0;
    int enemies = 0;
    int waves = 0;
};

struct Snapshot {
    long long tick = 0;
};

}  // namespace td::api
