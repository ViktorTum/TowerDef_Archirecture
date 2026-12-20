#include <catch2/catch_test_macros.hpp>

#include "td/mechanics/HitscanFire.h"
#include "td/mechanics/MechanicRegistry.h"
#include "td/mechanics/ProjectileFire.h"
#include "td/mechanics/SingleTargetDamage.h"

using namespace td::mechanics;
using td::core::MechanicId;

namespace {
MechanicId mech(const char* s) { return MechanicId::tryParse(s).value(); }
}

TEST_CASE("SingleTargetDamage applies resistance", "[mechanics]") {
    const SingleTargetDamage d;
    CHECK(d.computeDamage(10, 0) == 10);
    CHECK(d.computeDamage(10, 0.25) == 7.5);
    CHECK(d.computeDamage(10, 1) == 0);
}

TEST_CASE("SingleTargetDamage clamps nonsense input", "[mechanics]") {
    const SingleTargetDamage d;
    CHECK(d.computeDamage(-5, 0) == 0);
    CHECK(d.computeDamage(10, 2) == 0);
    CHECK(d.computeDamage(10, -1) == 10);
}

TEST_CASE("built-in mechanics report id and kind", "[mechanics]") {
    CHECK(SingleTargetDamage().getId() == mech("single_target_damage"));
    CHECK(SingleTargetDamage().getKind() == "damage");
    CHECK(HitscanFire().getId() == mech("hitscan_fire"));
    CHECK(HitscanFire().getKind() == "fire");
    CHECK(ProjectileFire().getId() == mech("projectile_fire"));
    CHECK(ProjectileFire().getKind() == "fire");
}

TEST_CASE("withBuiltIns knows the shipped mechanics", "[mechanics]") {
    const MechanicRegistry r = MechanicRegistry::withBuiltIns();
    CHECK(r.exists(mech("hitscan_fire")));
    CHECK(r.exists(mech("projectile_fire")));
    CHECK(r.exists(mech("single_target_damage")));
    CHECK_FALSE(r.exists(mech("laser")));
    CHECK(r.ids().size() == 3);
    auto found = r.find(mech("projectile_fire"));
    REQUIRE(found.isOk());
    CHECK(found.value()->getKind() == "fire");
}

TEST_CASE("registry rejects a duplicate and a null mechanic", "[mechanics]") {
    MechanicRegistry r = MechanicRegistry::withBuiltIns();
    const auto dup = r.registerMechanic(std::make_shared<HitscanFire>());
    REQUIRE_FALSE(dup.isOk());
    CHECK(dup.error().code() == "duplicateId");
    CHECK(r.registerMechanic(nullptr).error().code() == "nullMechanic");
}

TEST_CASE("registry find reports an unknown id", "[mechanics]") {
    const MechanicRegistry r = MechanicRegistry::withBuiltIns();
    REQUIRE(r.find(mech("hitscan_fire")).isOk());
    const auto missing = r.find(mech("laser"));
    REQUIRE_FALSE(missing.isOk());
    CHECK(missing.error().code() == "unknownMechanic");
}

TEST_CASE("findDamage returns only damage mechanics", "[mechanics]") {
    const MechanicRegistry r = MechanicRegistry::withBuiltIns();
    CHECK(r.findDamage(mech("single_target_damage")) != nullptr);
    CHECK(r.findDamage(mech("hitscan_fire")) == nullptr);
    CHECK(r.findDamage(mech("laser")) == nullptr);
}

namespace {
class Doubler : public IDamageMechanic {
public:
    MechanicId getId() const override { return mech("double_damage"); }
    std::string getKind() const override { return "damage"; }
    td::core::Scalar computeDamage(td::core::Scalar base, td::core::Scalar) const override { return base * 2; }
};
}

TEST_CASE("a new mechanic can be added without touching the engine", "[mechanics]") {
    MechanicRegistry r = MechanicRegistry::withBuiltIns();
    REQUIRE(r.registerMechanic(std::make_shared<Doubler>()).isOk());
    const auto found = r.findDamage(mech("double_damage"));
    REQUIRE(found != nullptr);
    CHECK(found->computeDamage(4, 0) == 8);
}
