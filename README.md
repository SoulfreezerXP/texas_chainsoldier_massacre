# Texas Chainsoldier Massacre — Top-down test

Separate experimental branch. The existing side-scrolling demo is preserved on test/side-scrolling and main.

Arrow keys or WASD move in four directions. The saw and character turn continuously toward the most recently pressed held direction (90 degrees in 150 ms). Movement responds immediately. The last movement direction on each axis is remembered even after release. Alternating perpendicular directions swings the saw back and forth through that remembered semicircle; no extra direction key is required. The same angle drives rendering and oriented saw collision, sampled at intervals of at most one degree during rotation. The HUD shows the measured animation frame rate in FPS. Space activates the motor. Touch buttons and fullscreen are available. Walk into the open south entrance, explore the rooms, or cut through wooden walls and furniture. Steel remains solid. Three stationary robotic targets exercise the existing pixel destruction mechanic.

No boost, enemy AI, progression or final art is included. Movement speed and the house layout are provisional.

Build with the existing CMake/Clang wasm32 setup and run CTest. GitHub Actions also checks Chromium WebGL 2, keyboard rollover and multitouch. The branch publishes a combined Pages artifact with the preserved side-scrolling build at the root and the new demo at /top-down/. A standalone HTML artifact is also uploaded. A subsequent main deployment can replace this Pages artifact.

Source: src/experiment.cpp (C++23 simulation), web/template.html (browser host), tests/bot.mjs, tests/browser.mjs. No external runtime libraries or private engine code.
