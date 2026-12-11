# Texas Chainsoldier Massacre — Top-down test

Separate experimental branch. The existing side-scrolling demo is preserved on test/side-scrolling and main.

Combined movement and saw experiment: arrows or WASD to move, hold Space or the touch SAW button to cut. Opposing directions are resolved separately per axis, with the most recently pressed key winning and held keys restored on release. Horizontal and vertical components remain independent and additive; each starts at approximately 89% of its maximum speed and reaches full speed in 50 ms. Releasing an axis stops it immediately, reversing starts in the new direction immediately, and changing one axis does not slow the other. Diagonal speed is intentionally not normalized. Facing remains cardinal and rotates continuously, independently of translation. Collision resolves each axis separately. The saw is visible and enabled again; cutting, swept rotation and synthesized load-responsive motor audio use the existing implementation. Sound can be toggled. Movement physics are identical with or without the motor active. The HUD shows FPS. Touch controls and fullscreen remain available.

No boost, enemy AI, progression or final art is included. Movement speed and the house layout are provisional. The maximum remains 280 world units per second per axis in all modes.

Build with the existing CMake/Clang wasm32 setup and run CTest. GitHub Actions also checks Chromium WebGL 2, keyboard rollover and multitouch. The branch publishes a combined Pages artifact with the preserved side-scrolling build at the root and the new demo at /top-down/. A standalone HTML artifact is also uploaded. A subsequent main deployment can replace this Pages artifact.

Source: src/experiment.cpp (C++23 simulation), web/template.html (browser host), tests/bot.mjs, tests/browser.mjs. No external runtime libraries or private engine code.
