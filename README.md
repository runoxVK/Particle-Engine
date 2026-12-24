# Falling Sand

A falling sand simulation written from scratch in C++20 with SDL3 and Box2D. Paint sand, water and stone into a 1028×1028 cell world, and drop rigid boxes that tumble, collide with stone, sink under sand and float in water.

## Build and run

Requires CMake 3.20+, a C++20 compiler, Git and Ninja. SDL3 and Box2D are fetched automatically on the first build.

```
make run            # Debug build
make run-release    # Optimized build (recommended)
make clean          # Remove build folders
```

No Ninja? Use `make run GENERATOR="Unix Makefiles"`.

## Controls

| Input | Action |
| --- | --- |
| Click / hold | Paint selected material |
| K / L / J | Sand / Water / Stone |
| B | Rigid body mode (click to spawn a box) |
| `[` / `]` | Brush size |
| W A S D | Pan |
| Mouse wheel | Zoom toward cursor |

## Project layout

- `GameManager.h`: main loop and per-tick particle updates
- `SDLApplication.h`: window, input and rendering
- `World.h`: flat-vector cell grid, shades and update flags
- `Camera.h`: pan, zoom and cell/pixel conversion
- `Sand.h`, `Water.h`, `Stone.h`: material rules and colors
- `RigidBody.h`, `RigidBodyManager.h`: Box2D bodies synced to the grid

See `FallingSand_Log.md` for the full dev log.
