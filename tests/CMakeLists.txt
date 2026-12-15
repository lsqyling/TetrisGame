find_package(Qt6 6.8 REQUIRED COMPONENTS Test)

add_executable(tetris_tests test_tetris.cpp)
target_link_libraries(tetris_tests PRIVATE tetris_rules Qt6::Test)
add_test(NAME tetris_rules_and_synth COMMAND tetris_tests)

add_executable(tetris_engine_tests
    test_engine.cpp
    ${CMAKE_SOURCE_DIR}/src/GameEngine.cpp
    ${CMAKE_SOURCE_DIR}/src/GameEngine.h
)
target_include_directories(tetris_engine_tests PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tetris_engine_tests PRIVATE tetris_rules Qt6::Core Qt6::Test)
add_test(NAME tetris_qml_bridge COMMAND tetris_engine_tests)
set_tests_properties(tetris_qml_bridge PROPERTIES TIMEOUT 30)

add_executable(tetris_benchmark benchmark_tetris.cpp)
target_link_libraries(tetris_benchmark PRIVATE tetris_rules Qt6::Core)
add_test(NAME tetris_core_benchmark COMMAND tetris_benchmark)
set_tests_properties(tetris_core_benchmark PROPERTIES
    LABELS "benchmark"
    TIMEOUT 120
)

# The tests link Qt's shared libraries directly (no windeployqt for test
# executables), so prepend Qt's bin directory to each test's PATH at run time.
# This makes a plain `ctest --test-dir out/build -C Release` work from a fresh
# configure without editing the caller's environment.
set_tests_properties(
    tetris_rules_and_synth
    tetris_qml_bridge
    tetris_core_benchmark
    PROPERTIES ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
)
