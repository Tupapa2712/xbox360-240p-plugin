# Stick as D-pad (input) — how it works and why it did nothing

**Status:** fixed in source (v3.1 → post-release fix), pending rebuild of the emulator cores.
**Default:** OFF. The player enables it in **Options → Input → "Stick as D-pad (all controllers)"**
(or per controller in the controller options).

## What the option does

When it is ON, the four directions of the left stick are reported to the core as the D-pad
(`RETRO_DEVICE_ID_JOYPAD_UP/DOWN/LEFT/RIGHT`). It is meant for classic games that only read the
D-pad, so they can be played with the analog stick.

Sources of the value, ORed together per port (`retro_input_state`, `src/salvia.cpp`):

1. `mapperCore.stickAsDpad[port]` — per controller, comes from the `stick=` key of `retropad.ini`/`.joy`.
2. `configMain[cfg::stickAsDpad]` — the global switch in Options → Input, saved in `salvia.cfg`.
3. `stickasdpad.ini` in the app folder — a single `0`/`1` that the menu writes when the global
   switch changes, re-read by the core every second so the change reaches a running game.

## The bug

`retro_input_state` has two ways to answer a JOYPAD query:

- **one id at a time** — `input_state_cb(port, RETRO_DEVICE_JOYPAD, 0, RETRO_DEVICE_ID_JOYPAD_LEFT)`
- **the whole pad in one call** — `id == RETRO_DEVICE_ID_JOYPAD_MASK`

Up to v3.1 the stick check only ran on the first path. Almost every modern core (Snes9x, Genesis
Plus GX, Nestopia, FCEUmm, mGBA…) reads the pad with `RETRO_DEVICE_ID_JOYPAD_MASK`, so the stick
was never translated into D-pad bits: the menu showed the option ON and the game still only
answered to the real D-pad.

## The fix

The four directions are now computed once at the top of the JOYPAD branch and:

- returned directly for the one-by-one path, as before;
- **ORed into the mask** when the core asks for `RETRO_DEVICE_ID_JOYPAD_MASK`.

See the `stickLeft / stickRight / stickUp / stickDown` block in `src/salvia.cpp`.

Nothing changes for players who do not enable the option: `stickAsDpad` defaults to `false`
(`cfgloader.cpp` and `t_joy_mapper`), and no file is written unless the menu switch is used.

## Building the fix (pending)

The input code lives in **every** core `.xex` plus `default.xex`, because each core is a full
frontend build with one libretro core linked in. So the fix only reaches the console when those
binaries are rebuilt with this source. Rebuilding `t240.xex` alone is not enough (that is the
240p plugin, unrelated to input).

## Workaround without rebuilding (used on a real console)

The same effect can be produced entirely from configuration, because the analog remap turns
stick directions into hat positions, and hats are read by *both* input paths:

```
[RETROPAD_LIST]
hats=-1,4,7,-1,5,-1,-1,-1,6,-1,-1,-1,-1,-1,-1,-1
anlg=2002,2008,2001,2004,5,4,6,7     ; left stick -> D-pad hats
```

`2000 + h` is `ANALOG_DST_HAT_BASE + h`, where `h` is the SDL hat value the D-pad uses
(1 = up, 2 = right, 4 = down, 8 = left on the Xbox 360 pad). Slots are the eight physical stick
directions in the order `JOY_AXIS1_RIGHT, _LEFT, _UP, _DOWN, JOY_AXIS2_*`.

Caveat: with this remap the left stick is **always** a D-pad and stops sending analog values, so
it breaks analog games (PSX, N64, racing). It is a stopgap, not the release behaviour; once the
cores are rebuilt, restore the original `retropad.ini` and use the menu option instead.
