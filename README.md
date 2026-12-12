# BURN RATE

**A neon arena survival game where time is your health, your ammo, and your undo button.**

You start with **60 seconds**. Every shot spends milliseconds. Every hit costs seconds.
Every kill refunds time. When the clock hits zero, you are dead.

There are no image files, no sound files, no 3D models, no engine. Every pixel is drawn by
software rasterisation, every sound is synthesised from sine/square/noise generators, and the
whole thing is ~4,000 lines of C++ that compiles to a single 650 KB `.exe` with no dependencies.

![Gameplay](docs/screenshots/gameplay.png)

> **Play it now:** `dist/BurnRate.exe` — 644 KB, double-click, no installation, no runtime.
> (Windows 10/11 64-bit. Built and shipped straight from this repo.)

---

## The pitch

Most arena shooters give you a health bar. BURN RATE gives you a **clock**, and the clock is
tied to *everything*:

| Action | Time effect |
|---|---|
| Fire a shot | −0.045 s |
| Take a hit | −4.5 s |
| Enemy touches you | −6.0 s |
| Kill anything | +0.22 s to +3.4 s (scaled by upgrade) |
| Graze an enemy bullet (near miss) | +0.02 s |
| Clear a wave | +6 s to +8 s |
| Passive bleed | −0.035 s/s (rises with wave) |
| **Rewind** | **−4 s to undo the last 1.2 s of the fight** |

That last mechanic is the hook. Rewind isn't a "take back a mistake" button with no cost —
it *burns* the resource you're trying to protect. It's a genuine gamble: half a second of
safety against four seconds of runway. It also refills per wave (2 charges), so the game is
about deciding *when* you've already lost the exchange.

The design consequence: **you cannot turtle**. Sitting still and not shooting is safe but
your clock still bleeds. Playing aggressively refunds time through kills. The game pushes you
forward constantly.

---

## Controls

| Input | Action |
|---|---|
| `WASD` / arrows | Move |
| Mouse | Aim |
| Left click (hold) | Fire |
| `Space` | Dash (brief invulnerability, 1.5 s cooldown) |
| `Shift` | **Rewind** — burn 4 s to undo the last 1.2 s |
| `1` `2` `3` / click | Choose upgrade between waves |
| `Esc` | Back / quit to title |
| `F11` | Fullscreen |
| `M` | Mute |

---

## Build

### Windows (the target platform)

**Option A — Visual Studio (easiest)**

1. Install [Visual Studio 2022 Community](https://visualstudio.microsoft.com/) and select the
   **"Desktop development with C++"** workload.
2. Open this folder in Visual Studio (**File → Open → Folder**).
3. Set the launch item to `BurnRate.exe` and press **F5**.
   Visual Studio picks up `CMakeLists.txt` automatically.

**Option B — command line**

```bat
build.bat
```

That script finds CMake, configures, builds Release, and copies the binary to `BurnRate.exe`.

Manual equivalent:

```bat
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Release
```

**Option C — MinGW-w64**

```bat
g++ -std=c++17 -O2 -mwindows src\platform\win32_main.cpp src\sim\sim.cpp ^
    -o BurnRate.exe -lgdi32 -luser32 -lole32 -lwinmm -luuid -static
```

The result is a single self-contained exe. No DLLs, no runtime to install, no assets folder.

### Linux / macOS (for development, testing and balance work)

The game itself is Win32, but the *simulation and renderer* are platform-free, so you can run
and screenshot it headless:

```bash
g++ -std=c++17 -O2 tools/preview.cpp src/sim/sim.cpp -o preview
./preview 20 frames 120        # dump 20 frames every 120 ticks into frames/
```

`tools/showcase.cpp` renders a controlled scene (every enemy, menu, death screen) for art review.

---

## Architecture

```
src/
  core/
    common.h      vector math, colour packing, deterministic xorshift RNG
    canvas.h      software rasteriser: discs, lines, rings, polys, bloom, grain
    font.h        hand-authored 5x7 bitmap font (95 glyphs, no font files)
  sim/
    sim.h/.cpp    ALL gameplay. no platform code. deterministic. rewindable.
  render/
    render.h      draws the sim. procedural geometry only.
  audio/
    audio.h       procedural synth: 40 voices + adaptive musical bed
  platform/
    win32_main.cpp  Win32 window, DIB blitting, WASAPI audio, input, save file
tools/
  preview.cpp     headless bot that plays the game and dumps frames
  showcase.cpp    controlled art-review scene
```

### Why it is built this way

**The simulation is separate from the platform.** `World` is plain data. `worldStep()` takes a
`World` and an `Input`, mutates it, returns nothing. No `sleep`, no `GetTickCount`, no globals.
This is what makes the game *testable*: `tools/preview.cpp` drives the real game with a bot at
120 Hz on a machine with no GPU and no Windows, and I used it to tune wave pacing and prove the
rewind mechanic was balanced (bot survived 178 s without rewind, 257 s with).

**Fixed timestep.** The sim always advances in 1/120 s slices, with an accumulator and a 10-step
catch-up cap. Physics never depends on framerate. This matters for a game about milliseconds.

**Determinism enables rewind.** The RNG is a seeded xorshift, and all state lives in POD structs,
so the game can memcpy a `Snapshot` of the entire world 60 times a second into a ring buffer.
Rewind is literally restoring a struct. No special-case "undo the last hit" hacks.

**Software rendering is not a limitation here.** The whole aesthetic is additive neon geometry
on black — exactly what a CPU rasteriser does well, and it keeps the binary tiny and dependency
free. If you later want real GPU particles or shaders you can swap `canvas.h` for D3D11 without
touching a line of gameplay code.

**Procedural audio.** `audio::sfx()` and the heartbeat bed are pure DSP. The tempo rises from
52 BPM to 150 BPM as your clock drains, and the music tracks *tension* rather than a loop — so
the game literally sounds like it's running out of time.

### Performance

At 1280×720 with bloom the renderer costs roughly 2–4 ms/frame on a mid-range CPU core, and the
simulation under 0.3 ms per tick including snapshotting. It comfortably holds 60+ FPS on
anything from the last decade, and the loop caps itself rather than spinning the CPU.

---

## What's in this slice

- 8 enemy types with distinct movement and attack patterns (Drone, Lancer, Splitter → Shard,
  Orbiter, Sentinel, Warden, and a boss: **The Hourglass**)
- 12 stackable upgrades with ranks, gated by wave
- Wave scaling with a boss every 5 waves
- Combo multiplier, graze system, time-refund economy
- Rewind with snapshot ring buffer
- Full HUD: clock dial, dash meter, rewind charges, combo, score
- Title, help, upgrade and death screens
- Procedural audio with adaptive tension
- Persistent best score in `%APPDATA%\BurnRate\profile.cfg`

## What it needs before a store page

Honest list, in order of impact:

1. **Feel pass.** Screen shake curving, hitstop length, muzzle kick, dash afterimages — the
   difference between "prototype" and "shipping" is almost entirely here.
2. **More content.** 12 upgrades is thin. Target 30+, plus relic-style modifiers and a
   meta-progression layer that unlocks new starting conditions (that's what keeps roguelites alive).
3. **Keyboard/gamepad aim.** Mouse aim is great, but Steam Deck and couch players need it.
4. **Audio mix.** Compressor + limiter, separate SFX/music buses, and about 3× more SFX variety.
5. **Settings + accessibility.** Volume, screen shake toggle, colourblind-safe palette,
   rebindable keys, framerate cap.
6. **Steam integration.** Achievements, cloud saves, leaderboards via Steamworks.
7. **Store assets.** Capsule art, trailer, GIFs — these *will* need an artist even though the
   game doesn't.

## License

MIT — see `LICENSE`. Use it, learn from it, ship your own thing.

## Screenshots

| | |
|---|---|
| ![Title](docs/screenshots/title.png) | ![Upgrades](docs/screenshots/upgrades.png) |
| Title screen | Between-wave upgrade draft |
| ![Death](docs/screenshots/death.png) | ![Gameplay](docs/screenshots/gameplay.png) |
| Run summary — note the time economy breakdown | Wave 4 with a Warden, Sentinels and an Orbiter |

## Note on the name

`BURN RATE` is a working title. Check trademark availability before publishing.
