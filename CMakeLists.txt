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
    DEPENDS src/experiment.cpp
    VERBATIM)
add_custom_command(
    OUTPUT "${HTML_FILE}"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/embed_wasm.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/web/template.html" "${WASM_FILE}" "${HTML_FILE}"
    DEPENDS "${WASM_FILE}" web/template.html tools/embed_wasm.py
    VERBATIM)
add_custom_target(game ALL DEPENDS "${HTML_FILE}")
find_program(NODE_EXECUTABLE NAMES node)
if(NODE_EXECUTABLE)
    enable_testing()
    add_test(NAME bot COMMAND "${NODE_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/bot.mjs" "${WASM_FILE}")
endif()
