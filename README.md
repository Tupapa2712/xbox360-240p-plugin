<p align="center">
  <img src="240p-dream/Media/banner.png" alt="240p Dream by tupapa2712" width="760" />
</p>

<h1 align="center">Xbox 360 Native 240p — <code>t240.xex</code> v2.40 &amp; 240p Dream v3.0</h1>

<p align="center">
  <strong>True 240p on a CRT, with automatic resolution, a new interface and working ScreenScraper.</strong><br/>
  Created by <strong>tupapa2712</strong>
</p>

---

## Three things in v3.0

### 1. Automatic SwitchRes + real PAL

- NTSC games use **240p**. PAL games can use **real 288p at 50 Hz**.
- The horizontal resolution is chosen automatically per game: native `256x240` / `320x240`, or `640`, `1280`, `1920`, `2560 x 240` when the core benefits from it.
- `t240.xex` v2.40 adds **288p @ 50 Hz** and **240p @ 50 Hz** fallback for PAL games.
- No per-game setup needed.

### 2. New interface and style

- New **Inter SemiBold** font: crisp text at **480i** and **240p**, with ellipsis so long names never run off-screen.
- Smoother sliding selection and faster menus.
- New green **Xbox** theme: option **6** in **Options → Video → Background**. The original themes **0–5** are still there.

### 3. ScreenScraper + native settings + easy updates

- **Scrape one game at a time:** press **X** (or **START**) on a game to scrape it, change the search name, delete its scraped data, or delete the ROM.
- **Search and choose:** results show **cover thumbnails**, name, region and system. Select one and it scrapes that exact game. **B** cancels or goes back.
- **Instant refresh:** cover, title screen and synopsis update right after scraping or deleting data.
- **English and US region by default.** Change them in **Options → Scrapper → Other configurations**.
- **Native-fidelity defaults** for PS1, N64, SNES, Genesis, NES, GB/GBA, Atari and MSX. Every option stays editable in **Core Options**.
- **No credentials are included.** ScreenScraper needs free **developer credentials** (`devid` / `devpassword`), entered in **Options → Scrapper → Other configurations** (`ScreenScraper Developer ID` / `ScreenScraper Developer Password`) or in `salvia.cfg`.

> **Important:** `240p Dream` is **NOT compatible with stealth servers for now**. Disable your stealth plugin in `launch.ini` before opening it, or the console will shut down. `t240.xex` v2.40 still works with stealth servers for **native Xbox 360 and XBLA games only**.

---

## Install from scratch

1. Copy `t240.xex` to your console, for example `Hdd:\AuroraLaunch\Plugins\t240.xex`.
2. Add it to a free plugin slot in `launch.ini`, for example:
   `plugin3 = Hdd:\AuroraLaunch\Plugins\t240.xex`
3. Reboot the console.
4. Extract `240p Dream` to `Hdd:\Emulators\240p Dream\`.
5. Put your games in `roms\<system>\` and your BIOS files in `system\`.
6. Open **240p Dream** from Aurora.

## Update from an older version

### Update the emulator

1. Back up `salvia.cfg`, `roms`, `system` and `data`.
2. Extract the new ZIP over your existing `240p Dream` folder.
3. Replace `default.xex`, `assets`, `config` and the core `.xex` files.
4. **Do not delete** your `roms`, `system`, `data` or personal `salvia.cfg`.
5. To use the new English/US defaults, use the included `salvia.cfg` and enter your ScreenScraper credentials.

### Update the plugin

1. Download `t240.xex`.
2. Replace the old one in the folder used by `launch.ini` (for example `Hdd:\AuroraLaunch\Plugins\t240.xex`).
3. Keep the same plugin slot and path.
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
- On a PAL console, 50 Hz and 288p are supported; if the TV rejects 288p it falls back to 240p@50 and then 240p@60.

---

## Official SHA-256 checksums (v3.0)

| File | Size | SHA-256 |
|---|---|---|
| `240p-Dream-v3.0-Complete-NoROMs-NoBIOS.zip` | `427,324,604` B | `2F90FBD8F972996979DC4B86C8A4D3411D20320630650FA499F784CFB7B6740A` |
| `t240.xex` (v2.40) | `102,400` B | `F70721ADD6115420FAB1BFF5FA2D358E1BA37B64FD474F064AECBAE2E807135C0` |
| `default.xex` (240p Dream v3.0) | `8,200,192` B | `05DFEC36D6FAB93B5AC41B1272BD48F21C010B4401B936B58A97B91AD4494785` |

**No ROMs, no BIOS files and no account credentials are included.**

---

## Credits

- **`t240.xex`:** open-source Xbox 360 240p plugin by **tupapa2712**.
- **`240p Dream`:** CRT-focused fork of **[Salvia 360](https://github.com/danibiker/Salvia)** v1.1.2 by **danibiker**, licensed under **GNU AGPL v3.0**.
