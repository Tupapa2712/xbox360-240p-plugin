# 240p Dream v3.2 - release notes

## Why install this?

Until now, the Xbox 360 could not show real 240p. The lowest it could go was 480i, so on a CRT TV retro games never looked the way they were made to look: the picture was softer, there were no real scanlines and movement was less steady.

This release changes that. It lets your Xbox 360 show true 240p on a CRT TV, both for the emulators in the download and for original Xbox 360 and Xbox Live Arcade games. Until now, the console simply could not do this.

## What's new in 3.2

- **Teach the button combination with your controller.** Open T240Combo from Aurora's Scripts menu, choose **Detect from controller**, tap **A** and hold the buttons you want for one second. That's it. No typing, no files to edit.
- You can also **pick a combination from a list** of 8 ready-made ones or **type your own**. The default is still LT + RT + L3 + R3.
- **The picture no longer looks too bright.** 240p now respects the brightness and black level you set on your console.
- Everything from versions 3.1 and 3.1.1 is included.

## What you need

- An Xbox 360 with **RGH, JTAG, BadUpdate or a similar mod** that can run DashLaunch and Aurora.
- **DashLaunch** and **Aurora** already installed.
- A **CRT TV** connected with an SD cable (AV, SCART, S-Video or Component). HDMI cannot show 240p.
- The console set to **480i** in the Xbox display settings.
- Your own games and BIOS files (they are not included).

## Download

Get these files from this release:

| File | What it is |
|---|---|
| `240pDream_Installer.exe` | The easy PC installer. Recommended for most people. |
| `240p-Dream-v3.2-Complete-NoROMs-NoBIOS.zip` | The complete pack: 240p Dream, t240.xex, T240Combo and Toggle_xbGuard. |
| `t240.xex` | Only the plugin, if you just want to replace the old one. |

## How to install

### Way 1 - PC installer (easiest)

1. Download and run `240pDream_Installer.exe`.
2. Choose your console type. For most RGH/JTAG consoles leave the first option. Peer Pressure is experimental: it is shown in red and asks you to confirm, so use it at your own risk.
3. Choose where to install (a drive on your PC or your console over the network) and where to get the files (GitHub for the latest version, or the ZIP you already downloaded).
4. Click **Check versions**, then **Read plugins**, choose a free slot (or leave Automatic) and click **Install / Update**.
5. Reboot the console.

The installer keeps your games, saves and settings safe, installs T240Combo for you and saves a backup of `launch.ini`.

### Way 2 - Manual install

1. Unzip the download and copy the `240p Dream` folder to `Hdd1:\Emulators\`.
2. Copy `t240.xex` (inside `240p Dream\plugin\`) to `Hdd1:\plugins\t240.xex`.
3. Open `launch.ini` at the root of `Hdd1:` with Notepad and add the plugin in a free slot of the `[Plugins]` section, for example `plugin4 = Hdd:\plugins\t240.xex`. Save the file.
4. Recommended: copy the `T240Combo` folder to `Hdd1:\AuroraLaunch\User\Scripts\Utility\T240Combo\` (or `Hdd1:\Aurora\Scripts\T240Combo\` if your Aurora is there).
5. Put your games in `roms\<system>\` and your BIOS files in `system\` inside `Hdd1:\Emulators\240p Dream\`.
6. Reboot the console, open Aurora and start 240p Dream.

### Updating from an older version

Use the installer and click **Install / Update**, or follow the manual steps above and replace the old files. If you copy by hand, keep your `roms`, `system`, `config` and `data` folders, and keep your own `salvia.cfg`, `retropad.ini`, `default.xml` and `stickasdpad.ini` if you changed them. Your games, saves, settings and button combination stay as they are. The new `t240.xex` is needed for Detect from controller.

## How to use it

- Open 240p Dream from Aurora. Inside it, **Options > Video** should say **Plugin t240.xex: Active**.
- In the game list: **X** or **START** on a game scrapes its cover and description, renames it or deletes it.
- Inside a game: **Select + Y** opens or closes the menu. **LB + RB + LT + RT** returns to the 480i menu.
- The 240p Dream menu starts in English; change it in **Options**. "Stick as D-pad" is off by default in **Options > Input**.

## Change the buttons for original Xbox 360 / XBLA games

The default combination is **LT + RT + L3 + R3**. To change it, open **Aurora > Scripts > T240Combo**:

- **Detect from controller** (easiest): tap **A** to close the message, then hold all the buttons you want for one second and release them. It is saved and works right away. This needs the new `t240.xex` v3.2 included in this release.
- **Choose from list** or **Create custom combo**: pick one of 8 ready-made combinations or type your own.
- Or edit `Hdd1:\t240.ini` with Notepad and put a line like `combo=START+BACK`.

Any buttons work, including a single one or the buttons of an arcade stick. T240Combo starts in English and has 16 languages. This shortcut only works in original Xbox 360 and Xbox Live Arcade games; inside 240p Dream the menu keeps its own buttons.

## Good to know

- **Stealth server:** 240p Dream does not work while a stealth server is active. Turn it off before opening 240p Dream or the console may turn off when a game starts. `t240.xex` itself still works with stealth in original Xbox 360 and XBLA games. Use the included **Toggle_xbGuard** to turn stealth off and on easily.
- **No ROMs, BIOS files or passwords are included.**
- **Check the files (optional):** `SHA256SUMS.txt` inside the ZIP lists the SHA-256 of every file.

## Support the project

If 240p Dream is useful to you, please consider supporting future updates and ports for **PlayStation 3, Wii U and original Xbox** on Ko-fi: **https://ko-fi.com/tupapa2712**

## Credits

- **240p Dream** is a CRT-focused fork of **Salvia 360** by danibiker, under the **GNU AGPL v3.0** license.
- **t240.xex** and **T240Combo** by tupapa2712.
- **Made with the assistance of DeepSeek.**
