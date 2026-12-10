# Test report — 240p Dream / 240p Sync v3.1

Date: 2026-12-08
Build: local (not published)

## Suites

| # | Suite | What it covers | Result |
|---|---|---|---|
| 1 | `tools/sr_timing_test.c` | Timing engine: NTSC/PAL, 240p/288p/480i/576i, super widths, clocks | **0 failures** |
| 2 | `tools/emu_selftest.c` | Presets, CRT range parser, engine table, refresh matching, frontend→plugin rules, PLL coverage | **49 passed / 0 failed** |
| 3 | `tools/x360_sim.c` | Full video path: PLL + CRTC + 15 kHz signal, active window, porches | **0 FAIL** (only expected geometry notes) |
| 4 | Plugin build (`build.bat`) | `t240.xex` with `sr_timing.c` | **OK** |
| 5 | Frontend build (MSBuild, XDK) | `default.xex` (SDL + libSDLx360 + Salvia) | **OK** |
| 6 | Xenia Canary smoke test | Boots, renders Nova UI, 60 fps, no fatal log errors | **OK** (9.99 % lit, mean 24.9) |

## Bugs found in this pass and fixed

1. **PAL 288p produced an invalid mode.** After adding refresh matching, the
   progressive PAL path derived 625/626 half-lines from a 50.00 Hz target, which
   fell outside the PAL range and made `sr_calc` return no mode for
   `640x288p`/`1280x288p`. Fixed by forcing an even vertical total
   (312 lines → 624 half-lines, 50.08 Hz, the value already proven on hardware).
2. **PAL 1:1 wide was ignored.** With `crt1to1` on, the frontend sends
   `DREAM_CMD_288P` for PAL games. That branch only handled 640x288, so a
   2560x288 backbuffer stayed on the 13.5 MHz raster. Now the 288p command is
   wide-aware and programs 1280/1920/2560x288 when the backbuffer is wide.
3. **Game actions dialog ignored the theme.** It used hard-coded greens;
   now it follows the Nova palette (dark panel, cyan border, blue selection).

## Invariants now covered by tests

- Core width → backbuffer width mapping (256/320/640/1280/1920/2560).
- Beacon width ≥ 1280 selects the wide raster; < 1280 keeps legacy 240p.
- Beacon height 288 selects PAL; > 288 is treated as menu and restores 480i.
- Beacon disappearing (game exit) always restores 480i.
- Refresh matching: 59.94 → 525 half-lines, 60.05 → 524, PAL keeps 624.
- Horizontal blanking: blank starts at the active width and ends at H total;
  sync stays inside the blank window; sync width 3–6 µs; front porch 0.5–3 µs.
- Active window: 1280@27 MHz = 74.6 % (ideal), 2560@54 MHz = 74.6 %,
  2560@74.25 MHz = 54.2 % (known gap until a 54 MHz PLL profile exists).

## Deep simulation (`tools/sim_deep.c`)

### [A] CRTC register round trip + CRT lock model

The tool encodes `0x6000/0x6004/0x6008/0x6010/0x6030/0x6528` exactly like
`t240.c`, decodes them like the Xenos CRTC, and checks blanking, sync,
porches, line rate, frame rate and active window:

| Mode | 0x6000 | 0x6010 | Line rate | Frame rate | Active | Lock |
|---|---|---|---|---|---|---|
| 640x240p legacy | 0x0359 | 0x20B | 15.734 kHz | 60.054 Hz | 74.6 % | LOCK |
| 640x480i | 0x0359 | 0x20C | 15.734 kHz | 59.940 Hz | 74.6 % | LOCK |
| 1280x240p | 0x06B3 | 0x20B | 15.734 kHz | 60.054 Hz | 74.6 % | LOCK |
| 1920x240p | 0x126F | 0x20B | 15.731 kHz | 60.042 Hz | 40.7 % | LOCK |
| 2560x240p | 0x126F | 0x20B | 15.731 kHz | 60.042 Hz | 54.2 % | LOCK |
| 1280x288p PAL | 0x06BF | 0x26F | 15.625 kHz | 50.080 Hz | 74.1 % | LOCK |
| 2560x288p PAL | 0x128F | 0x26F | 15.625 kHz | 50.080 Hz | 53.9 % | LOCK |
| 2560x240 @54 theory | 0x0D67 | 0x20B | 15.734 kHz | 60.054 Hz | 74.6 % | LOCK |

All eight pass the lock model (sync 4.66–4.81 µs, front porch 1.2–1.5 µs,
back porch 9.9–31.8 µs). The long back porch of the 74.25 MHz modes is what
makes their picture narrower: geometry, not a sync error.

### [B] EDRAM budget (10 MiB, 4 KiB aligned)

| Case | Backbuffer | Overlay | Game | RT | Total | % |
|---|---|---|---|---|---|---|
| 640x240 legacy | 0.59 MiB | 3.52 | 0.29 | 0.59 | 4.98 MiB | 49 % |
| 1280x240 1:1 | 1.17 | 3.52 | 0.29 | – | 4.98 | 49 % |
| 1920x240 1:1 | 1.76 | 3.52 | 0.29 | – | 5.57 | 55 % |
| **2560x240 1:1** | 2.34 | 3.52 | 0.29 | – | **6.15** | **61 %** |
| 2560x240 legacy (RT+bb) | 0.59 | 3.52 | 0.29 | 2.34 | 6.74 | 67 % |
| 2560x288 1:1 PAL | 2.81 | 3.52 | 0.35 | – | 6.68 | 66 % |

Worst case uses 67 % of EDRAM, leaving ~3.3 MiB. The 1:1 path never exceeds
61 %, so the wide backbuffer fits.

### [C] 54 MHz PLL study

Captured ANA profiles:

```
13.50 MHz: 00055A9D 001F4A9F 002CFE1F 09832017 0990E00E   (TV)
27.00 MHz: 00055A9D 001F4A9F 002CFE1F 00205218 00115A17   (TV)
74.25 MHz: 00069B18 00069B18 002CFE1F 09832017 0990E00E   (TV)
25.17 MHz: 000562DE 001162DE 002CFE1F 00205218 00115A17   (VGA)
65.00 MHz: 000551D4 000551D4 002CFE1F 00205218 00115A17   (VGA)
79.50 MHz: 000582D8 000582D8 002CFE1F 00205218 00115A17   (VGA)
```

Conclusions from the simulation:

- `d3/d4` select the output path (VGA vs TV), not the clock.
- `d0/d1` is the DVE clock; 13.5 MHz is a 27 MHz DVE clock with 2× pixel
  repetition.
- `d0/d1` is not linear (27 → `00055A9D`, 74.25 → `00069B18`), so **54 MHz
  cannot be interpolated** from the captured dumps.
- 54 MHz is **not an official Xbox 360 mode**, so no dump of it can ever be
  captured from a retail console. It would have to be derived.
- If a 54 MHz profile existed, `2560x240` would be geometrically ideal
  (H total 3432, 74.6 %, 15.734 kHz) and fits in 61 % of EDRAM.

Practical recommendation: `1280x240` (27 MHz) is the only wide mode that is
both ideal (74.6 %) and uses a known-good PLL profile. `2560x240` at 74.25 MHz
works but needs the TV H-size adjustment until a 54 MHz derivation is proven.

## True 1:1 modelines, per-game vertical and geometry (v3.1)

- `sr_timing` now honours an explicit per-game height (224/240/256/288), not
  only the preset maximum, and exposes `h_size_pct`, `h_shift`, `v_shift`.
- `t240.xex` computes the modeline at runtime for native widths 256..1024 and
  programs the real H registers; 1280/2560 keep the captured-clock table.
- Vertical: when a per-game height differs from 240/288, `0x6014` is computed
  with a centred blanking window inside the real total.
- Geometry: `hsize` zooms the active window inside the same H total; `hshift`
  and `vshift` move the sync pulse (image position) without changing rates.
- Per-game file `<rom>.240p` keys:
  `width`, `onetoone`, `pll`, `refresh`, `vertical` (lines), `hsize`, `hshift`,
  `vshift`.

Self test: **73 passed / 0 failed**, including 14 true 1:1 modelines
(256..1024 x NTSC/PAL) and 8 vertical/geometry cases.

## Arcade-OSD, manual modeline, auto scaling and per-system DB (v3.1)

- **Arcade OSD, own full-screen page** (Options > Video > "Arcade OSD"):
  H size, H position, V position, real V lines and test pattern, with its own
  navigation (D-pad adjusts, A saves, X resets, Y toggles the pattern, B exits),
  live application and per-width persistence.
- **Quick geometry entries** in Options > Video: H size (80-115 %), H position
  (±16 px), V position (±8 lines), real V lines (Auto/224/240/256/288) and a
  test pattern (border, 16x12 grid, centre cross, safe area). Every change is
  applied live to the running raster and saved per width in `240p_osd.ini`.
- **Manual modeline** through the per-game file:
  `modeline=320x240,13.5,858,340,403,524`
  (width x height, MHz, H total, hsync start/end, vertical total in half-lines).
  The plugin validates it and programs exactly those registers.
- **Auto scaling**: "Auto (integer fill)" picks the largest supported width
  that is an integer multiple of the core's native width.
- **Per-system database** `240p_db.ini` with `[system]` sections
  (width, vertical, hsize, hshift, vshift, pll, refresh); the per-game
  `<rom>.240p` still overrides it.
- **Display detection**: `XGetVideoMode` exposes current mode, interlace,
  widescreen, refresh and video standard (NTSC/PAL). The SDK does not export
  EDID parsing, so the kernel's reported mode is used instead of raw EDID.

## What simulation cannot cover

- Whether the HANA silicon accepts a derived PLL value (only a real write can
  prove it).
- The TV's own tolerance to long back porches on a given chassis.
- EDRAM tiling rules beyond 4 KiB alignment (Xenos tile placement).
