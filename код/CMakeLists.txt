cmake_minimum_required(VERSION 3.20)
project(game)

set(CMAKE_CXX_STANDARD 20)

add_executable(game main.cpp
        RandomGenerator.cpp
        Cell.cpp
        AbilityFactory.cpp
        Field.cpp
        FixedLevelGenerator.cpp
        DifficultySettings.cpp
        StatusFactory.cpp
        SaveManager.cpp
        SingleFileLogPolicy.cpp
        SplitFileLogPolicy.cpp
        Renderer.cpp
        DefaultRenderStyle.cpp
        FileRenderStyle.cpp
        MoveControl.cpp
        GameRunner.cpp
        InputHandler.cpp
        Level.cpp
        Robot.cpp
        HealAbility.cpp
        RangeHit.cpp
        RoundHit.cpp
        Teleportation.cpp
        Burn.cpp
        Overload.cpp
        Shield.cpp
        Slow.cpp
        StatusManager.cpp
        AbilityManager.cpp
        EnemyController.cpp
        AbilityController.cpp
        Inventory.cpp
        ItemPickup.cpp
)
if (MSVC)
    target_compile_options(game PRIVATE /utf-8)
endif()

set_target_properties(game PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
if (NOT EXISTS "${CMAKE_CURRENT_BINARY_DIR}/render.txt")
    configure_file(render.txt "${CMAKE_CURRENT_BINARY_DIR}/render.txt" COPYONLY)
endif()
if (NOT EXISTS "${CMAKE_CURRENT_BINARY_DIR}/levels.txt")
    configure_file(levels.txt "${CMAKE_CURRENT_BINARY_DIR}/levels.txt" COPYONLY)
endif()
if (NOT EXISTS "${CMAKE_CURRENT_BINARY_DIR}/controls.txt")
    configure_file(controls.txt "${CMAKE_CURRENT_BINARY_DIR}/controls.txt" COPYONLY)
endif()
