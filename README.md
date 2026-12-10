# Texas Chainsoldier Massacre

Prototype 001 — pixel destruction of a robot with a chainsaw and blue motor oil.

Open **index.html** in a browser to play the compiled prototype. Hold and drag with a finger or mouse. The bot button tests the cutting mechanic. Sound starts after interaction.

## Current implementation

- C++23 simulation compiled to WebAssembly, including cutting, particles and bot.
- WebGL 2 instanced rendering, with Canvas 2D fallback.
- JavaScript host for browser input, graphics and Web Audio.
- No external game engine, assets or runtime libraries.

This is the existing experimental mechanic, not a finished game or final engine architecture. Perspective, movement, game rules, visual style and the long-term toolchain are open decisions. The developer directs design; the AI implements requested changes. Avoid speculative abstractions and unrelated refactoring. Do not copy or modify the separate Soul Engine repository.

## Build and test

The initial prototype uses Clang's wasm32 backend and wasm-ld directly, not the full Emscripten SDK or C++ standard library. This is a temporary minimal build route.

Requires CMake, Clang with WebAssembly support and wasm-ld, Python 3; Node.js is optional for headless tests.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Open build/index.html. The committed root index.html is a self-contained snapshot of the prototype for static hosting. To publish a new tested build, replace it with build/index.html. GitHub Pages can serve it from main / (root) after the owner enables Pages. No deployment configuration or CI has been enabled yet.

## Source layout

- src/experiment.cpp: current C++ prototype
- web/template.html: browser host and rendering
- tools/embed_wasm.py: embed the compiled module into a standalone HTML file
- tests/bot.mjs: deterministic headless bot checks

Keep gameplay experiments small and playable. Test the existing behavior before changing it. No license or final release name rights have been decided.
