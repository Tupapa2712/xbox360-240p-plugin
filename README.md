<p align="center">
  <img src="240p-dream/Media/banner.png" alt="240p Dream by tupapa2712 Banner" width="760" />
</p>

<h1 align="center">Xbox 360 Native 240p - <code>t240.xex</code> (v2.40) &amp; 240p Dream (v3.0)</h1>

<p align="center">
  <strong>True 240p analog CRT output for Xbox 360 RGH and BadUpdate + Plug-and-Play Retro Emulator</strong><br/>
  Created by <strong>tupapa2712</strong>
</p>

<p align="center">
  <em>"No matter how much others rely on logic, data, truth, and knowledge, I keep believing in myself."</em>
</p>

<p align="center">
  <img src="240p-dream/Media/cover_front.png" alt="240p Dream Front Cover (by tupapa2712)" width="360" />
  &nbsp;&nbsp;&nbsp;
  <img src="240p-dream/Media/cover_back.png" alt="240p Dream Back Cover" width="360" />
</p>

---

## What is this?

Normally, when you connect an Xbox 360 to a standard-definition tube TV (CRT) using a Component, SCART, or AV cable, the console only outputs a flickering **480i** image.

This free, open-source project unlocks **real 240p output** on Xbox 360 RGH — giving you authentic scanlines, zero flicker, and razor-sharp pixels so retro emulators and Xbox 360 / Arcade games look just like classic consoles on a CRT.

---

## What's New in v3.0

> **Important:** `240p Dream` is **NOT compatible with stealth servers for now**. Disable your stealth plugin in `launch.ini` before opening the emulator, or the console will shut down. `t240.xex` is still compatible with stealth servers for native Xbox 360 and XBLA games.

### Automatic SwitchRes + Real PAL 288p
- **Per-Game SwitchRes (RetroBat style):** Each core is inspected at launch. NTSC games use **240p**, PAL games use **288p**, and the horizontal resolution is picked automatically: native **`256x240` / `320x240`** when the core runs at native width, or **`640`, `1280`, `1920`, `2560 x 240`** super-resolution when the core benefits from it. Nothing to configure per game.
- **True PAL `288p` @ `50 Hz`:** PAL titles now run at 640x288 with **240 game lines 1:1** centered and 24 black lines top/bottom, using the real PAL-50 timing of the console (not PAL-60). Falls back to `240p@50` and then `240p@60` if the TV or cable does not accept it.
- **New config keys:** `dreamSwitchRes=yes` and `dreamPal288=yes` in `salvia.cfg`. Set `dreamPal288=no` to use `240p@50` for PAL games instead.
- **New in `t240.xex` v2.40:** real PAL **288p @ 50 Hz** and **240p @ 50 Hz** fallback for PAL games, plus the existing **2560x240 <-> 480i** toggle for native Xbox 360 and XBLA games.

### Scraper Fix + Per-Game Scraping
- ScreenScraper's API needs **application (developer) credentials** (`devid` / `devpassword`) on top of your personal account. **No credentials are included in this repository or in the release ZIP.** Enter your own free developer credentials in **Options -> Scrapper -> Other configurations** (`ScreenScraper Developer ID` / `ScreenScraper Developer Password`) or in `salvia.cfg` (`scrapDevId=` / `scrapDevPass=`). They are free and requested on the ScreenScraper forum (`frub=12`).
- **Default language is English** and the default ScreenScraper region is **United States (US)**. Both can be changed at any time in **Options -> Scrapper -> Other configurations**; all 16 menu languages remain available.
- **Scrape one game at a time:** press **`X`** on a game in the list to re-scrape only that game (forces a fresh download and overwrites old data), or use **Options -> Scrapper -> Scrape this game** from the in-game menu.
- **Delete scraped data:** **`START` twice** on a game to delete only its cover/screenshot/title/synopsis, or **Options -> Scrapper -> Delete scraped data** to wipe the checked systems.
- **RetroAchievements** keeps working as before; it does not need developer credentials.
- Scraping multiple systems now waits for the image queue before switching systems, so covers no longer end up in the wrong `images.bin`.
- After scraping or deleting data, the cover, title screen and synopsis **refresh immediately** without changing games.
### Readable UI on 480i / 240p + Xbox-style theme
- The interface detects the active output resolution and scales itself: **20 px** Inter SemiBold in the 480i menu and **10 px** in 240p in-game menus, using the real overlay size. Long labels are ellipsized so they never run off-screen.
- The **Xbox** background (option **6** in `Options -> Video -> Background`) adds animated wave ribbons, floating particles and a sliding selection bar. The original backgrounds **0-5** remain available.
- **Game actions menu:** press **`X`** (or **`START`**) on a game to open a panel with **Scrape options**, **Scrape this game**, **Delete scraped data**, **Delete ROM** and **Cancel**. Scrape options let you edit the search name, source (ScreenScraper/TheGamesDB), region, language and scrape type. **Search and choose** shows ScreenScraper results with **cover thumbnails**, name, region and system; select one and it scrapes that exact game ID. Results appear as soon as the list arrives, and the covers load in the background. The custom name is stored as `<rom>.scrapname` next to the game.

### Native-fidelity core defaults
- **PlayStation 1:** internal resolution **1x**, **PGXP off** (culling/texture correction off), widescreen off, **PSX dithering on** and 24-bit true colour off, so the console's real 15-bit dithered look is preserved instead of the "clean modern" look.
- **Nintendo 64:** **2x output (1280x240)** by default, glN64, framebuffer emulation on, 2xSaI off and framebuffer filtering on Auto.
- **SNES / SNES 2010:** 4:3, HD Mode 7 off, hi-res blending off, Blargg NTSC off (the CRT already provides composite artefacts), Gaussian audio.
- **Genesis / NES / GB / GBA / Atari / MSX:** modern LCD/ghosting/NTSC/audio "enhancement" filters off by default; native palettes, overscan masked, MSU-1 enhanced audio off and MSX cassette auto-rewind off.
- The settings live in `config/core_*.opt` and remain fully editable from **Options → Core Options**. Nothing is removed from the menus.

### Persistent error log
- Release builds write **`salvia.log`** next to `default.xex` with the session start, warnings and errors (scraper games not found, network failures, etc.). It rotates to `salvia.log.old` at 2 MB, and `crash.log` keeps the exception/call stack if the app crashes.

---

## What's New in v2.30

### 240p Dream (Based on Salvia 360 v1.1.2)
- **Native `256x240` & `320x240` Resolutions (Global & Per-Core):** Alongside super-resolutions (`640x240`, `1280x240`, `1920x240`, `2560x240`), `240p Dream` now supports native **`256x240`** and **`320x240`** output — configurable globally in **Video Settings** or individually per emulator in **Core Options** (applied live and saved per core).
- **Automatic `t240.xex` Detection & `480i` Warning:** The Video menu automatically detects whether `t240.xex` is loaded in memory (showing **Active** vs. **Not Detected**) and displays a clear non-blocking notice warning that output will stay in **480i** instead of **240p** if the plugin isn't loaded.
- **Built-in BIOS Downloader & Updated Cores:** Includes a built-in **BIOS downloader** plus updated cores (**Snes9x** with MSU-1 audio, **Atari 2600 / Stella 2014**, **blueMSX**, and **mGBA**), ready for CRT out of the box in **`2560x240`** with crisp pixels.
- **Core Options Before You Play:** Configure **Core Options** for all **10 main cores** (PlayStation, Nintendo 64, Snes9x, Snes9x 2010, mGBA, Genesis Plus GX, Nestopia, Gambatte, Stella 2014, and blueMSX) directly from the crisp **480i main menu (`Options → Core Options`)** before launching a game — or in-game anytime with **`Select + Y`**.
- **PlayStation Controller Choice & Vibration:** Choose between **Standard (Digital)** and **DualShock** controllers for PlayStation 1 right from Core Options, and enjoy **controller vibration (Rumble)** in both **PlayStation 1** (with DualShock) and **Nintendo 64**, with automatic vibration stop when pausing or exiting.
- **Improved Nintendo 64 Display:** N64 games now display centered, full-screen, and razor-sharp in `2560x240`.
- **Instant Exit to 480i Menu:** Press **`LB + RB + LT + RT`** inside any retro game to exit straight back to the main menu cleanly in **480i**.

### `t240.xex` Plugin (Native Xbox 360 & XBLA Games)
- **Direct `2560x240` with One Combo:** No external scripts, selectors, or popups needed. Just press **`LT + RT + L3 + R3`** inside any Xbox 360 or Arcade game to switch between **`2560x240`** and **`480i`**.
- **Clean & Lag-Free Switching:** Smooth, stable return to **480i** with zero on-screen popups and zero added input lag.
- **Stealth Server Compatible (Native & XBLA Only):** `t240.xex` works alongside Xbox Live Stealth server plugins (such as **xbGuard**, **Proto**, etc.) when playing **native Xbox 360 and XBLA games**. *(Note: **`240p Dream`** is **NOT** compatible with Stealth servers — disable your Stealth plugin before launching the emulator or the console will shut down.)*

---

## Easy Setup & How to Use

### What You Need
* **Xbox 360 with RGH or BadUpdate** (Kernel **17559**)
* **CRT TV** connected via S-video, Component, SCART, or AV cable (set Xbox display to **480i**)
* **DashLaunch** and **Aurora Dashboard**

> **Stealth Server Compatibility:**
> - **`t240.xex` (Native Xbox 360 & XBLA games):** **Compatible** with Xbox Live Stealth servers (such as **xbGuard**, **Proto**, etc.) when loaded in its own free plugin slot in `launch.ini` (for example, `plugin5`).
> - **`240p Dream` (Retro Emulator):** **NOT compatible with Stealth servers** — launching `240p Dream` with a Stealth plugin active will **shut down the console**. Disable your Stealth server plugin in `launch.ini` before opening `240p Dream`.
> - **Tip (One-Click Toggle from Aurora):** If you don't want to enable and disable your stealth server manually in DashLaunch every time, you can use my Aurora utility script **[Aurora-Toggle-xbGuard](https://github.com/Tupapa2712/Aurora-Toggle-xbGuard)** to toggle it ON/OFF with a single button right from Aurora.
>
> **Note:** No copyrighted ROMs or BIOS files are included in the ZIP. You can use the built-in BIOS downloader in `240p Dream` or add your own legally dumped games and BIOS files.

### Scraper (ScreenScraper) — read this first
`240p Dream` can download covers and metadata from **screenscraper.fr**. RetroAchievements works with just your account, but ScreenScraper requires **two** things:

1. Your personal account: `scrapUser` / `scrapPass`.
2. The **application developer credentials** `devid` / `devpassword`. These are **not** your account: they identify the app and are requested **free** on the ScreenScraper developer forum (`frub=12`).

In `salvia.cfg` fill:

```ini
scrapUser=YOUR_USER
scrapPass=YOUR_PASSWORD
scrapDevId=YOUR_DEV_ID
scrapDevPass=YOUR_DEV_PASSWORD
```

Leave `scrapDevId` / `scrapDevPass` empty only if the build already includes them. Never publish your developer credentials. If the scraper still fails, the credentials are wrong or your daily quota is exhausted.


### 3-Step Installation (first time)
1. **Download the files** from the [Releases](https://github.com/Tupapa2712/xbox360-240p-plugin/releases) page:
   * `t240.xex`
   * `240p-Dream-v3.0-Complete-NoROMs-NoBIOS.zip`
2. **Install `t240.xex`:**
   * Copy `t240.xex` to your console (e.g., `Hdd:\AuroraLaunch\Plugins\t240.xex`).
   * Open **DashLaunch** (or edit `Hdd:\launch.ini`) and assign a free plugin slot: `plugin3 = Hdd:\AuroraLaunch\Plugins\t240.xex`
   * Save and **reboot** your console.
3. **Install `240p Dream`:**
   * Extract `240p Dream` to your emulators folder (e.g., `Hdd:\Emulators\240p Dream\`).
   * Drop your games into the pre-created folders under `240p Dream\roms\<system>\`, and use the built-in BIOS downloader (or copy RetroArch BIOS files into `240p Dream\system\`).
   * Scan your content paths in **Aurora** - cover art, banner, background, and icon load automatically.

### How to update from an older version
1. **Back up your data first:** copy `salvia.cfg`, the `roms` folder, the `system` folder (BIOS) and the `data` folder (saves/states) somewhere safe.
2. **Update the emulator:** extract the new ZIP over your existing `240p Dream` folder, replacing `default.xex`, `assets`, `config` and the core `.xex` files. Keep your own `salvia.cfg`, `roms`, `system` and `data`.
3. **Update the plugin:** replace `t240.xex` in the folder referenced by `launch.ini` (for example `Hdd:\AuroraLaunch\Plugins\t240.xex`). Do not change the plugin slot or path.
4. **Reboot the console** and open `240p Dream`. If you want the new English/US defaults, replace your `salvia.cfg` with `salvia.cfg.example` and rename it to `salvia.cfg`; then enter your ScreenScraper credentials in **Options -> Scrapper -> Other configurations**.

### Quick Controls
| Where | How it Works | Button Combo |
| :--- | :--- | :--- |
| **240p Dream (Emulators)** | **100% Automatic.** Menus stay in clear **480i**; games switch automatically to **240p**. | **`LB + RB + LT + RT`** *(exit game & return to 480i menu)* |
| **240p Dream (In-Game Menu)** | Open the in-game menu anytime (or configure Core Options in 480i before playing). | **`Select + Y`** *(open/close in-game menu)* |
| **Native Xbox 360 / XBLA** | Launch your game from Aurora in **480i**, then toggle in-game. | **`LT + RT + L3 + R3`** *(toggle **`2560x240`** <-> **`480i`**)* |

### Important Tips for Players
1. **Xbox 360 & XBLA loading screens, menus & level changes:**
   - Start native Xbox 360 and XBLA games from Aurora in **480i**, then press **`LT + RT + L3 + R3`** once you are in the game.
   - **If a game gets stuck on a loading screen, menu, or level transition while in 240p:** press **`LT + RT + L3 + R3`** to switch back to **480i** so it can move forward, and press **`LT + RT + L3 + R3`** again once gameplay continues.
2. **Stealth Server Compatibility:** `t240.xex` v2.40 works with Stealth servers (like **xbGuard** or **Proto**) **only for native Xbox 360 and XBLA games**. For **`240p Dream`**, it is **NOT compatible with stealth servers for now** - disable your Stealth server plugin in `launch.ini` first, otherwise the console will shut down when launching the emulator. *(Tip: use **[Aurora-Toggle-xbGuard](https://github.com/Tupapa2712/Aurora-Toggle-xbGuard)** to toggle your stealth server ON/OFF in one click from Aurora without editing DashLaunch manually).*
3. **Turning Off Safely:** Switch back to **480i** before shutting down; if you use the physical power button while in 240p, wait 5-10 seconds for the console to restore 480i and power off cleanly.

---

### Why isn't 240p activating on your console?

If you followed the steps and neither **240p Dream** nor your games switch to 240p, check these 5 common causes:

1. **HDMI or Component cable set to HDTV (480p):** This plugin only works over analog SDTV (480i) output—it does not work over HDMI or HDMI-to-AV/RCA adapters. If you use a Component cable, make sure the physical switch on the connector is set to **TV** (not **HDTV**); otherwise the console outputs 480p and 240p will not activate.
2. **Console set to 50 Hz (PAL-50):** With `t240.xex` v2.40 this is now supported: PAL games can run at real **288p @ 50 Hz**. If your TV/cable rejects 288p, the plugin automatically falls back to `240p@50` and then `240p@60`. For NTSC games, use 60 Hz (NTSC or PAL-60).
3. **Unsupported kernel or motherboard:** It is only tested and supported on **Retail Kernel 17559** (on consoles with a HANA chip such as Slim / Corona). On other kernel versions or older Xenon motherboards (which use the earlier ANA chip), it may not work the same way.
4. **Wrong path or wrong `launch.ini` file:** In the `launch.ini` file your console loads, the plugin path must start with `Hdd:\` (never `Hdd1:\`). Also, if you use USB / BadUpdate methods (such as XeUnshackle or FreeMyXe), a `Usb:\launch.ini` file can take priority over `Hdd:\launch.ini` and prevent the plugin from loading if you edited the wrong file.
5. **Quick way to check if the plugin loaded:** Open **240p Dream** -> **Options** -> **Video** and check that it shows `Plugin t240.xex: Active`. If it says `Not Detected`, the plugin did not load from your `launch.ini`.

---

## Official v3.0 SHA-256 Checksums

<details>
<summary><strong>Click to expand: Official v3.0 SHA-256 Checksums</strong></summary>

| File | Size | SHA-256 |
|---|---|---|
| `t240.xex` (v2.40) | `102,400` B | `F70721ADD6115420FAB1BFF5FA2D358E1BA37B64FD474F064AECBAE2E807135C0` |
| `240p-Dream-v3.0-Complete-NoROMs-NoBIOS.zip` | `427,324,604` B | `2F90FBD8F972996979DC4B86C8A4D3411D20320630650FA499F784CFB7B6740A` |
| `default.xex` (240p Dream v3.0) | `8,200,192` B | `05DFEC36D6FAB93B5AC41B1272BD48F21C010B4401B936B58A97B91AD4494785` |
| `pcsxr-360.xex` (PlayStation) | `23,425,024` B | `BE62C66DE63AE164D5CEEF27A785BD6F3FDFE3C285AB922BCC72272C9FE9C58E` |
| `xbox64.xex` (Nintendo 64) | `9,310,208` B | `07D02E8BFD8FA0D8387D6D5387A9563857F69E94A5FBB4F90756965CA7E800F9` |
| `Snes9x.xex` (SNES MSU-1) | `10,436,608` B | `A42AE31EAE2CC1B50FEB6DAEFAD88C7AD6492E03DD88BD78AB62C96F8FF3A1F8` |
| `Snes9x2010.xex` (SNES) | `10,465,280` B | `83F0035FF2CE1350985EC78EDB8F62C434DD4D45143F769CF925F32FD433DA4A` |
| `Nestopia.xex` (NES) | `11,350,016` B | `73BCA2FFE38DF096130F3B979582655AEB0717137FF48AEE56AF04452B4342B3` |
| `Genesis-Plus-GX.xex` (Genesis/MD) | `12,410,880` B | `33187AB45DEEA22DD9ADCB0847C3D51DC2033CC2E95BD94A6057A7C12DF43FB6` |
| `mgba.xex` (GBA) | `9,973,760` B | `F60F21CF83029257F3B89074C632D423F9AB759463788861088CF2DF41F7F13D` |
| `Gambatte.xex` (GB/GBC) | `9,445,376` B | `1483399553FC248229146B5A193629FE9518BC8D2B5AD0A4F46E88A43A4DF8B5` |
| `stella2014.xex` (Atari 2600) | `9,248,768` B | `02F8B8D88FEF2269E0A113342232027A105F76F65CE94ACA63619C7DD6E057EE` |
| `blueMSX.xex` (MSX/MSX2) | `9,416,704` B | `F3CA6A3078BC5DEA3F6DAE645BD3651E4DF2E712B0918196EC6FEFB2EC92BF91` |

</details>

---

## Building from Source

Requires the **Microsoft Xbox 360 SDK (XEDK)** and full **Visual Studio 2010** (Visual Studio Express is not supported):

```bat
build.bat
```

Outputs `build\t240.xex`.

## License & Credits

- **`t240.xex`:** Open-source Xbox 360 240p DashLaunch plugin by **tupapa2712**.
- **`240p Dream`:** CRT-focused fork of **[Salvia 360](https://github.com/danibiker/Salvia)** (v1.1.2) by **danibiker**, licensed under **GNU AGPL v3.0** (see `LICENSE` and `licenses/`).
