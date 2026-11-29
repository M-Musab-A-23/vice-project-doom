# VICE: Project Doom

A 3D side-scrolling action platformer written in C++17 with [raylib](https://www.raylib.com/).
The year is 2139. Quinn Hart fights through a night-time construction site, a sunset harbour and a jungle of cliffs and waterfalls to stop the Gel.

![Title screen](docs/screenshots/title.jpg)

| The Construction Site | Ricardo Port | Cliffs / Waterfalls / Jungle |
|---|---|---|
| ![Stage 1](docs/screenshots/stage1.jpg) | ![Stage 2](docs/screenshots/stage2.jpg) | ![Stage 3](docs/screenshots/stage3.jpg) |

## Download and play

1. Download `ViceProjectDoom-Windows-x64.zip` from the [Releases](../../releases) page.
2. Unzip it and run `ViceProjectDoom.exe`.

The game is a single portable executable with no installer and no extra files. It needs Windows 10 or 11 and a GPU with OpenGL 3.3 (any graphics card or integrated GPU from the last decade).

## Controls

| Input | Action |
|---|---|
| A / D or arrow keys | Move |
| Space | Jump (jump again in mid-air after the Double Jump pickup) |
| W / S | Climb ladders; S crouches and crouch-walks |
| E or right mouse | Grab or release a swinging vine |
| Mouse | Aim |
| Left mouse, F or J | Fire the selected weapon |
| 1 / 2 / 3 or mouse wheel | Laser whip / Magnum / Grenades |
| Esc or P | Pause |
| F11 or Alt+Enter | Toggle fullscreen |
| M | Mute |

Gamepads are supported: left stick moves, A jumps, X fires, B grabs vines, the bumpers switch weapons and the right stick aims.

## Gameplay

- **Three stages** with 15, 22 and 40 enemies: spiked crawlers, blue jumpers, flying insects, leopards, green shooters, tribal warriors and leaping piranhas.
- **Weapons:** an unlimited laser whip, a Magnum with limited rounds (10 per stage) and grenades with splash damage (3 per stage). Only one bullet and one grenade can be in flight at a time.
- **Pickups:** ammo, Magnum overcharge (double damage), health (heals 100, grants a shield and banks overflow HP for your next life), time dilation (slows enemies and projectiles) and double jump.
- **Level hazards:** crumbling girders that drop away and return, ladders, catwalks, water pits and swinging vines. The whip clears leaf walls and cuts vines, which grow back.
- **Scoring:** points per enemy, stage-clear bonuses, a speed bonus on Stage 1 and a 5000-point bonus for finishing without losing a life.

## Graphics

Everything is drawn from code at runtime. The game has no image or model files.

- HDR rendering with ACES tone mapping, two-level bloom, FXAA-style edge smoothing, vignette and per-stage colour grading
- A directional sun or moon with a 2048² shadow map and soft PCF shadows
- Up to 16 dynamic point lights for muzzle flashes, explosions, lamps, glowing pickups and enemy eyes
- Procedural surface shaders: riveted steel, concrete, corrugated containers, see-through grates, mossy rock, foliage, leopard rosettes, lit skyscraper windows, animated water and waterfalls
- A procedural sky with stars, drifting clouds and a sun or moon glow
- Particle effects for sparks, smoke, debris, splashes, waterfall mist, embers and fireflies
- Articulated, animated 3D characters, plus camera shake, hit-stop and floating score text

Audio is synthesised at startup: every sound effect and a separate music track for each stage and for the title screen.

## Building from source

You need CMake 3.16+ and a C++17 compiler. raylib 5.5 is downloaded automatically during configuration.

**Windows (Visual Studio 2022)**

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
.\build\Release\ViceProjectDoom.exe
```

**Windows (MinGW-w64) or Linux**

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/ViceProjectDoom
```

On Linux, install the X11 and OpenGL development packages first (`libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev libasound2-dev`).

**Tests**

```bash
ctest --test-dir build -C Release --output-on-failure
```

`game_tests` checks enemy totals, screen persistence, scoring, pickups, lives, aimed shots, ladders, whip hits, spawn placement, crumbling girders, jump rules and stage exits. `ViceProjectDoom --smoke` runs every stage headless.

## Project layout

| Path | Contents |
|---|---|
| `src/game.h`, `src/game.cpp` | Gameplay simulation (physics, enemies, weapons, pickups, scoring). Has no rendering dependencies. |
| `src/renderer.*` | Draw lists, shadow pass, HDR targets, bloom, post-processing and particles |
| `src/shaders.h` | Embedded GLSL shaders |
| `src/scene.*` | Stage looks, level geometry, backdrops, character models and effect events |
| `src/audio.*` | Synthesised sound effects and music |
| `src/main.cpp` | Window, camera, input, HUD and menus |
| `tests/game_tests.cpp` | Headless gameplay tests |
| `tools/embed_assets.py` | Regenerates `src/embedded_assets.h` from `assets/fonts` |
| `.github/workflows/build.yml` | CI build. Pushing a `v*` tag publishes a Windows release. |

## Publishing a release

```bash
git tag v1.0.0
git push origin v1.0.0
```

GitHub Actions builds the Windows executable, runs the tests and attaches `ViceProjectDoom-Windows-x64.zip` to a new release.

## License

MIT, see [LICENSE](LICENSE). raylib is under the zlib license. The Orbitron and Rajdhani fonts are under the SIL Open Font License (`assets/fonts`).
