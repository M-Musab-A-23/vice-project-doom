# VICE: Project Doom

**A 3D action platformer for Windows. Run, climb, whip and shoot your way through three hand-built stages to stop the Gel before it reaches the city.**

![Title screen](docs/screenshots/title.jpg)

| The Construction Site | Ricardo Port | Cliffs / Waterfalls / Jungle |
|---|---|---|
| ![Stage 1](docs/screenshots/stage1.jpg) | ![Stage 2](docs/screenshots/stage2.jpg) | ![Stage 3](docs/screenshots/stage3.jpg) |

## Download and play

1. Open the **[latest release](../../releases/latest)** and download `ViceProjectDoom-Windows-x64.zip`.
2. Right-click the zip, choose **Extract All**, then open the extracted folder.
3. Double-click **`ViceProjectDoom.exe`**. That's it: no installer, no extra files.

> **"Windows protected your PC"?** The game isn't code-signed, so SmartScreen may warn you the first time. Click **More info → Run anyway**.

**Requirements:** Windows 10 or 11 (64-bit) and any graphics card or integrated GPU from roughly the last decade (OpenGL 3.3). A keyboard and mouse or an Xbox-style gamepad. Headphones recommended.

## The story

*The year is 2139.*

The city of **Vice** never sleeps. Its towers climb higher every year, its harbour moves the cargo of half the coast, and beyond its walls lie the wild cliffs and waterfalls of the southern jungle.

Then the **Gel** arrived.

Nobody knows exactly where it came from. It started as a slick of glowing ooze leaking from a sealed shipment at a downtown construction site. Within days, anything it touched changed. Crawling things grew spikes and armour. Insects swelled to the size of dogs. Animals turned savage and hunted in packs. Whole tribes in the jungle fell under its spell. The authorities called it an industrial accident and closed the roads.

**Quinn Hart** knows better. A former special-operations agent who walked away from the job years ago, Quinn has traced the shipments back through the city's docks to their source. The Gel isn't spreading on its own. Someone is moving it, and they're moving it *toward* the city.

Armed with a **laser whip**, a trusty **Magnum** and a belt of **grenades**, Quinn has one night to cut the supply line, from the half-built towers of downtown, through the container stacks of Ricardo Port, to the hidden heart of the jungle where it all began.

The city doesn't know it needs saving. Quinn is going anyway.

![Story screen](docs/screenshots/story.jpg)

### Mission briefings

**Stage 1: The Construction Site.** The first outbreak. Gel-mutated crawlers, spring-legged jumpers and swarming insects have overrun an unfinished skyscraper. Climb the scaffolding, cross the steel girders (some of them won't hold your weight for long) and fight your way across the site before the infection spreads into the streets. *Bonus points if you're fast.*

**Stage 2: Ricardo Port.** The trail leads to the docks, where the Gel is being loaded onto ships at sunset. Leopards prowl the container stacks, armoured shooters guard the catwalks and tribal warriors brought in from the jungle stand watch. Use the high routes, watch for crossfire and keep moving east.

**Stage 3: Cliffs, Waterfalls and the Jungle.** The source. Leap across stepping stones over churning pools where Gel-fed piranhas wait to strike, swing from jungle vines, and whip through the overgrowth. Everything you've fought so far guards this place. Reach the far side and end it.

## How to play

- **Reach the right edge of each stage** to clear it. The screen counter at the top shows how far you've come.
- **You have 3 lives and 100 HP.** Falling into a pit or water costs a life. After a hit you flash briefly and can't be hurt again until it wears off.
- **The laser whip never runs out.** It hits everything in front of you, cuts down hanging vines and clears leafy walls (they grow back after a few seconds).
- **The Magnum fires where you aim** with the mouse. You get 10 rounds per stage, and only one bullet can be in the air at a time, so make it count.
- **Grenades** arc toward your cursor and explode after a moment, damaging everything nearby. You get 3 per stage.
- **Swing on vines:** jump near a hanging brown vine and press **E** to grab it. Jump or press E again to let go.
- **Crumbling girders** (the glowing, cracked ones) collapse a moment after you step on them, and rebuild a few seconds later.

### Pickups

| Pickup | Effect |
|---|---|
| Green cross (**Health**) | +100 HP and a short shield that blocks most damage. HP above 100 is banked for your next life. Appears every 25 seconds, but only for 6. |
| Ammo crate | +5 Magnum rounds and +1 grenade |
| Red crystal (**Overcharge**) | Magnum deals double damage for 8 seconds. Crawlers sometimes drop it. |
| Purple hourglass (**Time Dilation**) | Enemies and projectiles move at half speed for 7 seconds |
| Blue wings (**Double Jump**) | Jump a second time in mid-air for the rest of the stage |

### Enemies

| Enemy | Where | Points |
|---|---|---|
| Spiked crawler | Construction Site | 50 |
| Blue jumper | Construction Site, Jungle | 75 |
| Flying insect | Construction Site, Jungle | 75 |
| Leopard | Port, Jungle | 100 |
| Green shooter (fires plasma) | Port | 100 |
| Leaping piranha (fires plasma) | Jungle | 100 |
| Tribal warrior (takes 3 hits) | Port, Jungle | 125 |

### Scoring

Defeat enemies for points. Clearing a stage awards **1000 / 1500 / 2000**. Clear Stage 1 in under 60, 45 or 30 seconds for a **500 / 1000 / 1200** speed bonus. Finish the whole game without losing a life for a **5000-point flawless bonus**.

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

## Under the hood

### Graphics

Everything is drawn from code at runtime. The game has no image or model files.

- HDR rendering with ACES tone mapping, two-level bloom, FXAA-style edge smoothing, vignette and per-stage colour grading
- A directional sun or moon with a 2048² shadow map and soft PCF shadows
- Up to 16 dynamic point lights for muzzle flashes, explosions, lamps, glowing pickups and enemy eyes
- Procedural surface shaders: riveted steel, concrete, corrugated containers, see-through grates, mossy rock, foliage, leopard rosettes, lit skyscraper windows, animated water and waterfalls
- A procedural sky with stars, drifting clouds and a sun or moon glow
- Particle effects for sparks, smoke, debris, splashes, waterfall mist, embers and fireflies
- Articulated, animated 3D characters, plus camera shake, hit-stop and floating score text

### Audio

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

## Credits

Designed and developed by **Muhammad Musab Abdullah** ([@M-Musab-A-23](https://github.com/M-Musab-A-23)).

Built with [raylib](https://www.raylib.com/). Fonts: [Orbitron](https://fonts.google.com/specimen/Orbitron) by Matt McInerney and [Rajdhani](https://fonts.google.com/specimen/Rajdhani) by Indian Type Foundry.

## License

MIT, see [LICENSE](LICENSE). raylib is under the zlib license. The Orbitron and Rajdhani fonts are under the SIL Open Font License (`assets/fonts`).
