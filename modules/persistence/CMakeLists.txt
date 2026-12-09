include(TdJson)

td_add_module(persistence
    SOURCES
        src/LocalFileSystem.cpp
        src/InMemoryFileSystem.cpp
        src/ProjectSerializer.cpp
        src/ProjectRepository.cpp
    DEPENDS
        td::defs
    TESTS
        tests/test_persistence.cpp
)
target_link_libraries(td_persistence PRIVATE nlohmann_json::nlohmann_json)
