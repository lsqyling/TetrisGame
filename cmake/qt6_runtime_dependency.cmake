# Deploy Qt runtime beside the executable so a clean build directory is runnable.
option(TETRIS_DEPLOY_QT_RUNTIME "Run windeployqt after building the game" ON)

if(TETRIS_DEPLOY_QT_RUNTIME)
    set(qt6_runtime_command
        "${CMAKE_PREFIX_PATH}/bin/windeployqt6${CMAKE_EXECUTABLE_SUFFIX}")
    set(qt6_qml_source_dir "${CMAKE_CURRENT_SOURCE_DIR}/qml")

    if(EXISTS "${qt6_runtime_command}")
        add_custom_command(TARGET ${target_name} POST_BUILD
            COMMAND "${qt6_runtime_command}"
                --no-translations
                --qmldir "${qt6_qml_source_dir}"
                "$<TARGET_FILE:${target_name}>"
            COMMENT "Deploying Qt runtime and QML imports")
    else()
        message(WARNING "windeployqt6 was not found at ${qt6_runtime_command}; "
                        "the game will only start with Qt's bin directory on PATH.")
    endif()
endif()
