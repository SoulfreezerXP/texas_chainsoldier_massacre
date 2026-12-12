# Top-down game architecture

The existing collision Object / ObjectChunk / CollisionShape model is unchanged.
The simulation composes concrete Player and Saw objects; each owns its behavior
and references its geometry by ID in the shared CollisionWorld. The Player
owns its movement intent and animation cursor. The Saw owns its motor, rotation,
chain and cut-emission policy. The CollisionHandler handles generic collision
queries and constrained pose changes, with a blocking predicate supplied by gameplay.
ParticleSystem owns live particles and stains. Scene owns level setup and
provisional environment graphics. Game coordinates simulation and render order.
Renderer collects instances without updating the game. The browser uploads two
same-sized sprite-sheet layers once into a WebGL 2 texture array; frame selection
uses numeric layer and rectangle data. Canvas fallback uses the same sheets.
The provisional player sheets reproduce the previous procedural rectangle art
with eight sampled walk poses. They are original placeholder assets, not final art.
No runtime atlas packing, generic FSM, RK4, render interpolation or old engine code.

The fixed production simulation rate is 120 Hz. Input events are drained in
arrival order before each tick; held-key resolution is independent on each axis.
A complete press and release between ticks can leave no held movement intent.
One-shot gameplay actions will need their own explicit edge semantics when added.
The step API still accepts variable dt for the existing bot tests. Existing
movement and cutting algorithms, including straight drilling assistance, are
preserved. Player visual facing still follows the saw as in the previous demo;
static terrain and robots are managed as scene geometry, not yet independent
behavioral classes. No claim of final architecture or measured performance.
