cmake_minimum_required(VERSION 3.20)
project(RushnAttackRecomp C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(NESRECOMP_GAME_VERSION "1.1.1" CACHE STRING "Game release version")

set(NESRECOMP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/nesrecomp" CACHE PATH "NESRecomp engine checkout")
set(NESRECOMP_ROM "" CACHE FILEPATH "Rush'n Attack (USA) ROM (not distributed)")
option(RNA_HEADLESS "Build the headless test host" OFF)
if(NOT EXISTS "${NESRECOMP_ROM}")
    message(FATAL_ERROR "Set NESRECOMP_ROM to your Rush'n Attack (USA).nes")
endif()

set(RNA_SEEDS "${CMAKE_CURRENT_SOURCE_DIR}/cyc_seeds.txt")
set(RNA_SEED_ARGS)
if(EXISTS "${RNA_SEEDS}")
    list(APPEND RNA_SEED_ARGS SEED_FILE "${RNA_SEEDS}")
endif()

set(RNA_EXTRA_ARGS)
if(RNA_HEADLESS)
    list(APPEND RNA_EXTRA_ARGS HEADLESS)
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/rna_host.c")
    list(APPEND RNA_EXTRA_ARGS HOST_EXTRAS "${CMAKE_CURRENT_SOURCE_DIR}/rna_host.c")
endif()

include("${NESRECOMP_ROOT}/runner/cyc/project.cmake")
nesrecomp_add_cycle_game(RushnAttackRecomp
    ROM "${NESRECOMP_ROM}"
    GAME_CONFIG "${CMAKE_CURRENT_SOURCE_DIR}/game.toml"
    GAME_ID "rush-n-attack-usa"
    PLAYERS 2
    REGION NTSC
    ${RNA_SEED_ARGS}
    ${RNA_EXTRA_ARGS})

# Recomp Achievements (RecompLauncher). Every call does nothing when the game
# isn't started by RecompLauncher.
set(RNA_ACHIEVEMENTS "${CMAKE_CURRENT_SOURCE_DIR}/rl-achievements/sdk")
if(NOT EXISTS "${RNA_ACHIEVEMENTS}/CMakeLists.txt")
    message(FATAL_ERROR "rl-achievements is missing: git submodule update --init")
endif()
add_subdirectory("${RNA_ACHIEVEMENTS}" rl-achievements)
target_link_libraries(RushnAttackRecomp PRIVATE rl_achievements)
