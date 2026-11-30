# VICE: Project Doom

**A 3D action platformer for Windows. Pick one of three heroes and run, climb, slash and shoot your way through three hand-built stages to stop the Gel before it reaches the city.**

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

Quinn isn't the only one on the trail. **Kira Vale**, a rooftop runner from the Neon District, has been hunting the Gel couriers since her brother vanished in the first outbreak. **Marcus "Anvil" Brody**, a crane operator at Ricardo Port, watched the Gel being loaded under his own cranes, and someone tried to bury him for reporting it.

Three heroes. One night to cut the supply line, from the half-built towers of downtown, through the container stacks of Ricardo Port, to the hidden heart of the jungle where it all began.

The city doesn't know it needs saving. They're going anyway.

![Story screen](docs/screenshots/story.jpg)

## Heroes

Choose your hero when you start a mission. Each one has their own weapons, strengths and a special ability on **Q**. Browse them in 3D, along with every enemy, from **CHARACTERS** on the title screen.

![Hero select](docs/screenshots/heroes.jpg)

| | Quinn Hart, *The Ghost of Vice* | Kira Vale, *The Runner* | Marcus "Anvil" Brody, *The Anvil* |
|---|---|---|---|
| **Style** | Balanced all-rounder | Fast and agile | Slow, armoured powerhouse |
| **Health** | 100 HP | 80 HP | 160 HP, ignores 30% of damage |
| **1. Melee** | Laser Whip: long reach, cuts vines | Plasma Blades: rapid twin slashes | Shock Hammer: huge hits that knock enemies back |
| **2. Gun** | Magnum: hard-hitting, one round in the air at a time (10 rounds) | Twin SMGs: rapid fire, four rounds in the air (40 rounds) | Scatter Shotgun: five pellets at close range (10 shells) |
| **3. Explosive** | Frag Grenades: arcing, timed blast (3) | Cryo Grenades: freeze enemies solid for 3 s (4) | Rocket Launcher: explodes on impact, biggest blast (3) |
| **Q. Special** | **Chrono Burst:** slows every enemy and projectile for 3.5 s (15 s recharge) | **Phase Dash:** a burst forward that cuts through enemies; she can't be hurt while dashing (4 s recharge) | **Seismic Slam:** a shockwave that damages and launches nearby grounded enemies (10 s recharge) |
| **Extra** | | Built-in double jump | Lower jump, slower run |

**Quinn Hart.** A former special-operations agent who swore never to come back. When the Gel surfaced, Quinn was the only one who recognised the shipping codes on the leaking crates. Calm, precise and stubborn.

**Kira Vale.** She grew up running deliveries across the rooftops of the Neon District, where nobody moves faster. She travels light: plasma blades strapped to her forearms, two compact SMGs and cryo grenades stolen from a syndicate lab.

**Marcus "Anvil" Brody.** Twenty years a crane operator, ten before that in heavy infantry. He tried to report what he saw at the docks, and someone tried to bury him under a container. He is done asking politely.

### Mission briefings

**Stage 1: The Construction Site.** The first outbreak. Gel-mutated crawlers, spring-legged jumpers and swarming insects have overrun an unfinished skyscraper. Climb the scaffolding, cross the steel girders (some of them won't hold your weight for long) and fight your way across the site before the infection spreads into the streets. *Bonus points if you're fast.*

**Stage 2: Ricardo Port.** The trail leads to the docks, where the Gel is being loaded onto ships at sunset. Leopards prowl the container stacks, armoured shooters guard the catwalks and tribal warriors brought in from the jungle stand watch. Use the high routes, watch for crossfire and keep moving east.

**Stage 3: Cliffs, Waterfalls and the Jungle.** The source. Leap across stepping stones over churning pools where Gel-fed piranhas wait to strike, swing from jungle vines, and whip through the overgrowth. Everything you've fought so far guards this place. Reach the far side and end it.

## How to play

- **Reach the right edge of each stage** to clear it. The screen counter at the top shows how far you've come.
- **You have 3 lives.** Falling into a pit or water costs a life. After a hit you flash briefly and can't be hurt again until it wears off.
- **Enemies take different amounts of punishment.** Hornets drop in one hit, crawlers and leopards take two, warriors three, and a Gel Brute can take five or more. A health bar appears over anything you've wounded.
- **Melee never runs out.** It hits everything in front of you, cuts down hanging vines and clears leafy walls (they grow back after a few seconds).
- **Guns fire where you aim** with the mouse. Ammo is limited and refills each stage; ammo crates top it up.
- **Explosives** go where you aim and damage everything in the blast. Grenades arc, rockets fly straight and burst on impact.
- **Press Q for your hero's special ability.** The card at the bottom of the screen fills up as it recharges.
- **Swing on vines:** jump near a hanging brown vine and press **E** to grab it. Jump or press E again to let go.
- **Crumbling girders** (the glowing, cracked ones) collapse a moment after you step on them, and rebuild a few seconds later.

### Pickups

| Pickup | Effect |
|---|---|
| Green cross (**Health**) | +100 HP and a short shield that blocks most damage. HP above 100 is banked for your next life. Appears every 25 seconds, but only for 6. |
| Ammo crate | Half a stage's worth of gun ammo and +1 explosive |
| Red crystal (**Overcharge**) | Your gun deals double damage for 8 seconds. Crawlers and Brutes sometimes drop it. |
| Purple hourglass (**Time Dilation**) | Enemies and projectiles move at half speed for 7 seconds |
| Blue wings (**Double Jump**) | Jump a second time in mid-air for the rest of the stage |

### Enemies

![Enemy gallery](docs/screenshots/enemies.jpg)

| Enemy | HP | Where | What it does | Points |
|---|---|---|---|---|
| Spiked Crawler | 40 | Construction Site | Slow, armoured; can drop supplies | 50 |
| Blue Jumper | 30 | Construction Site, Jungle | Bounces at you | 75 |
| Gel Hornet | 20 | Construction Site, Jungle | Weaves through the air in waves | 75 |
| Gel Leopard | 50 | Port, Jungle | Fast, pounces from range | 100 |
| Gel Trooper | 60 | Port | Stands its ground and fires plasma | 100 |
| Bound Warrior | 90 | Port, Jungle | Closes in with a spear, hits hard | 125 |
| Leaping Piranha | 40 | Jungle | Leaps from the water pits and spits plasma | 100 |
| **Gel Brute** | 160 | Every stage | Slow, then charges; the toughest thing in Vice. Drops supplies | 200 |
| **Sentry Drone** | 35 | Every stage | Hovers out of reach and fires aimed shots | 120 |
| **Gel Spitter** | 60 | Jungle | Rooted plant that lobs arcing gel blobs | 110 |

### Scoring

Defeat enemies for points. Clearing a stage awards **1000 / 1500 / 2000**. Clear Stage 1 in under 60, 45 or 30 seconds for a **500 / 1000 / 1200** speed bonus. Finish the whole game without losing a life for a **5000-point flawless bonus**.

## Controls

| Input | Action |
|---|---|
| A / D or arrow keys | Move |
| Space | Jump (again in mid-air with Kira, or after the Double Jump pickup) |
| W / S | Climb ladders; S crouches and crouch-walks |
| E or right mouse | Grab or release a swinging vine |
| Mouse | Aim |
| Left mouse, F or J | Fire the selected weapon |
| 1 / 2 / 3 or mouse wheel | Melee / gun / explosive |
| Q or Left Shift | Hero special ability |
| Esc or P | Pause |
| F11 or Alt+Enter | Toggle fullscreen |
| M | Mute |

Gamepads are supported: left stick moves, A jumps, X fires, B grabs vines, Y uses the special, the bumpers switch weapons and the right stick aims.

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

**Windows (Visual Studio 2022 or newer)**

```powershell
cmake -S . -B build -A x64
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

`game_tests` checks enemy rosters and health, screen persistence, scoring, pickups, lives, aimed shots, ladders, melee hits, spawn placement, crumbling girders, jump rules, stage exits, every hero's weapons and special, and the new enemies' behaviour. `ViceProjectDoom --smoke` runs every stage headless.

## Project layout

| Path | Contents |
|---|---|
| `src/game.h`, `src/game.cpp` | Gameplay simulation (heroes, physics, enemies, weapons, pickups, scoring). Has no rendering dependencies. |
| `src/lore.h` | Hero and enemy backstories for the in-game gallery |
| `src/renderer.*` | Draw lists, shadow pass, HDR targets, bloom, post-processing and particles |
| `src/shaders.h` | Embedded GLSL shaders |
| `src/scene.*` | Stage looks, level geometry, backdrops, hero and enemy models, and effect events |
| `src/audio.*` | Synthesised sound effects and music |
| `src/main.cpp` | Window, camera, input, HUD, menus, hero select and the character gallery |
| `tests/game_tests.cpp` | Headless gameplay tests |
| `tools/embed_assets.py` | Regenerates `src/embedded_assets.h` from `assets/fonts` |
| `.github/workflows/build.yml` | CI build. Pushing a `v*` tag publishes a Windows release. |

## Publishing a release

```bash
git tag v1.1.0
git push origin v1.1.0
```

GitHub Actions builds the Windows executable, runs the tests and attaches `ViceProjectDoom-Windows-x64.zip` to a new release.

## Credits

Designed and developed by **Muhammad Musab Abdullah** ([@M-Musab-A-23](https://github.com/M-Musab-A-23)).

Built with [raylib](https://www.raylib.com/). Fonts: [Orbitron](https://fonts.google.com/specimen/Orbitron) by Matt McInerney and [Rajdhani](https://fonts.google.com/specimen/Rajdhani) by Indian Type Foundry.

## License

MIT, see [LICENSE](LICENSE). raylib is under the zlib license. The Orbitron and Rajdhani fonts are under the SIL Open Font License (`assets/fonts`).
