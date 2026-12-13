<p align="center">
 
</p>

<h1 align="center">Xbox 360 Native 240p — <code>t240.xex</code> v3.1 &amp; 240p Dream v3.1</h1>

<p align="center">
  <strong>True 240p on a CRT, with automatic resolution, a new interface and working scraping.</strong><br/>
  Created by <strong>tupapa2712</strong>
</p>

---

## What's new in v3.1 — in plain words

**v3.1 is a SwitchRes made for the Xbox 360.** SwitchRes is the tool that works out, game by game, the exact video mode the original hardware used. Until v3.0 the console had to choose one fixed 240p mode and squeeze every game into it. From v3.1 on, 240p Dream calculates each game's real mode and the Xbox 360 sends that to the CRT.

- **The right mode for each game, chosen automatically.** The real number of lines (224, 240, 256 or 288) and the right refresh (60 Hz for NTSC, 50 Hz for PAL). It happens when the game starts; there is nothing to configure.
- **Five screen presets for CRT TVs and monitors:** NTSC, PAL, Generic 15 kHz, Arcade 15 kHz and Arcade 15 kHz EX, plus a custom range of your own.
- **Real PAL: 288p at 50 Hz**, with 240p at 50 Hz as a fallback.
- **Adjust the picture of each game** (height, width, position) and the emulator remembers it.
- **The analog stick can work as a D-pad**, globally or per controller, for classic games. **Off by default:** you turn it on yourself in **Options → Input → "Stick as D-pad (all controllers)"**. Nothing changes until you do.
- **All 33 emulators rebuilt** with the new interface: Xbox Green look, tidy bottom bar and new menus.
- **All 16 languages complete**, with no text cut off at the edges of the CRT.
- **Stealth status always on screen:** green `Stealth Server: OFF`, red `Stealth Server: ON`, plus a reminder to use the included **Aurora Toggle xbGuard v3**.
- **Handhelds look the way they should:** GBA at its real 3:2 shape instead of stretched across the screen.
- **Cleaner, simpler menus.**

### Removed after testing on a real console

- **Wide 1:1 modes (1280, 1920 and 2560 pixels wide).** They existed, but in SD a CRT only receives 640 pixels per line, so anything wider gets squeezed and cannot line up. 640/320/256 wide and 288p PAL do work.
- **Arcade OSD** (a separate calibration screen): it was unreliable and unnecessary — the picture is adjusted in the normal video options.
- **Nova 240p theme:** v3.1 keeps the single Xbox Green look.

How it works internally, plus the tests done without a console: [`docs/240P_SYNC.md`](docs/240P_SYNC.md).

---

## What came in v3.0

### 1. Automatic CRT resolution + real PAL

- When a game loads, 240p Dream reads the core-reported native width and chooses a supported horizontal mode: native `256x240` / `320x240` where applicable, or the nearest supported super-resolution (`640`, `1280`, `1920`, `2560` wide). A global/per-core override still wins.
- That v3.0 selector was a simple picker; the game-by-game SwitchRes-style engine arrived in **v3.1** (see above).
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

**[Aurora Toggle xbGuard v3](https://github.com/Tupapa2712/Aurora-Toggle-xbGuard)** is the companion Aurora script, and it comes inside the ZIP in the `Toggle_xbGuard` folder. It scans `[Plugins]` in `launch.ini`, detects the server in **any** slot (`plugin1`…`plugin5`), disables it for 240p/offline use and restores exactly the same slot and path later. It preserves all other plugins and adjusts `liveblock`, `livestrong`, `fakelive` and `sockpatch`.

The 240p Dream menu shows the current state: **Stealth Server: OFF** in green, or **Stealth Server: ON** in red with a reminder to use Aurora Toggle xbGuard v3.

---

## Download

**[Download the latest release](https://github.com/Tupapa2712/xbox360-240p-plugin/releases/latest)** — `240p-Dream-v3.1.1-Complete-NoROMs-NoBIOS.zip` and `t240.xex`.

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

## v3.1.1 — post-release fix

**Stick as D-pad now works.** In v3.1 the switch could be turned on in **Options → Input** but the game never saw it: most cores read the whole pad in one call (`RETRO_DEVICE_ID_JOYPAD_MASK`) and only the one-by-one path was translated. The four stick directions are now also added to the mask, in every core and in `default.xex`.

It is still **off by default**: nothing changes until you enable **"Stick as D-pad (all controllers)"**. Technical note: [`docs/STICK_AS_DPAD.md`](docs/STICK_AS_DPAD.md).

## Official SHA-256 checksums (v3.1.1)

| File | Size | SHA-256 |
|---|---|---|
| `240p-Dream-v3.1.1-Complete-NoROMs-NoBIOS.zip` | `471,806,568` B | `E9DEDDF11DEF8D0E03E3EF22F7ED5E21852AB95F3C80F1D73E8861633D52D21D` |
| `t240.xex` (v3.1) | `167,936` B | `9BB1D007E610AA23AD1068FB1D8D03B5A37B470932F8B94D183069810010BEFB` |
| `default.xex` (240p Dream v3.1.1) | `8,232,960` B | `1DCE609858F37AA775DA33A5BC3A0F231ACF0C6BA3251ED1B357DB213B935D95` |

Previous releases: **v3.1** `240p-Dream-v3.1-Complete-NoROMs-NoBIOS.zip` `471,805,757` B `D895A864C9EB98C7A2AD9F5EDA249E5EDAF3875CDF6CB5B85590B0553B4A3E29`, `default.xex` `C09099FB60378C15E0B9E52BEDBFC5E2FDE91757BCC0C4C041384D90CBBC6641`; **v3.0** `427,319,541` B `C7C7DAB8613ED0F17726130DBDA56CA60061A24038BF1809A3662CE76E5462FA`.

**No ROMs and no BIOS files are included.**

---

## Support the project

These projects take a lot of time. If 240p Dream is useful to you, please consider supporting future updates and ports for **PlayStation 3, Wii U and original Xbox** on Ko-fi:

https://ko-fi.com/tupapa2712

---

## Credits

- **`t240.xex`:** open-source Xbox 360 240p plugin by **tupapa2712**.
- **`240p Dream`:** CRT-focused fork of **[Salvia 360](https://github.com/danibiker/Salvia)** v1.1.2 by **danibiker**, licensed under **GNU AGPL v3.0**.
- **SwitchRes** by **Antonio Giner (Calamity)**: the modeline approach that v3.1 brings to the Xbox 360.
- Made with the assistance of **DeepSeek**.
