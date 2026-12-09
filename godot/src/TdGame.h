#pragma once
#include <memory>

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include "td/api/GameSession.h"

namespace td_godot {

class TdGame : public godot::RefCounted {
    GDCLASS(TdGame, godot::RefCounted)

public:
    TdGame();

    godot::Array load_level(const godot::Dictionary& level);
    godot::Dictionary get_info() const;
    void tick();
    godot::Dictionary get_snapshot() const;

protected:
    static void _bind_methods();

private:
    std::unique_ptr<td::api::GameSession> session_;
};

}  // namespace td_godot
