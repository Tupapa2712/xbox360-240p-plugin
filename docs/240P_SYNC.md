# 240p Sync — true super-resolution timing engine

`240p Sync` is the CRT modeline engine introduced in 240p Dream / `t240.xex` **v3.1**.
It is an original implementation written for the Xbox 360 port. It follows the same
*ideas* as classic modeline generators (monitor ranges, blanking budgets, integer
scaling) but contains **no SwitchRes code** and does not require `switchres.ini` or a
per-game database.

The engine lives in `src/sr_timing.c` / `src/sr_timing.h` and is shared by the plugin
and the PC test harness (`tools/sr_timing_test.c`).

## Why "clock first"

The Xbox 360 does not expose a free-running pixel-clock generator to user code. The
HANA/PLL mode tables are fixed and the kernel video driver only knows the standard
TV modes. What the console *does* generate is a small set of pixel clocks:

| Clock | Native use |
|---|---|
| 13.5 MHz | 480i / 240p |
| 27 MHz | 480p |
| 54 MHz | 2 × 27 MHz |
| 74.25 MHz | 720p |

For a 15 kHz CRT the line rate must stay at ~15.7 kHz. If the clock doubles and the
horizontal total doubles with it, the line rate is unchanged while the number of
pixels per line doubles. That is exactly the CRT Emudriver trick.

The engine therefore works **clock first**: for each available clock it computes the
horizontal total that keeps the requested line rate, then checks whether the active
width plus the minimum blanking fits.

```
htotal  = round(pixel_clock / hfreq)
blank   = htotal - hactive          (must be >= front + sync + back)
```

## Resulting modes (NTSC, 59.94 Hz)

| Output | Pixel clock | H total | Line rate | Status |
|---|---|---|---|---|
| 640x240p | 13.5 MHz | 858 | 15.734 kHz | proven (v3.0) |
| 1280x240p | 27 MHz | 1716 | 15.734 kHz | timing validated, hardware test pending |
| 1920x240p | 54 MHz | 3432 | 15.734 kHz | timing validated, hardware test pending |
| 2560x240p | 54 MHz | 3432 | 15.734 kHz | timing validated, hardware test pending |
| 2560x240p (alt) | 74.25 MHz | 4720 | 15.731 kHz | fallback |

PAL uses the same structure at 15.625 kHz and 50 Hz (312 lines for 288p, 625 for 576i).

The engine validates every mode before returning it: horizontal sync inside the
blanking window, vertical sync inside the total, and line/frame rates inside the
monitor range.

## What is still missing for true 1280/2560 output

The timing math and the mode application are separate problems:

1. **Timing math** — done and covered by the PC test.
2. **CRTC programming** — the horizontal registers have to be written together with
   the vertical 240p trick. The register map is known from libxenon/Xenia:
   - `0x6000` H_TOTAL
   - `0x6004` H_BLANK_START_END
   - `0x6008` H_SYNC_A
   - `0x600C` H_SYNC_A_CNTL
   - `0x6010` V_TOTAL
   - `0x6014` V_BLANK_START_END
   - `0x6018` V_SYNC_A
   - `0x6030` V_SYNC_B / interlace
3. **Frontend surface** — the backbuffer must become 1280/1920/2560 wide and be
   presented 1:1 instead of being downscaled to 640x240.

## Phase 2/3 — implemented in v3.1

`t240.xex` v3.1 can now program the wide raster for real:

| Mode | PLL | ANA profile | H total | Line rate |
|---|---|---|---|---|
| 1280x240 | 27.00 MHz | 480p (`d0..d3`) | 1716 | 15.734 kHz |
| 1920x240 | 74.25 MHz | 720p | 4720 | 15.731 kHz |
| 2560x240 | 74.25 MHz | 720p | 4720 | 15.731 kHz |

The PLL values are the per-mode ANA register dumps captured from real hardware
(registers `0xD0`–`0xD3`). The horizontal registers written are `0x6000`
(H total), `0x6004` (blank start/end) and `0x6008` (sync start/end); the
vertical 240p trick is unchanged.

Every test **auto-reverts after 10 seconds** unless the user presses **A**.
Releasing the test restores the 13.5 MHz ANA profile and the saved 480i
horizontal registers.

PAL variants (`1280/1920/2560 x 288p`, 312 lines at 50 Hz) use the same
structure with `H total 1728` (27 MHz) or `4752` (74.25 MHz).

### Presentation

`crt1to1=yes` makes the core backbuffer the real output width (1280/1920/2560).
No downscale is performed; if the device cannot create that backbuffer the
frontend falls back to 640x240 and the normal super-res downscale path.

### Monitor presets

`sr_timing.c` now provides NTSC, PAL, Generic 15, Arcade 15, Arcade 15 EX and
`sr_monitor_from_range()` for a SwitchRes-style range string:

```
15625-15750, 49.50-65.00, 2.000, 4.700, 8.000
```

Still open: a captured 54 MHz PLL profile (2560x240 would then use the ideal
74.6% active window instead of 54%).

## Internal video-path simulator

`tools/x360_sim.c` models the whole chain on the PC so the timing work can be
validated without the console:

```
core AV info -> frontend width -> 'S240' beacon -> plugin mode
             -> HANA PLL + Xenos CRTC -> 15 kHz signal
```

It checks:

- line rate and frame rate against the selected monitor preset,
- active window (`hactive / htotal`), front porch, sync width, back porch,
- blanking alignment (`hblank_start == hactive`, `hblank_end == htotal`),
- half-line vertical total vs the core refresh,
- which clock profile exists (and therefore which modes cannot be trusted),
- the full decision table for legacy vs 1:1 (`1280/1920/2560`).

Build and run:

```
vcvars32.bat
cl /nologo /W3 /O2 tools\x360_sim.c src\sr_timing.c /Fe"build\x360_sim.exe"
build\x360_sim.exe
```

### What it already found and what was fixed

1. **Refresh matching.** The classic path always used 524 half-lines, i.e.
   60.05 Hz. `sr_timing` now exposes `vhalflines` and `t240.xex` derives it
   from the core fps (`refresh_x100` in the beacon): 525 half-lines for
   59.94 Hz, 524 for 60.05, 625 for 50.00. This removes the +0.19 % drift.
2. **1:1 guard.** The per-game native-width auto would shrink a 1:1
   backbuffer back to 256/320/640. The auto is now skipped when `crt1to1`
   is on, so the global wide width is kept.
3. **PAL 288 was treated as a menu mode** (`b_h > 256`). The threshold is now
   `> 288`, so the 288p backbuffer reaches the plugin.
4. **Half-line clamp for interlaced** modes (480i/576i) was wrong after the
   refresh change; the simulator caught it and it is fixed.

### Known limitation still shown by the simulator

`2560x240` and `1920x240` at 74.25 MHz have 54.2 % and 40.7 % active window.
The ideal is 74.6 %, which needs 54 MHz. There is no captured 54 MHz ANA
profile (`0xD0..0xD3`), so those two modes remain visibly narrower until a
dump is available.

## Phase 1 — read-only diagnostic (v3.1)

`t240.xex` now records the real CRTC state to:

```
Hdd1:\t240_diag.txt
```

For every mode change it writes a line with `0x6000`–`0x6030`, the scaler registers
and the computed modeline proposals. It **never writes video registers** in this
phase. The dump is what lets us derive the exact blank/sync encoding used by the
retail kernel for 480i, 480p and the current 240p mode, instead of guessing.

The file is overwritten on every boot and contains no personal data.

## Phase 2 — 1280x240 from a 480p clock

Once the dump confirms the encoding, the first real experiment is:

1. Boot the console in 480p (27 MHz).
2. Keep the 480p clock, set H_TOTAL to 1716 and the horizontal active width to 1280.
3. Apply the same vertical 240p conversion already used by v3.0 (V_TOTAL 524,
   progressive).
4. Auto-revert to 480i after 10 seconds unless the user confirms with **A**.

This is the safest experiment because it uses a clock the console already generates;
no PLL programming is required.

## Phase 3 — 2560x240

If 1280x240 syncs:

- Try 54 MHz with H_TOTAL 3432 (25% blanking). 54 MHz is 2 × 27 and is the most
  likely PLL step.
- Fall back to 74.25 MHz with H_TOTAL 4720 (46% blanking) if 54 MHz is unavailable.
- The TV may need a small horizontal-size adjustment because the blanking ratio
  changes.

## Phase 4 — frontend

When the raster is confirmed, the frontend switches from "render wide, downscale to
640" to "render wide, present 1:1". The existing per-game width selector already
carries 256/320/640/1280/1920/2560, so the UI does not need a new concept: the same
value becomes the real output width.

## Safety

- The diagnostic phase is read-only.
- Any future mode test auto-reverts after a timeout.
- The panic combo and booting without the plugin remain available.
- Nothing is published until it has been tested on a real CRT.
