# AETHERGEAR — Echoes of the Fall

**An original mech JRPG in C++17, built with SDL2 and shipped to the browser as WebAssembly.**

Seventeen memory shards. One Gear. One choice.

> This is an original homage to the presentation and feel of late-90s / early-2000s
> console mech JRPGs. It contains no code, art, music, names, story, or trademarks from
> any commercial game. It is not affiliated with Square, Enix, or any publisher.

Live build: **https://foxgray1101-ship-it.github.io/aethergear/**

---

## What it is

A complete, short JRPG built from scratch:

- **A 3D low-poly plaza** rendered by a software rasteriser (no GPU, no engine, no assets).
- **A story** about Kael, a Gearwright, rebuilding seventeen erased memories before the
  Choir overwrites the world.
- **Seventeen playable memory-shard trials**, one for each genre in the Lantern Arcade:
  football play-calling, ark collection, platforming, action adventure, explore-shooter,
  run-and-gun, boss rush, racing, falling blocks, shooting gallery, beat 'em up, vertical
  shooter, maze bomber, fishing, golf, timing boxing, and a turn-based duel.
- **Turn-based party battles** with Kael, Mira and Sable, plus a separate **Gear / mech
  battle** against the final boss.
- **Letterboxed cinematics** with camera moves, typewriter dialogue, original procedural
  character portraits, speed lines, flashes, film grain and scanlines.
- **Chiptune / synth soundtrack and SFX** synthesised at runtime through SDL audio.
- **Local save** (localStorage in the browser, a file natively) for shards and story flags.

## Controls

| Action | Keys |
|---|---|
| Move | Arrow keys / WASD |
| Confirm / interact / attack | `Z` or `Space` |
| Cancel / secondary attack | `X` |
| Start / menu | `Enter` |
| Abandon a trial | `Esc` |
| Camera (battle) | automatic |


## The loop

1. The opening cinematic plays (skippable with `Enter`).
2. You arrive at the Aether Plaza. Walk to any of the **17 pedestals** and press `Z`.
3. Each pedestal launches a different memory-shard minigame. Win to restore the shard.
4. Five shards wakes the Gear: talk to **Mira** to fight a test battle in it.
5. Ten shards triggers the Choir's second cinematic.
6. All seventeen shards open the north gate. The final battle is a **Gear duel**.
7. Beat the Choir to reach the ending cinematic.

Progress is saved automatically; `CONTINUE` on the title screen resumes from the plaza
with your shards intact.

## The seventeen trials

| # | Trial | Mechanic |
|---|---|---|
| 1 | Gridiron Gauntlet | Four play calls vs a hidden defence, four downs |
| 2 | Testament Trails | Carry pairs of animals to the ark before the storm |
| 3 | Ember Leap | Rooftop platformer with three lives |
| 4 | Crypt of the Ember | Top-down sword combat against three shades |
| 5 | Orbit Hunter | Free-flight cavern shooter; clear six drifters |
| 6 | Jungle Directive | Run-and-gun with jumps and six patrols |
| 7 | Circuit Knight | Match the weapon colour to the boss shield |
| 8 | Turbo Circuit | One lap of the night oval inside forty seconds |
| 9 | Prism Drop | Clear three lines without topping out |
| 10 | Moth Hunt | Three waves, three shells, six hits |
| 11 | Street Scrap | Clear four alley fighters with punch and kick |
| 12 | Star Wing | Down eight descending fighters |
| 13 | Bomb Garden | Plant bombs, clear the hedges, kill two lurkers |
| 14 | River King | Cast, hook, and hold the tension band |
| 15 | Birdie Links | Aim, charge, release, hole out |
| 16 | Punch Clock | Read the wind-up, dodge, counter |
| 17 | Ember Quest | Turn-based duel with attack, magic and mend |

## Build

### Browser (the tested path)

The build uses Emscripten's SDL2 port and outputs a static site into `docs/`:

```bash
EMSDK=/path/to/emsdk ./tools/build_web.sh
python3 -m http.server 8080 -d docs
```

`docs/` is committed so GitHub Pages can serve it with no CI.

### Native desktop

A CMake project is included:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/aethergear
```

Requires SDL2 development headers (`libsdl2-dev`, `SDL2-devel`, or vcpkg/brew). The
browser build is the one verified here; the native target uses the same SDL2 calls.

## How it is made

```
src/
  core.h        math, colours, input, fixed types
  gfx.h/.cpp    framebuffer, 2D primitives, bitmap font, software 3D rasteriser, portraits
  audio.h/.cpp  SDL audio callback, step sequencer, synth SFX
  content.h/.cpp the 17 trial definitions
  game.h        game state, dialogue, save declarations
  world.cpp     Aether Plaza, pedestals, NPCs, gate, interaction
  cinema.cpp    beat-based cinematic player and three original sequences
  battle.cpp    party battle + Gear boss battle
  trials.cpp    trial lifecycle, HUD, result overlay
  trial_a/b/c   the 17 minigames
  main.cpp      SDL plumbing, title, dialogue, save, state machine
tools/
  shell.html    fullscreen browser shell (CRT frame, click-to-begin)
  build_web.sh  Emscripten build
docs/           committed WebAssembly build (GitHub Pages source)
```

- **Renderer:** a 480×270 ARGB framebuffer, scaled to the window with nearest-neighbour.
  Three-dimensional geometry is projected, flat-shaded, fogged and painter-sorted in
  software. The UI and all minigames draw directly into the same framebuffer.
- **Font:** the public-domain `font8x8` bitmap font by Daniel Hepper / Marcel Sondaar.
- **No external runtime:** no images, fonts, audio files, or network requests. Everything
  is generated in code.

## Cinematics — an honest note

The cinematics are **original, stylised, in-engine sequences**: low-poly sets, moving
cameras, letterboxing, typewriter dialogue, procedurally drawn character portraits,
flashes, speed lines, grain, scanlines and colour grading. They are an homage to the
*presentation language* of the era.

They are **not hand-drawn anime**, and they are not comparable to a Production I.G or
Square cutscene. Producing animation of that quality requires a studio, artists and time,
not a procedural renderer. What is here is the best cinematic system that can be built
honestly from code in this project.

## License

MIT — see [LICENSE](LICENSE). Original code, story, characters, art and music.
`font8x8_basic.h` is public domain (Daniel Hepper, based on Marcel Sondaar / IBM VGA).
