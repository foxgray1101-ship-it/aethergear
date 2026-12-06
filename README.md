# AETHERGEAR — Echoes of the Fall

**An original open-air action-adventure in C++17 / SDL2, shipped to the browser as WebAssembly.**

Seventeen memory shards. One Gear. One choice.

Live build: **https://foxgray1101-ship-it.github.io/aethergear/**

> Original work. No code, art, music, names, story or trademarks from any commercial
> game are used. It is not affiliated with any publisher.

---

## What changed in this version

The game has been rebuilt around the language of familiar console adventures:

- **Zelda-style combat and exploration** — hearts, sword combo, hold-to-shield, dodge roll
  with invulnerability frames, lock-on targeting, enemy wind-ups, a heart-container chest,
  a pond, a forest, day/night, and a plaza full of memory pedestals. **Enemy contact now
  opens a duel instead of draining life**: lock on, erase the Hollow, and it is gone for
  good. Defeated enemies never respawn — not after 10 seconds, not after you fall, and not
  after you reload a save.
- **Elder Scrolls-style guidance** — a top compass with a gold quest marker, a live
  minimap, a quest tracker, context prompts, and a four-tab **Journal** (Quest, Shards,
  Controls, Map) that pauses the world.
- **Mario-style movement** — acceleration and friction instead of instant snapping,
  sprint with stamina, a readable jump arc, snappy collision, and responsive platforming
  in the trials.
- **Clear onboarding** — a HOW TO PLAY screen, a first-run control toast, signposts with
  real tips, "Heart Container" and "Shard Restored" banners, and an explicit objective at
  every stage.
- **Fixes** — the 3D camera basis was corrected so **right is right**; contact starts a
  fight instead of passive damage; defeated Hollows are permanently erased with no respawn
  (persisted in the save); cinematic skipping works; Continue resumes correctly; death
  returns you to the plaza without losing shards or reviving erased enemies; attacks and
  damage have hit feedback; interaction is context-sensitive; every trial is retryable.

### Design references

These shaped the *conventions*, not the content:

- Elder Scrolls topic — open exploration, compass, journal and quest tracking:
  <https://github.com/topics/elder-scrolls>
- Zelda topic — hearts, lock-on, shield, dodge, dungeons/items, chest rewards:
  <https://github.com/topics/zelda>
- PlayMario HTML5 client — snappy platformer movement, jump feel, level readability:
  <https://playmario.github.io/HTML5_Client/>

No assets, code, names, level data or trademarks from those games are included.

## What it is

A complete, short action JRPG built from scratch:

- **A 3D low-poly Aether Plaza** rendered by a software rasteriser (projection, flat
  shading, fog and painter sorting at 480×270). Day fades to dusk to night; stars, sun and
  moon move; torches and crystals glow.
- **Third-person action combat** — lock on with `C`, strike with `Z` (three-hit combo),
  hold `X` to shield, tap `X` while moving to roll through attacks, sprint with `Shift`,
  and jump with `Space`. Enemies patrol and chase; getting close starts a **duel** with a
  dedicated HUD, enemy health bar and locked camera. Win and the Hollow is erased
  permanently. You have six hearts and a stamina bar.
- **An explorable plaza** — 17 memory pedestals in a ring, Mira and Sable by the fountain,
  a stone path to the north gate, a pond, a forest of low-poly pines, rocks, signposts,
  a hidden heart-container chest, roaming Hollows, and collectible aether motes.
- **Seventeen memory-shard trials** — football play-calling, ark collection, platforming,
  action-adventure, explore-shooter, run-and-gun, boss rush, racing, falling blocks,
  shooting gallery, beat ’em up, vertical shooter, maze bomber, fishing, golf, timing
  boxing, and a turn-based duel.
- **Turn-based party battles** with Kael, Mira and Sable, plus a separate **Gear / mech
  battle** against the final boss.
- **Letterboxed cinematics** with camera moves, typewriter dialogue, original procedural
  character portraits, speed lines, flashes, grain and scanlines.
- **A runtime-synthesised soundtrack and SFX** through SDL audio.
- **Local save** (localStorage in the browser, a file natively) for shards, hearts and
  story flags.

## Controls

| Action | Keys |
|---|---|
| Move | Arrow keys / WASD |
| Attack / interact / read | `Z` |
| Shield (hold) | `X` |
| Dodge roll | tap `X` while moving |
| Lock on / release | `C` |
| Jump | `Space` |
| Sprint | `Shift` |
| Journal / pause | `Esc` or `Enter` |
| Enter a trial | `Z` at a pedestal |
| Skip cinematic | `Enter` (after 2s) |
| Mute | `Esc` on the title screen |

## The loop

1. Opening cinematic (skippable).
2. The Aether Plaza. The **compass** marks the nearest unlit pedestal; the **minimap**
   shows pedestals, enemies, NPCs and the heart chest.
3. Walk to a pedestal and press `Z` to play its memory trial. Win to restore the shard.
   Lose or abandon and you can retry immediately; shards are never lost.
4. Five shards wakes the Gear: talk to **Mira** for the test battle.
5. Ten shards triggers the Choir's second scene.
6. All seventeen shards open the north gate. The final duel is fought in the **Gear**.
7. Beat the Choir for the ending cinematic.

Open the **Journal** at any point for the current objective, the shard grid, the full
control list, and a large map with a legend.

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

`docs/` is committed so GitHub Pages serves it with no CI.

### Native desktop

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/aethergear
```

Requires SDL2 development headers. The browser build is the verified target.

## How it is made

```
src/
  core.h        math, colours, input, fixed types
  gfx.h/.cpp    framebuffer, 2D primitives, bitmap font, software 3D, portraits
  audio.h/.cpp  SDL audio callback, step sequencer, synth SFX
  content.*     the 17 trial definitions
  game.h        game state, dialogue, save declarations
  world.cpp     plaza state, movement, combat, enemies, interactions, quest logic
  world_draw.cpp  day/night sky, low-poly scene, projected labels
  hud.cpp       hearts, stamina, compass, minimap, prompts, toasts
  journal.cpp   four-tab pause journal and large map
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

- **Renderer:** 480×270 ARGB framebuffer, scaled nearest-neighbour. 3D geometry is
  projected, flat-shaded, fogged and painter-sorted in software; UI and trials share it.
- **Font:** public-domain `font8x8` by Daniel Hepper / Marcel Sondaar.
- **No external runtime:** no images, fonts, audio files, or network requests.

## Cinematics — an honest note

The cinematics are **original, stylised, in-engine sequences**: low-poly sets, moving
cameras, letterboxing, typewriter dialogue, procedurally drawn character portraits,
flashes, speed lines, grain, scanlines and colour grading.

They are **not hand-drawn anime**, and not comparable to a studio-produced cutscene. That
requires artists and production time, not a procedural renderer. What is here is the best
cinematic system that can be built honestly from code in this project.

## License

MIT — see [LICENSE](LICENSE). Original code, story, characters, art and music.
`font8x8_basic.h` is public domain (Daniel Hepper, based on Marcel Sondaar / IBM VGA).
