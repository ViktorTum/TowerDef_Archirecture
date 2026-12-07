#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>

#include "TdGame.h"

using namespace godot;

static void initialize_td_module(ModuleInitializationLevel level) {
    if (level != MODULE_INITIALIZATION_LEVEL_SCENE) return;
    GDREGISTER_CLASS(td_godot::TdGame);
}

static void uninitialize_td_module(ModuleInitializationLevel level) {
    if (level != MODULE_INITIALIZATION_LEVEL_SCENE) return;
}

extern "C" {
GDExtensionBool GDE_EXPORT td_godot_init(GDExtensionInterfaceGetProcAddress get_proc_address,
                                         const GDExtensionClassLibraryPtr library,
                                         GDExtensionInitialization* initialization) {
    GDExtensionBinding::InitObject init_object(get_proc_address, library, initialization);
    init_object.register_initializer(initialize_td_module);
    init_object.register_terminator(uninitialize_td_module);
    init_object.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);
    return init_object.init();
}
}
