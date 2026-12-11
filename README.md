# Texas Chainsoldier Massacre — Top-down test

Separate experimental branch. The existing side-scrolling demo is preserved on test/side-scrolling and main.

Movement-only experiment: arrows or WASD. Opposing directions are resolved separately per axis, with the most recently pressed key winning and held keys restored on release. Horizontal and vertical components are additive at full speed; diagonal speed is intentionally not normalized. Facing remains cardinal and rotates continuously, independently of translation. Collision resolves each axis separately. The saw is hidden and disabled in the playable preview; the prior cutting implementation remains available to automated regression tests. The HUD shows FPS. Touch controls and fullscreen remain available.

No boost, enemy AI, progression or final art is included. Movement speed and the house layout are provisional.

Build with the existing CMake/Clang wasm32 setup and run CTest. GitHub Actions also checks Chromium WebGL 2, keyboard rollover and multitouch. The branch publishes a combined Pages artifact with the preserved side-scrolling build at the root and the new demo at /top-down/. A standalone HTML artifact is also uploaded. A subsequent main deployment can replace this Pages artifact.

Source: src/experiment.cpp (C++23 simulation), web/template.html (browser host), tests/bot.mjs, tests/browser.mjs. No external runtime libraries or private engine code.
