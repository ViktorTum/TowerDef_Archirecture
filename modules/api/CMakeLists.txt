td_add_module(api
    SOURCES
        src/GameSession.cpp
    DEPENDS
        td::core
    TESTS
        tests/test_session.cpp
)
