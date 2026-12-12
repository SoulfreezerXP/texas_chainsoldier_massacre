cmake_minimum_required(VERSION 3.20)
project(TexasChainsoldierMassacre LANGUAGES NONE)

# Temporary freestanding prototype build; no Emscripten SDK required.
find_program(WASM_CLANG NAMES clang++ REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(WASM_FILE "${CMAKE_CURRENT_BINARY_DIR}/experiment.wasm")
set(HTML_FILE "${CMAKE_CURRENT_BINARY_DIR}/index.html")
add_custom_command(
    OUTPUT "${WASM_FILE}"
    COMMAND "${WASM_CLANG}" --target=wasm32 -std=c++23 -O3 -flto
        -ffreestanding -fno-exceptions -fno-rtti -nostdlib
        -Wl,--no-entry -Wl,--export-all -Wl,--allow-undefined -Wl,--strip-all
        "${CMAKE_CURRENT_SOURCE_DIR}/src/experiment.cpp" -o "${WASM_FILE}"
    DEPENDS src/experiment.cpp src/collision_world.h src/saw_geometry.h
        src/game_types.h src/renderer.h src/player_animation.h src/collision_handler.h src/particle_system.h src/saw.h src/player.h src/scene.h src/enemy.h src/crowd_mask.h src/building_visual.h
    VERBATIM)
add_custom_command(
    OUTPUT "${HTML_FILE}"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/embed_wasm.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/web/template.html" "${WASM_FILE}" "${HTML_FILE}"
    DEPENDS "${WASM_FILE}" web/template.html tools/embed_wasm.py assets/player-idle.png assets/player-walk.png assets/environment.png assets/crowd.png assets/effects.png "assets/CHAINSAW OVERDRIVE.mp3"
    VERBATIM)
add_custom_target(game ALL DEPENDS "${HTML_FILE}")
enable_testing()
# Native geometry tests use the same header as the WebAssembly simulation.
set(COLLISION_TEST "${CMAKE_CURRENT_BINARY_DIR}/collision_world_test${CMAKE_EXECUTABLE_SUFFIX}")
add_custom_command(
    OUTPUT "${COLLISION_TEST}"
    COMMAND "${WASM_CLANG}" -std=c++23 -O2 -Wall -Wextra -Werror
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/collision_world.cpp" -o "${COLLISION_TEST}"
    DEPENDS tests/collision_world.cpp src/collision_world.h src/saw_geometry.h
    VERBATIM)
add_custom_target(collision_world_tests ALL DEPENDS "${COLLISION_TEST}")
add_test(NAME collision_world COMMAND "${COLLISION_TEST}")
set(OBJECT_TEST "${CMAKE_CURRENT_BINARY_DIR}/object_state_test${CMAKE_EXECUTABLE_SUFFIX}")
add_custom_command(
    OUTPUT "${OBJECT_TEST}"
    COMMAND "${WASM_CLANG}" -std=c++23 -O2 -Wall -Wextra -Werror
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/object_state.cpp" -o "${OBJECT_TEST}"
    DEPENDS tests/object_state.cpp src/player.h src/player_animation.h src/saw.h
        src/saw_geometry.h src/particle_system.h src/collision_handler.h src/collision_world.h
        src/renderer.h src/game_types.h src/building_visual.h src/scene.h src/enemy.h src/crowd_mask.h
    VERBATIM)
add_custom_target(object_state_tests ALL DEPENDS "${OBJECT_TEST}")
add_test(NAME object_state COMMAND "${OBJECT_TEST}")
find_program(NODE_EXECUTABLE NAMES node)
if(NODE_EXECUTABLE)
    add_test(NAME bot COMMAND "${NODE_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/bot.mjs" "${WASM_FILE}")
endif()
