cmake_minimum_required(VERSION 3.25)

project(TetrisGame VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Export compile_commands.json in the build directory for clangd/Neovim.
# Supported by the Ninja and Makefile generators; the Visual Studio generator
# ignores this setting, so use a Ninja build directory for indexing.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Convenience fallback for this workstation; any Qt 6.8+ kit can be passed with
# -DCMAKE_PREFIX_PATH=... instead.
if(NOT DEFINED CMAKE_PREFIX_PATH AND EXISTS "D:/dev/tools/Qt/6.8.3/msvc2022_64")
    set(CMAKE_PREFIX_PATH "D:/dev/tools/Qt/6.8.3/msvc2022_64" CACHE PATH
        "Qt 6 installation prefix")
endif()

include(cmake/compile_options.cmake)
include(CTest)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick Multimedia)
qt_standard_project_setup(REQUIRES 6.8)

set(target_name TetrisGame)

# Pure C++20 rules and PCM synthesis. No Qt dependency, so tests can exercise
# them in milliseconds and the compiler can inline/vectorise hot paths.
add_library(tetris_rules STATIC
    src/TetrisCore.h
    src/TetrisCore.cpp
    src/PcmSynth.h
    src/PcmSynth.cpp
)
target_include_directories(tetris_rules PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(tetris_rules PUBLIC cxx_std_20)

set(app_sources
    main.cpp
    src/GameEngine.h
    src/GameEngine.cpp
    src/AudioEngine.h
    src/AudioEngine.cpp
    src/RenderViews.h
    src/RenderViews.cpp
)

qt_add_executable(${target_name} ${app_sources})

# Collect QML files, with TetrisConfig kept as its own singleton module.
file(GLOB_RECURSE qml_files RELATIVE ${CMAKE_CURRENT_LIST_DIR} CONFIGURE_DEPENDS qml/*.qml)
set(config_file "")
foreach(f IN LISTS qml_files)
    if(f MATCHES "([^/]+/)*TetrisConfig\\.qml$")
        set(config_file "${f}")
        break()
    endif()
endforeach()
if(config_file)
    list(REMOVE_ITEM qml_files "${config_file}")
endif()

qt_add_qml_module(${target_name}
    URI TetrisGame
    VERSION 1.0
    QML_FILES ${qml_files}
)

qt_add_library(TetrisConfig STATIC)
if(config_file)
    set_source_files_properties(${config_file}
        PROPERTIES QT_QML_SINGLETON_TYPE true)
    qt_add_qml_module(TetrisConfig
        URI TetrisConfig
        OUTPUT_DIRECTORY TetrisConfig
        QML_FILES ${config_file}
    )
endif()

target_link_libraries(${target_name} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Multimedia
    tetris_rules
    TetrisConfigplugin
)

include(cmake/qt6_runtime_dependency.cmake)
include(cmake/install.cmake)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
