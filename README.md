<p align="center">
  <strong>240p Dream v3.2</strong><br/>
  Real 240p on your Xbox 360 - for retro emulators and original Xbox 360 / XBLA games
</p>

<p align="center">
  Created by <strong>tupapa2712</strong><br/>
  Made with the assistance of <strong>DeepSeek</strong>
</p>

---

## Why install this?

Until now, the Xbox 360 could not show real 240p. The lowest it could go was 480i, so on a CRT TV retro games never looked the way they were made to look: the picture was softer, there were no real scanlines and movement was less steady.

This project changes that. It lets your Xbox 360 show true 240p on a CRT TV, both for the emulators in this download and for original Xbox 360 and Xbox Live Arcade games. Until now, the console simply could not do this.

## What you get

- **240p Dream** - emulators for classic consoles that play in real 240p.
- **t240.xex** - a small plugin that turns on 240p in original Xbox 360 and Xbox Live Arcade games.
- **T240Combo** - a helper you open from Aurora to choose the buttons that switch 240p on and off in those games.
- **Toggle_xbGuard** - a helper to turn off a stealth server while you play in 240p.

### What's new in 3.2

- **Teach the button combination with your controller.** Open T240Combo from Aurora's Scripts menu, choose **Detect from controller**, tap **A** and hold the buttons you want for one second. That's it. No typing.
- You can also **pick a combination from a list** or **type your own**. The default is still LT + RT + L3 + R3.
- **The picture no longer looks too bright.** 240p now respects the brightness and black level you set on your console.
- Everything from versions 3.1 and 3.1.1 is included.

## What you need

- An Xbox 360 with **RGH, JTAG, BadUpdate or a similar mod** that can run DashLaunch and Aurora.
- **DashLaunch** and **Aurora** already installed.
- A **CRT TV** connected with an SD cable (AV, SCART, S-Video or Component). HDMI cannot show 240p.
- The console set to **480i** in the Xbox display settings.
- Your own games and BIOS files (they are not included).
- A way to copy files to the console: the PC installer (easiest), or an FTP program / USB drive for the manual way.

## Download

Get everything from the latest release:
**https://github.com/Tupapa2712/xbox360-240p-plugin/releases/latest**

| File | What it is |
|---|---|
| `240pDream_Installer.exe` | The easy PC installer. Recommended for most people. |
| `240p-Dream-v3.2-Complete-NoROMs-NoBIOS.zip` | The complete pack: 240p Dream, t240.xex, T240Combo and Toggle_xbGuard. |
| `t240.xex` | Only the plugin, if you just want to replace the old one. |

## How to install

There are two ways. Choose the one you prefer.

### Way 1 - PC installer (easiest)

1. Download and run `240pDream_Installer.exe`.
2. Choose your console type. For most RGH/JTAG consoles leave the first option. Peer Pressure is experimental: it is shown in red and asks you to confirm, so use it at your own risk.
3. Choose where to install: a drive on your PC (the console's disk) or your console over the network (FTP).
4. Choose where to get the files: GitHub (latest version) or the ZIP you downloaded.
5. Click **Check versions**, then **Read plugins**, choose a free slot (or leave Automatic) and click **Install / Update**.
6. Reboot the console.

The installer keeps your games, saves and settings safe, installs T240Combo for you and saves a backup of `launch.ini`.

### Way 2 - Manual install

1. Unzip the download. Copy the `240p Dream` folder to `Hdd1:\Emulators\`. The emulator must end up at `Hdd1:\Emulators\240p Dream\default.xex`.
2. Copy `t240.xex` (inside `240p Dream\plugin\`) to `Hdd1:\plugins\t240.xex`. Create the `plugins` folder if it does not exist.
3. Open `launch.ini` at the root of `Hdd1:` with Notepad. In the `[Plugins]` section, add the plugin in a free slot, for example:

   ```ini
   plugin4 = Hdd:\plugins\t240.xex
   ```

   Use any free slot from `plugin1` to `plugin5` and do not change lines that belong to other plugins. Save the file.
4. (Recommended) Copy the `T240Combo` folder to `Hdd1:\AuroraLaunch\User\Scripts\Utility\T240Combo\`. If your Aurora is in `Hdd1:\Aurora\`, use `Hdd1:\Aurora\Scripts\T240Combo\` instead.
5. Put your games in `Hdd1:\Emulators\240p Dream\roms\<system>\` and your BIOS files in `Hdd1:\Emulators\240p Dream\system\`.
6. Reboot the console, open Aurora and start 240p Dream.

### Updating from an older version

Use the installer and click **Install / Update**, or follow the manual steps above and replace the old files. If you copy by hand, do not delete or replace your `roms`, `system`, `config` or `data` folders, and keep your own `salvia.cfg`, `retropad.ini`, `default.xml` and `stickasdpad.ini` if you changed them. Your games, saves, settings and button combination stay as they are. The new `t240.xex` is needed for Detect from controller.

## How to use it

- Open Aurora and start **240p Dream**. Inside it, **Options > Video** should say **Plugin t240.xex: Active**.
- In the game list: press **X** or **START** on a game to scrape its cover and description, rename it or delete it.
- Inside a game: **Select + Y** opens or closes the menu. **LB + RB + LT + RT** leaves the game and returns to the 480i menu.
- The 240p Dream menu starts in English; change the language in **Options**. The "Stick as D-pad" option is in **Options > Input** and is off by default.

## Change the buttons for original Xbox 360 / XBLA games

The plugin switches those games between 240p and normal mode with a button combination. The default is **LT + RT + L3 + R3**. You can change it in three ways, from easiest to most manual:

1. **Teach it with your controller:** in Aurora, press Back, open **Scripts** and run **T240Combo**. Choose **Detect from controller**, tap **A** to close the message, then hold all the buttons you want for one second. Release them and it is saved. Works right away, no reboot. This needs the new `t240.xex` v3.2 included in this release.
2. **Choose or type it:** in the same T240Combo menu, choose **Choose from list** (8 ready-made combinations) or **Create custom combo** and type the buttons (for example START BACK or X+Y).
3. **Edit `Hdd1:\t240.ini`** with Notepad and put a line like `combo=START+BACK`. Valid names: A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT. Join them with +. Any combination works, even one button. If the file is missing or has a mistake, LT + RT + L3 + R3 is used.

T240Combo starts in English and can be switched to 16 languages from its own menu. The language only changes T240Combo. This shortcut only works in original Xbox 360 and Xbox Live Arcade games; inside 240p Dream the menu keeps its own buttons.

## Good to know

- **Stealth server:** 240p Dream does not work while a stealth server is active. Turn it off before opening 240p Dream or the console may turn off when a game starts. `t240.xex` itself still works with stealth in original Xbox 360 and XBLA games. To turn stealth off and on easily, use **Toggle_xbGuard** (included in the ZIP).
- **No ROMs, BIOS files or passwords are included.** You add your own games and BIOS files.
- **Check the files (optional):** `SHA256SUMS.txt` inside the ZIP lists the SHA-256 of every file.

## If something does not work

- **No picture or the TV does not accept 240p:** use an SD cable, set the switch on the cable to TV and set the console to 480i.
- **240p does not turn on:** open Options > Video in 240p Dream and check that it says Plugin t240.xex: Active. If not, check that `launch.ini` loads `Hdd:\plugins\t240.xex` and that the file is really at `Hdd1:\plugins\t240.xex`.
- **Detect from controller says t240.xex did not answer:** the console still has an older plugin. Install the new `t240.xex` v3.2 and reboot. In the meantime use Choose from list or Create custom combo.
- **Detect from controller says no combo was detected:** tap A to close the message, then press and hold all your buttons together for one full second.
- **The console turns off when starting a game:** turn off your stealth server first.

## Support the project

If 240p Dream is useful to you, please consider supporting future updates and ports for **PlayStation 3, Wii U and original Xbox** on Ko-fi: **https://ko-fi.com/tupapa2712**

## Credits

- **240p Dream** is a CRT-focused fork of **Salvia 360** by danibiker, under the **GNU AGPL v3.0** license.
- **t240.xex** and **T240Combo** by tupapa2712.
- **Made with the assistance of DeepSeek.**

**No ROMs, BIOS files or credentials are included.**
