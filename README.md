# Aether Knights

A turn-based combat RPG for the Nintendo DS, built bare-metal (no libnds,
no devkitARM). Command a party of three — **Sir Rowan** the Knight,
**Elara** the Wizard, and **Malis** the Sorcerer — through five waves of
monsters and a final boss, **Pyrraxis the Dragon**.

![genre] turn-based tactics · single file ROM · pure C

## The game

- **Party** (top-screen status, bottom-screen sprites and menus):
  - **Sir Rowan** — 50 HP / 8 MP. High attack and defense, slow.
    Actions: Strike, Shield Bash (45% stun), Iron Wall (+8 party defense), Guard.
  - **Elara** — 30 HP / 18 MP. Glass cannon. Actions: Arcane Bolt,
    Fireball, Flame Nova (hits all foes), Guard.
  - **Malis** — 32 HP / 22 MP. Support caster. Actions: Arcane Bolt,
    Chain Bolt (hits two foes), Mend (heals an ally), Guard.
- **Five waves**: Goblins → Goblin/Archer/Skeleton → Skeletons + Dark Adept
  → Ogre + Archer + Dark Adept → **Pyrraxis** (65 HP, Fire Breath, Terrifying
  Roar, enrage below 40% HP).
- Rounds resolve in speed order. Guarding halves incoming damage and
  regenerates +3 HP / +2 MP per round; everyone regenerates +1 MP.
- Fallen heroes revive at 40% HP between waves; survivors heal 25%.

## Controls

| Input | Action |
|---|---|
| Stylus / D-pad ◄ ► | Choose action button (per active hero) |
| A / tap button | Confirm action |
| B | Back from target selection |
| A / stylus | Advance title / wave / result screens |

## Building

The build uses the [zig](https://ziglang.org) C compiler as a cross-compiler
for ARM (`zig cc` targets `arm-freestanding-eabi`), so no devkitPro
installation is needed. Only `python3`, `pip`, `make` and `gcc` (for the host
test suite) are required.

```sh
pip install ziglang
make          # produces build/aether-knights.nds
make test     # runs the host-native battle-logic test suite
make clean    # removes build/
```

`make` compiles the ARM7 and ARM9 binaries separately, links them with the
custom linker scripts in `source/arm7` / `source/arm9`, and assembles the
`.nds` container with `tools/buildnds.py` (header, Nintendo logo, secure-area
and header CRC16s, v1 icon/title banner).

## Running

Copy `build/aether-knights.nds` to a flashcart SD card or open it in an
emulator:

- [melonDS](https://melonds.kuribo64.net/) (recommended)
- [DeSmuME](https://desmume.org/)

The ROM is a standard homebrew image (gamecode `AKNS`, maker `HB`) and needs
no patching.

## Project layout

```
source/
  common.h        shared types + IPC struct (ARM7 ⇄ ARM9 mailbox at 0x027FF000)
  rt/             freestanding runtime: memset/memcpy, __aeabi_* div/mod
  arm7/           ARM7 core: TSC2046 touch over SPI, buttons, PSG sfx, crt0, linker script
  arm9/           ARM9 core: 16bpp framebuffer UI, 8x8 font, game shell, crt0, linker script
  game/           portable battle engine (compiles on host for tests):
                    battle.c  round resolution, AI, damage/crit/stun, RNG
                    data.h    hero/foe stats, action tables, wave definitions
                    sprites.h hand-authored 16x16 sprites + palettes
tools/
  buildnds.py     .nds ROM builder (header, CRCs, banner)
  icon.py         32x32 4bpp icon generator
tests/
  test_battle.c   host-native tests: stat/action validity, damage bounds,
                  100-seed full-playthrough balance simulation
```

## Implementation notes

- **No SDK** — everything is written against raw hardware registers:
  2D bitmap mode 5 on both engines (main = touch screen, sub = top screen),
  busy-wait vblank sync, ARM7-driven touch/audio with a shared IPC struct
  in the last 4 KiB of main RAM.
- **Touch input** is read from the TSC2046 controller over SPI (protocol
  adapted from libnds, zlib license) and calibrated with the firmware
  calibration block at `0x027FFC80`.
- **Sound** is raw PSG (square wave channel 8) with per-effect
  frequency/duty/length envelopes.
- **Battle logic** lives in `source/game/` and has zero hardware
  dependencies, so the whole engine is unit-tested on the host
  (`make test`, ~250k assertions including a 100-seed playthrough bot).

## Credits

- [font8x8](https://github.com/dhepper/font8x8) by Daniel Hepper — public
  domain 8x8 font.
- Touch-screen read algorithm adapted from
  [libnds](https://github.com/devkitPro/libnds) (zlib license, devkitPro).
- Everything else: written from scratch for this project.
