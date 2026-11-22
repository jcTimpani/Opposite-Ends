# Route Preview and Visibility Refinements

## New controls

- **H**: show one solver-recommended move as translucent astronauts, including the starting and destination cells for any pushed crates.
- **P**: preview up to **four** moves from the current BFS solution. Red and blue transparent astronaut markers are numbered 1–4. Repeated positions may overlap.
- **P again**: dismiss the trail. A successful movement, Undo, Reset or level change also dismisses it, avoiding stale guidance.
- **V**: switch flashlight/fog-of-war on or off. Scouted percentage excludes `-` void cells.

The route projection uses copied `ObstacleSystem` state and the same movement rules as the game. It never advances the real board, spends moves, or adds Undo history. Hints do not change star ratings.

When fog is enabled, pressing P intentionally reveals predicted route destinations as an assisted hint; it does not mark those cells explored until an astronaut actually sees them.

## Verification

From the repository root:

```sh
CXX=g++ sh tests/run_portable_tests.sh
```

The tests cover movement, solver, score persistence, light occlusion, exploration memory, void-cell counting, crate pushes, ice, invalid inputs, short route forecasts, and non-mutation. Visual alignment, transparency, keyboard input and the full Windows build must still be reviewed in Visual Studio.

## Known limitation

The preview shows at most four upcoming solver inputs, not an entire solution on long levels. Route markers may overlap on repeated tiles. If the BFS solver reaches its state limit or cannot find a solution, only a status message appears.
