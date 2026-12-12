<p align="center">
  <img src="https://github.com/user-attachments/assets/2a124da0-f82b-4b8a-9a4d-d925871a84e4" alt="240p Dream v3.1 by tupapa2712" width="760" />
</p>

<h1 align="center">Xbox 360 Native 240p — <code>t240.xex</code> v3.1 &amp; 240p Dream v3.1</h1>

<p align="center">
  <strong>True 240p on a CRT, with automatic resolution, a new interface and working scraping.</strong><br/>
  Created by <strong>tupapa2712</strong>
</p>

---

## What's new in v3.1

- **New `240p Sync` timing engine.** A portable, original modeline calculator (no SwitchRes code) that works out the real horizontal and vertical timings for 240p, 288p and 480i from the monitor range and the clocks the Xbox 360 already generates.
- **Monitor presets:** NTSC, PAL, Generic 15 kHz, Arcade 15 kHz, Arcade 15 kHz EX and a custom CRT range.
- **Real 288p PAL at 50 Hz**, with 240p @ 50 Hz as fallback. New CRT resolutions: `640x288`, `320x288` and `256x288`.
- **Per-game geometry:** real height (224/240/256/288), horizontal size %, H/V shift, optional manual modeline and forced clock.
- **Stick as D-pad:** global and per-controller option for classic games, saved to `stickasdpad.ini` so the core process receives it.
- **All 33 cores rebuilt** with the final frontend: Xbox Green theme, corrected bottom info bar, GBA at its real aspect ratio, and the new menus.
- **Complete translations** for all 16 languages.
- **Stealth status always visible:** the menu shows `Stealth Server: OFF` in green or `Stealth Server: ON` in red. When it is on, it also recommends **Aurora Toggle xbGuard**, the companion script that disables and restores the server from Aurora without opening DashLaunch. Detection reads the real `plugin1`…`plugin5` values, ignoring commented or empty slots.
- **UI safe area:** the bottom button bar measures its labels before drawing and splits into two rows when they do not fit, with smaller buttons, wider spacing and a 28 px CRT-safe margin, so no language is cut off on the right.
- **Pixel-perfect handhelds:** GBA (and other ≤160-line cores) now use integer scaling with the correct physical aspect ratio instead of being stretched to the full 640-pixel width. GBA is shown at 480x160 (2x horizontal, 1x vertical), centred with black borders.
- **Cleaner menus** and a single Xbox Green palette.

### Removed after testing on real hardware

- **True 1:1 wide output (`1280x240` / `1920x240` / `2560x240`).** It was implemented and the raster synchronised, but the Xbox 360 15 kHz encoder samples only 640 pixels per line, so wider rasters are compressed or aliased. It cannot work in SD; the option was removed. `640x240`, `320x240`, `256x240` and 288p are real.
- **Arcade OSD** (dedicated calibration screen/pattern) was tested and removed: it was unreliable and unnecessary. Geometry lives in the normal video options.
- **Nova 240p theme** was removed from the list. v3.1 keeps the single Xbox Green palette that v3.0 used.

Technical design, the host-side video-path simulator and the validation plan: [`docs/240P_SYNC.md`](docs/240P_SYNC.md). The simulator (`tools/x360_sim.c`) models the HANA PLL + Xenos CRTC + 15 kHz CRT so the timing chain can be tested without booting the console.

---

## What came in v3.0

### 1. Automatic CRT resolution + real PAL

- When a game loads, 240p Dream reads the core-reported native width and chooses a supported horizontal mode: native `256x240` / `320x240` where applicable, or the nearest supported super-resolution (`640`, `1280`, `1920`, `2560` wide). A global/per-core override still wins.
- This is an Xbox 360-specific automatic selector, **not Antonio Giner's SwitchRes library**: no `switchres.ini`, monitor profiles, per-game database or arbitrary modelines.
- NTSC games use **240p**.
- PAL-timed games (~50 fps) can use **real 288p at 50 Hz** when the TV/console setup supports 50 Hz; otherwise it falls back to **240p @ 50 Hz**.
- `t240.xex` v3.1 handles the PAL raster conversion.
- No manual per-game setup needed.

### 2. New interface and style

- New **Inter SemiBold** font: crisp text at **480i** and **240p**, with ellipsis so long names never run off-screen.
- Smoother sliding selection and faster menus.
- Single green **Xbox** palette and background 6. The 3.0 build had no theme selector; v3.1 keeps that same look.

### 3. Scraping + native settings + easy updates

- **Scrape one game at a time:** press **X** (or **START**) on a game to scrape it, change the search name, delete its scraped data, or delete the ROM.
- **Search and choose:** results show **cover thumbnails**, name, region and system. Select one and it scrapes that exact game. **B** cancels or goes back.
- **Instant refresh:** cover, title screen and synopsis update right after scraping or deleting data.
- **English and US region by default.** Change them in **Options → Scrapper → Other configurations**.
- **Language selector:** English is the default; you can change the menu language in **Options**.
- **Native-fidelity defaults** for PS1, N64, SNES, Genesis, NES, GB/GBA, Atari and MSX. Every option stays editable in **Core Options**.
- **Updating is easy:** just download the new version and overwrite the old folder.

> **Important:** `240p Dream` is **NOT compatible with stealth servers for now**. Disable your stealth plugin in `launch.ini` before opening it, or the console will shut down. `t240.xex` v3.1 still works with stealth servers for **native Xbox 360 and XBLA games only**.

### Disable stealth without opening DashLaunch

**[Aurora Toggle xbGuard](https://github.com/Tupapa2712/Aurora-Toggle-xbGuard)** is a companion Aurora script. v2 scans `[Plugins]` in `launch.ini`, detects the server in **any** slot (`plugin1`…`plugin5`), disables it for 240p/offline use and restores exactly the same slot and path later. It preserves all other plugins and adjusts `liveblock`, `livestrong`, `fakelive` and `sockpatch`.

The 240p Dream menu shows the current state: **Stealth Server: OFF** in green, or **Stealth Server: ON** in red with a reminder to use Aurora Toggle xbGuard.

---

## Download

**[Download the latest release](https://github.com/Tupapa2712/xbox360-240p-plugin/releases/latest)** — `240p-Dream-v3.1-Complete-NoROMs-NoBIOS.zip` and `t240.xex`.

## Install from scratch

1. Copy `t240.xex` to your console, for example `Hdd:\AuroraLaunch\Plugins\t240.xex`.
2. Add it to a free plugin slot in `launch.ini`, for example:
   `plugin3 = Hdd:\AuroraLaunch\Plugins\t240.xex`
3. Reboot the console.
4. Extract `240p Dream` to `Hdd:\Emulators\240p Dream\`.
5. Put your games in `roms\<system>\` and your BIOS files in `system\`.
6. Open **240p Dream** from Aurora.

## Update from an older version

Just download the new version and overwrite the old one. **Your ROMs, BIOS, saves and settings stay exactly where they are.**

1. Download the new ZIP and `t240.xex`.
2. Overwrite your `240p Dream` folder with the new one.
3. Replace the old `t240.xex` in the folder used by `launch.ini`.
4. Reboot the console.

**Check it worked:** open **240p Dream → Options → Video** and confirm it shows **Plugin t240.xex: Active**.

---

## Controls

| Where | Action | Button |
|---|---|---|
| 240p Dream (menus) | Open game actions | **X** or **START** |
| 240p Dream (in-game) | Open/close menu | **Select + Y** |
| 240p Dream (in-game) | Exit to 480i menu | **LB + RB + LT + RT** |
| Native Xbox 360 / XBLA | Toggle 2560x240 ↔ 480i | **LT + RT + L3 + R3** |

## If 240p does not activate

- Use an analog SD cable (not HDMI) and set the cable switch to **TV**.
- Set the console to **480i**.
- Check that **Options → Video** shows **Plugin t240.xex: Active**.
- PAL timing is detected from ~50 fps. If your output supports 50 Hz, PAL games can use real 288p; otherwise they fall back to 240p @ 50 Hz or standard 240p at 60 Hz.

---

## Official SHA-256 checksums (v3.1)

| File | Size | SHA-256 |
|---|---|---|
| `240p-Dream-v3.1-Complete-NoROMs-NoBIOS.zip` | `471,805,757` B | `D895A864C9EB98C7A2AD9F5EDA249E5EDAF3875CDF6CB5B85590B0553B4A3E29` |
| `t240.xex` (v3.1) | `167,936` B | `9BB1D007E610AA23AD1068FB1D8D03B5A37B470932F8B94D183069810010BEFB` |
| `default.xex` (240p Dream v3.1) | `8,232,960` B | `C09099FB60378C15E0B9E52BEDBFC5E2FDE91757BCC0C4C041384D90CBBC6641` |

Previous release (v3.0): `240p-Dream-v3.0-Complete-NoROMs-NoBIOS.zip` `427,319,541` B `C7C7DAB8613ED0F17726130DBDA56CA60061A24038BF1809A3662CE76E5462FA`; `t240.xex` `102,400` B `CAD770C6532E7BA4BB88868BC76F45860F60AB2B93A763B95BD3DF1AC7CA0F1E`.

**No ROMs and no BIOS files are included.**

---

## Support the project

These projects take a lot of time. If 240p Dream is useful to you, please consider supporting future updates and ports for **PlayStation 3, Wii U and original Xbox** on Ko-fi:

https://ko-fi.com/tupapa2712

---

## Credits

- **`t240.xex`:** open-source Xbox 360 240p plugin by **tupapa2712**.
- **`240p Dream`:** CRT-focused fork of **[Salvia 360](https://github.com/danibiker/Salvia)** v1.1.2 by **danibiker**, licensed under **GNU AGPL v3.0**.
- Made with the assistance of **DeepSeek**.
