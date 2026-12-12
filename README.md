# WHAT REMAINS

A short narrative game about grief, memory, and what you choose to keep.
Written in C++17 with **no art assets** — every pixel, glyph and sound is generated at runtime.

![WHAT REMAINS](docs/screens/title.jpg)

| | |
|---|---|
| ![the hall](docs/screens/r_hall.jpg) | ![the kitchen](docs/screens/r_kit.jpg) |
| ![reading](docs/screens/prose.jpg) | ![the release](docs/screens/release.jpg) |
| ![the study](docs/screens/r_study.jpg) | ![the final choice](docs/screens/e_choice.jpg) |

---

## The idea

You wake in a house you know. Eleven months ago someone stopped being in it.
You can still see the things she left behind, and each one of them gives you a memory.

**You can hold three.**

When a fourth arrives, something has to go. Keeping a memory is what makes a door open:
a room, a hotspot, a piece of the truth. Letting one go closes that door for good — the
game remembers what you released, and the world quietly rearranges itself around it.

The truth is reachable in **three releases**, but only if you choose the right three.
Choose badly and you will still reach an ending. It will just be a different one.

- **KEEP THE TRUTH** — you understand what happened, and carry it. The story ends.
- **LET IT GO** — you close the cupboard, and you wake in the hallway again. Night two
  is shorter, and more certain. Night three tells you what you are doing.

The game is three nights and two endings, not one loop with a counter.

## Playing

| | |
|---|---|
| Move / click | examine a hotspot, choose a memory |
| `1`–`3` | read a memory you are holding |
| `Tab` | move between rooms |
| `Esc` | close |
| `M` | mute |
| `F11` | fullscreen |

## Build

### Windows (MSVC)
```
build.bat
```
Produces `build\WhatRemains.exe`. No dependencies beyond the Windows SDK — no DirectX,
no runtime libraries, no asset pipeline. GDI blits a 1280×720 software framebuffer.

### Windows (MinGW / cross-compile)
```
zig c++ -target x86_64-windows-gnu -std=c++17 -O2 -DNDEBUG \
    -Wl,--subsystem,windows \
    src/platform/win32_main.cpp src/game/game.cpp -o WhatRemains.exe \
    -lole32 -lwinmm -luuid -lgdi32 -luser32
```

### Linux (headless test harnesses only — the game itself is Win32)
```
g++ -std=c++17 -O2 -Isrc harness.cpp src/game/game.cpp
```

## How it is built

Everything is drawn by hand into a `Surface` (a float-addressed BGRA buffer) and then
graded as one image, the way a film is:

- `src/core/math.h` — vectors, colour, easing
- `src/core/surface.h` — anti-aliased primitives: lines, discs, taper, glow, ring, light shafts, bloom
- `src/core/type.h` — a 95-glyph **skeletal vector typeface**, stroked with varying weight and contrast. There are no font files.
- `src/render/scene.h` — four rooms, painted procedurally (silhouette + shell + light source + falloff), then `gradeFrame()`: black lift, split-tone grade, S-curve, grain
- `src/render/ui.h` — the memory rail, prose, hotspots
- `src/render/screens.h` — title, opening, release, endings
- `src/game/script.h` — **all content**: memories, hotspots, gating, endings
- `src/game/game.cpp` — the state machine and the memory mechanic
- `src/platform/win32_main.cpp` — window, DIB, fixed-step loop, WASAPI synthesis

The audio is synthesised too: the rain, the room tone and the release are generated
sample by sample at startup, not loaded.

## Tests

```
sh tests/run_tests.sh
```

Three headless harnesses, no window required:

- `tests/e2e.cpp` — drives the real interface with synthetic clicks and keys through
  a complete playthrough, both endings, and the no-truth path (43 checks).
- `tests/path.cpp` — proves the optimal line is exactly three releases.
- `tests/reach.cpp` — 4,000 randomised playthroughs; asserts no run can be stranded.

## Design notes

The three-slot limit is the game. It was five during development; at five the release
mechanic almost never fired, because there was always room. At three it fires constantly
and every room you open costs you something you were carrying.

The safety property that matters: `Game::checkProgress()` proves after every examine and
every release that at least one hotspot is still reachable under the most generous
possible ordering. If none is, the night ends honestly rather than stranding the player.
4,000 randomised playthroughs produce zero dead ends; the optimal line is 3 releases.

## Licence

MIT — see `LICENSE`.
