set(TD_GODOT_CPP_DIR "" CACHE PATH "Existing godot-cpp checkout (optional, avoids a download)")

if(TD_GODOT_CPP_DIR)
    add_subdirectory(${TD_GODOT_CPP_DIR} ${CMAKE_BINARY_DIR}/godot-cpp EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(godot-cpp
        GIT_REPOSITORY https://github.com/godotengine/godot-cpp.git
        GIT_TAG        godot-4.3-stable
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(godot-cpp)
endif()

add_library(td_godot SHARED
    src/register_types.cpp
    src/TdGame.cpp)

target_link_libraries(td_godot PRIVATE td::api godot::cpp)
target_compile_features(td_godot PRIVATE cxx_std_17)

set_target_properties(td_godot PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/project/bin
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/project/bin
    PREFIX "")

if(MINGW)
    target_link_options(td_godot PRIVATE -static -static-libgcc -static-libstdc++)
endif()
