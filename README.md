# Texas Chainsoldier Massacre

Prototype 2 — fullscreen movement and destructible terrain test area with three humanoid robotic targets.

Play the latest tested build at https://soulfreezerxp.github.io/texas_chainsoldier_massacre/. Move with Left/Right, press Up to jump, press Up again while airborne and hold to aim upward, and press Down to aim downward. Space activates the saw. A/D/W/S are equivalent alternatives. On touch devices, use JUMP to jump and press it again while airborne to aim upward; hold SAW to cut. Touch controls are provided for mobile testing. Fullscreen is available through the browser button. Sound starts after interaction.

## Current implementation

- C++23 simulation compiled to WebAssembly, including movement, jumping, terrain collision and cutting, particles and bot.
- WebGL 2 instanced rendering, with Canvas 2D fallback.
- JavaScript host for browser input, graphics and Web Audio.
- No external game engine, assets or runtime libraries.

This is the existing experimental mechanic, not a finished game or final engine architecture. The side-view test area and movement are implemented; game rules, final visual style and long-term toolchain remain open. The developer directs design; the AI implements requested changes. Avoid speculative abstractions and unrelated refactoring. Do not copy or modify the separate Soul Engine repository.

## Build and test

The initial prototype uses Clang's wasm32 backend and wasm-ld directly, not the full Emscripten SDK or C++ standard library. This is a temporary minimal build route.

Requires CMake, Clang with WebAssembly support and wasm-ld, Python 3; Node.js is optional for headless tests.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Open build/index.html. The committed root index.html is the original self-contained snapshot. CI builds a fresh index.html from source, tests it and publishes only the generated artifact; do not edit the snapshot for new releases.

## Continuous integration and deployment

GitHub Actions runs on pushes to main/develop, pull requests targeting those branches, and manual dispatch. The workflow builds the C++ source, checks movement, jumping, terrain destruction, steel boundaries, reset and four headless bot cases and runs a Chromium/WebGL 2 smoke test (including mobile multi-touch) using software rendering. Only successful main builds are deployed. GitHub Pages must be enabled once in Settings → Pages → Source: GitHub Actions. The published URL is https://soulfreezerxp.github.io/texas_chainsoldier_massacre/.

Inspect workflow logs before declaring a change tested. Browser smoke tests do not establish device performance or subjective gameplay quality.

## Source layout

- src/experiment.cpp: current C++ prototype
- web/template.html: browser host and rendering
- tools/embed_wasm.py: embed the compiled module into a standalone HTML file
- tests/bot.mjs: deterministic headless bot checks
- tests/browser.mjs: browser smoke test
- .github/workflows/game.yml: build, test and deploy

Keep gameplay experiments small and playable. Test the existing behavior before changing it. No license or final release name rights have been decided.
