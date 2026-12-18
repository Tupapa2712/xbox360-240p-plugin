<p align="center">
  <strong>240p Dream v3.2</strong><br/>
  True 240p for Xbox 360 on a CRT TV - emulators plus <code>t240.xex</code>
</p>

<p align="center">
  Created by <strong>tupapa2712</strong><br/>
  Made with the assistance of <strong>DeepSeek</strong>
</p>

---

## What is this?

**240p Dream** lets you play retro game emulators on an Xbox 360 connected to a CRT TV with real 240p output: a clear, steady picture with real scanlines.

The download also includes **`t240.xex`**, a small plugin that turns on 240p in native Xbox 360 and Xbox Live Arcade games.

**No ROMs, BIOS files or passwords are included.** You add your own games and BIOS files.

---

## What's new in version 3.2 (plain words)

Version 3.2 is a free update for the plugin **`t240.xex`** and adds an easy button editor on the console. The emulator menus are the same as version 3.1.1.

- **You can now choose your own button combination.** In native Xbox 360 / XBLA games, the plugin switches between 240p and normal TV mode with a button combination. The default is still **LT + RT + L3 + R3**, but you can change it (for example `START + BACK`, or any buttons that suit your arcade stick). If you do not change anything, it works exactly as before.
- **New helper on the console: T240Combo.** Open it from Aurora's **Scripts** menu and pick the option you like:
  - **Detect from controller** — the easiest one. Tap **A** to close the message, then press and hold the buttons you want for about **1 second**. T240Combo catches them and saves them. No typing and no file editing.
  - **Choose from list** — pick one of 8 ready-made combinations.
  - **Create custom combo** — type the buttons with the on-screen keyboard.
- **It works with any buttons on your pad**, including arcade sticks and third-party controllers used with AnyLink360. Short taps are ignored on purpose, so a normal button press will not save by accident.
- **T240Combo starts in English by default** and can be switched to 16 languages from its own menu.
- **AnyLink360 controllers now work.** If you use AnyLink360 for Bluetooth or USB controllers, your controllers now respond in 240p Dream, in native / XBLA games and in T240Combo detection. You do not need to change anything in AnyLink.
- **The picture no longer looks too bright.** `t240.xex` now respects the brightness / black level you set on your console. The old behaviour could make the picture look washed out or brighter than normal.
- **Everything from versions 3.1 and 3.1.1 is included:** automatic picture size for each game, real PAL 288p, "Stick as D-pad" (off by default), the new clean interface and 16 languages.

> Detection needs the new **`t240.xex` v3.2** included in this download. If the console still has the previous plugin loaded, T240Combo tells you clearly; just install the new `t240.xex` and reboot. **Choose from list** and **Create custom combo** work with older plugins too.

Want the long, technical version of these changes? See [`docs/t240_combo.md`](docs/t240_combo.md), [`docs/ANYLINK_COMPAT.md`](docs/ANYLINK_COMPAT.md) and [`docs/240P_SYNC.md`](docs/240P_SYNC.md).

---

## Download

Download the latest release from GitHub:

**https://github.com/Tupapa2712/xbox360-240p-plugin/releases/latest**

Look for these files:

| File | What it is |
|---|---|
| `240p-Dream-v3.2-Complete-NoROMs-NoBIOS.zip` | Everything: the emulators, `t240.xex`, T240Combo and Toggle_xbGuard |
| `t240.xex` | Only the plugin, if you just want to replace the old one |
| `240pDream_Installer.exe` | The easy PC installer, if you prefer not to copy files by hand |

Direct download of the PC installer: **https://github.com/Tupapa2712/xbox360-240p-plugin/releases/latest/download/240pDream_Installer.exe**

---

## What you need

- An Xbox 360 with **RGH, JTAG, BadUpdate or another mod** that can run DashLaunch and Aurora.
- **DashLaunch** and **Aurora** installed on the console.
- A **CRT TV** connected with an SD cable (AV, SCART, S-Video or Component). HDMI does not work for 240p.
- The console set to **480i** in the Xbox display settings.
- The **HDD1** drive on the console (where Aurora and your emulators live).

---

## First-time install - step by step

You can copy the files with any FTP program, or with the **PC installer** described further down. The manual steps are:

1. **Unzip the download** on your computer. You will see these folders:
   - `240p Dream` → the emulators and their files.
   - `T240Combo` → the button helper you open from Aurora (optional but recommended).
   - `Toggle_xbGuard` → a helper to turn off a stealth server (see the Stealth section below).
2. **Copy the `240p Dream` folder** to `Hdd1:\Emulators\`. After copying, the emulator's main file should be at `Hdd1:\Emulators\240p Dream\default.xex`.
3. **Copy `t240.xex`** from `240p Dream\plugin\t240.xex` to `Hdd1:\plugins\t240.xex`. Create the `plugins` folder if it does not exist yet.
4. **Tell DashLaunch to load the plugin.** On your computer, open the file `launch.ini` on the root of `Hdd1:` with Notepad. Find the `[Plugins]` section and add the plugin in a free slot. For example:

   ```ini
   [Plugins]
   plugin4 = Hdd:\plugins\t240.xex
   ```

   Use any free slot from `plugin1` to `plugin5`. Do not overwrite a line that belongs to another plugin. If `plugin4` already has another line, use `plugin1`, `plugin2`, `plugin3` or `plugin5` instead. Save the file.
5. **(Recommended) Copy the `T240Combo` folder** to `Hdd1:\AuroraLaunch\User\Scripts\Utility\T240Combo\`. If your Aurora is in `Hdd1:\Aurora\` instead, copy it to `Hdd1:\Aurora\Scripts\T240Combo\`.
6. **Put your games** in `Hdd1:\Emulators\240p Dream\roms\<system>\` (for example `roms\snes\`) and your BIOS files in `Hdd1:\Emulators\240p Dream\system\`.
7. **Reboot the console.** Open Aurora, then open **240p Dream**.
8. **Check it worked:** inside 240p Dream, open **Options → Video**. It should say **Plugin t240.xex: Active**.

> **Important:** if a stealth server is active in `launch.ini`, turn it off before opening 240p Dream or the console may shut down. See [Stealth server](#stealth-server) below.

### Easier install from a PC (optional)

The Windows program **`240pDream_Installer.exe`** (or **`Instalar_240pDream.bat`**) does the copying for you. Download it from the release page (**https://github.com/Tupapa2712/xbox360-240p-plugin/releases/latest/download/240pDream_Installer.exe**); it is also in `Installer` in the local project folder.

1. Run `240pDream_Installer.exe`.
2. Choose your mod type (for most RGH/JTAG consoles, leave the first option). **Peer Pressure is experimental** — it is shown in red and asks you to confirm; use it at your own risk.
3. Choose where to install: your console's drive on the PC, or your console through FTP (IP address, user name and password).
4. Choose the source: **GitHub** (downloads the latest release) or a **local ZIP** (pick `240p-Dream-v3.2-Complete-NoROMs-NoBIOS.zip`).
5. Click **Check versions**, then **Read plugins**, choose a free slot (or leave Automatic), and click **Install / Update**.
6. Reboot the console.

The installer keeps your ROMs, saves and settings safe and makes a backup copy of `launch.ini`.

---

## Update from an older version - step by step

1. Download the new ZIP and unzip it on your computer.
2. Copy the new **`240p Dream`** folder over your old **`Hdd1:\Emulators\240p Dream\`** folder, replacing existing files. **Keep your own folders and settings untouched:** `roms`, `system`, `config`, `data`, plus the files `salvia.cfg`, `retropad.ini`, `default.xml` and `stickasdpad.ini` if you changed them.
3. Replace the old **`t240.xex`** in the folder your `launch.ini` uses (for example `Hdd1:\plugins\t240.xex`) with the new one from `240p Dream\plugin\t240.xex`. This is required for **Detect from controller** to work.
4. **(Optional) Update T240Combo:** copy the `T240Combo` folder from the ZIP over `Hdd1:\AuroraLaunch\User\Scripts\Utility\T240Combo\`. This only updates the helper, not your chosen buttons or language.
5. **Reboot the console.**

**Your games, saves, settings and your custom button combination stay where they are.** You can check the update in **Options → Video**: it should show **Plugin t240.xex: Active**.

> If you use the PC installer, simply pick the new ZIP and click **Install / Update**. It keeps your settings automatically.

---

## How to use 240p Dream

| Where you are | What you want to do | Buttons |
|---|---|---|
| 240p Dream game list | Open the game actions (scrape, rename, delete) | **X** or **START** on a game |
| Inside a game | Open or close the menu | **Select + Y** |
| Inside a game | Leave the game and go back to the 480i menu | **LB + RB + LT + RT** |
| Native Xbox 360 / XBLA game | Switch between 2560x240 and 480i | **LT + RT + L3 + R3** by default (you can change this) |

- **Menu language:** English by default. You can change it in **Options**.
- **The analog stick can act as a D-pad** for classic games: turn it on in **Options → Input → "Stick as D-pad (all controllers)"**. It is **off by default**.
- **Scraping:** press **X** or **START** on a game, choose **Scrape**, search by name, pick the right result and its cover and description are saved.

---

## Change the button combination for native games

This is only for the plugin shortcut that switches native Xbox 360 / XBLA games between 240p and 480i. Inside 240p Dream, the menu keeps its own buttons.

### The easy way: use T240Combo on the console

1. In Aurora, press **Back** and open **Scripts**.
2. Run **T240Combo** (it may appear as "t240.xex - Button combo" or a similar name).
3. You have four options:
   - **Detect from controller** — the easiest one. Tap **A** to close the message, then press and hold the buttons you want for about **1 second**. Keep pressed at the same time every button of your combination (for example `START + BACK`, or the buttons of your arcade stick). The helper detects them, shows the result and saves it. No typing needed. This option needs the new `t240.xex` v3.2 (included in this download).
   - **Choose from list** — pick one of 8 ready-made combinations.
   - **Create custom combo** — type the buttons with the on-screen keyboard (for example `START BACK`, `X+Y`, `A B LB RB`).
   - **Language: English** — change the language of T240Combo to any of its 16 languages.
4. Press **Save**. The new combination works in games right away. You do not need to reboot.

T240Combo starts in **English**. The language setting only changes T240Combo; it does not change Aurora or 240p Dream.

### The manual way: edit one file

Create or edit the file **`Hdd1:\t240.ini`** on your console with Notepad. Put one line like this:

```ini
combo=START+BACK
```

- Valid button names: `A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT`.
- You can also use `SELECT` (same as `BACK`) and `DU`, `DD`, `DL`, `DR` (up, down, left, right).
- Join buttons with `+`. You can use any number of them, even a single button.
- If `t240.ini` is missing or does not contain a valid line, the default **LT + RT + L3 + R3** is used.
- `t240.xex` reads the file again every 5 seconds, so your new combination starts working without a reboot.

T240Combo writes this same `Hdd1:\t240.ini` file for you. It also saves its own language choice in `Hdd1:\t240_combo.ini`. While detecting, it briefly uses two temporary files (`Hdd1:\t240_learn.ini` and `Hdd1:\t240_learn.txt`) and deletes them when done. It never touches `launch.ini`.

---

## AnyLink360 (third-party controllers)

If your `launch.ini` loads **AnyLink360** so you can use Bluetooth or USB controllers, `t240.xex` waits for AnyLink to finish starting before it reads the controller. **Detect from controller** also sees those controllers.

**What you need to do:** nothing. Keep AnyLink360 in `launch.ini` as it is. Your third-party controllers should work in 240p Dream, in native / XBLA games, and in T240Combo detection.

If you excluded a game in AnyLink's own `exceptions.ini`, AnyLink still leaves that game alone — that is normal and intended.

---

## Stealth server

**240p Dream does not work while a stealth server is active.** If a stealth server is listed in `launch.ini`, turn it off before opening 240p Dream, or the console may switch off when a game starts.

- Inside 240p Dream, the top of the menu always shows **Stealth Server: OFF** in green or **Stealth Server: ON** in red.
- **`t240.xex` itself still works with stealth servers in native Xbox 360 and XBLA games.**
- To turn stealth off without editing files by hand, use **Aurora Toggle xbGuard v3**, included in the `Toggle_xbGuard` folder of the ZIP and also available at **https://github.com/Tupapa2712/Aurora-Toggle-xbGuard**. It finds the stealth server, turns it off for 240p, and puts it back in the same place when you turn it on again.

---

## If something does not work

- **No picture or the TV does not like 240p:** use an SD cable (not HDMI), set the switch on the cable to **TV**, and set the console to **480i**. On a PAL TV, if 288p is not accepted, the plugin falls back to 240p at 50 Hz, then 240p at 60 Hz.
- **240p does not turn on:** open **Options → Video** and check that it says **Plugin t240.xex: Active**. If it does not, check that `launch.ini` has a correct `pluginN = Hdd:\plugins\t240.xex` line and that the file is really at `Hdd1:\plugins\t240.xex`.
- **"Detect from controller" says t240.xex did not answer:** the console is still running an older plugin. Copy the new `t240.xex` (v3.2) to `Hdd1:\plugins\t240.xex` and reboot the console. In the meantime you can use **Choose from list** or **Create custom combo**, which work with older plugins too.
- **"Detect from controller" says no combo was detected:** tap A to close the message, then press and hold **all** the buttons of your combination at the same time for one full second. Very short taps are ignored on purpose, so normal presses do not save by accident.
- **The button combination does nothing:** make sure no `t240.ini` line has a wrong button name. Delete `Hdd1:\t240.ini` or use T240Combo to pick a valid combination. Remember the shortcut only works in native Xbox 360 / XBLA games, not inside 240p Dream.
- **A third-party controller does not respond:** check that AnyLink360 is still listed in `launch.ini`, that the controller works in Aurora's own menus, and that the game is not excluded in AnyLink's `exceptions.ini`.
- **The console turns off when starting a game:** turn off your stealth server first (see above).
- **The picture is not the right size:** use the per-game video options inside 240p Dream, or choose another screen preset in **Options → Video**.

---

## Version history in plain words

- **v3.2:** choose, type or teach with your controller the button combination for native games; T240Combo helper on the console (16 languages); AnyLink360 controllers fixed; brightness/black-level bug fixed.
- **v3.1.1:** fixed the "Stick as D-pad" option so it works in every emulator; it remains off by default.
- **v3.1:** the emulator now picks the right picture size and refresh rate automatically for each game, adds real PAL 288p, cleaner menus and the Xbox Green look.
- **v3.0:** new interface, easier scraping, per-game options and easy updates.

Removed in v3.1 after real-console testing: very wide 1:1 modes (the Xbox 360's SD output cannot show them properly), the separate Arcade OSD calibration screen, and the Nova 240p theme.

---

## Official SHA-256 checksums (v3.2)

| File | Size | SHA-256 |
|---|---|---|
| `240p-Dream-v3.2-Complete-NoROMs-NoBIOS.zip` | `471,828,036` B | `363290DC1330E40FBC2B1D4E62E449C627A5B95AC4686171CD0DAAA8D876B038` |
| `t240.xex` (v3.2) | `167,936` B | `8ABE213C0F787CE930CFC8D642FB09310718EE7DAF2CC06BB36D858196C6742D` |
| `default.xex` (240p Dream v3.1.1) | `8,232,960` B | `1DCE609858F37AA775DA33A5BC3A0F231ACF0C6BA3251ED1B357DB213B935D95` |
| `T240Combo\Main.lua` (v3.2) | `48,898` B | `EE20B5760A70D714FF5A72EEB633295654EF42C81719ABC3AD06B256E8DB5018` |
| `240pDream_Installer.exe` | `50,369,414` B | `6B9DFEBE156AB90FC9409B21F237836C024C9F5A2347BBFCD216192052244E31` |

Previous releases:

- **v3.1.1:** `240p-Dream-v3.1.1-Complete-NoROMs-NoBIOS.zip` (`471,806,568` B) — `E9DEDDF11DEF8D0E03E3EF22F7ED5E21852AB95F3C80F1D73E8861633D52D21D`
- **v3.1:** `240p-Dream-v3.1-Complete-NoROMs-NoBIOS.zip` (`471,805,757` B) — `D895A864C9EB98C7A2AD9F5EDA249E5EDAF3875CDF6CB5B85590B0553B4A3E29`
- **v3.0:** `240p-Dream-v3.0-Complete-NoROMs-NoBIOS.zip` (`427,319,541` B) — `C7C7DAB8613ED0F17726130DBDA56CA60061A24038BF1809A3662CE76E5462FA`

---

## Support the project

This project takes a lot of time. If 240p Dream is useful to you, please consider supporting future updates and ports for **PlayStation 3, Wii U and original Xbox** on Ko-fi:

**https://ko-fi.com/tupapa2712**

Every contribution helps keep the updates coming.

---

## Credits

- **`t240.xex`:** open-source Xbox 360 240p plugin by **tupapa2712**.
- **240p Dream:** CRT-focused fork of **Salvia 360** v1.1.2 by **danibiker**, licensed under **GNU AGPL v3.0**.
- **SwitchRes** by **Antonio Giner (Calamity)**: the modeline approach that inspired the automatic resolution engine in v3.1.
- **Made with the assistance of DeepSeek.**

**No ROMs, BIOS files or credentials are included.**
