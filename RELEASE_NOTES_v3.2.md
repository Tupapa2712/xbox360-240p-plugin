# 240p Dream v3.2 — release notes (plain words)

This release updates **`t240.xex`** and adds an easy button editor for the console. It includes everything from versions 3.1 and 3.1.1. The emulator build is the same as 3.1.1.

**No ROMs, BIOS files or passwords are included.**

## What's new in 3.2

- **Choose your own button combination.** In original Xbox 360 and XBLA games, the plugin switches between 240p and normal mode with a button combination. The default is still **LT + RT + L3 + R3**. If you want another one, you can:
  - **Detect it from your controller** in T240Combo: tap A, then press and hold the buttons you want for about one second. The helper catches them and saves them. No typing needed.
  - **Pick one from a list** of 8 ready-made combinations.
  - **Type it** with the on-screen keyboard (for example `START BACK` or `X+Y`).
  - **Edit `Hdd1:\t240.ini`** with Notepad, for example `combo=START+BACK`.

  Any buttons work, even a single button or all the buttons of an arcade stick. If you do not change anything, or the file has a mistake, the classic **LT + RT + L3 + R3** is used.
- **New T240Combo helper on the console.** Open it from Aurora's **Scripts** menu. It starts in **English** and can be switched to 16 languages from its own menu. The combination works right away, with no reboot.
- **AnyLink360 controllers work.** If you use AnyLink360 for Bluetooth or USB controllers, your controllers now work in 240p Dream, in original / XBLA games and in T240Combo detection. You do not need to change anything in AnyLink.
- **The picture is no longer too bright.** `t240.xex` now respects the brightness and black level you set on the console.
- **All earlier improvements are included:** automatic picture size and refresh rate for each game, real PAL 288p, "Stick as D-pad" (off by default), clean menus, 16 languages and the Stealth Server warning.

> Detection needs the new **`t240.xex` v3.2** included in this download. If the console still has the previous plugin loaded, T240Combo tells you clearly; just install the new `t240.xex` and reboot. **Choose from list** and **Create custom combo** work with older plugins too.

## Download

- `240p-Dream-v3.2-Complete-NoROMs-NoBIOS.zip` — everything you need: `240p Dream`, `t240.xex`, `T240Combo` and `Toggle_xbGuard`.
- `t240.xex` — only the plugin, if you just want to replace the old one.
- `240pDream_Installer.exe` — the easy PC installer, another way to install or update besides copying the files by hand. It can download this release from GitHub or use the ZIP you already downloaded. Just run it and follow the steps. Direct link: https://github.com/Tupapa2712/xbox360-240p-plugin/releases/latest/download/240pDream_Installer.exe

### Even easier: use the PC installer (optional)

1. Download and run `240pDream_Installer.exe`.
2. Choose your console mod type (for most RGH/JTAG consoles, leave the first option). **Peer Pressure is shown in red and is experimental**; use it at your own risk.
3. Choose where to install (the console's drive on your PC, or the console through FTP) and the source (**GitHub** for the latest release, or your **local ZIP**).
4. Click **Check versions**, then **Read plugins**, choose a free slot for `t240.xex` (or leave Automatic), and click **Install / Update**.
5. Reboot the console.

It keeps your ROMs, saves and settings safe, installs `T240Combo` for you, and saves a copy of `launch.ini` before touching it. Spanish guide: `installer/README.txt` on the project page.

## Update from an older version (easy steps)

1. Download and unzip `240p-Dream-v3.2-Complete-NoROMs-NoBIOS.zip`.
2. Copy the new `240p Dream` folder over `Hdd1:\Emulators\240p Dream\`, replacing old files. **Do not delete your `roms`, `system`, `config` or `data` folders**, and do not replace `salvia.cfg`, `retropad.ini`, `default.xml` or `stickasdpad.ini` if you changed them.
3. Replace the old `t240.xex` with the new one from `240p Dream\plugin\t240.xex` in the folder your `launch.ini` uses (for example `Hdd1:\plugins\t240.xex`). **This step is needed for Detect from controller.**
4. Optional: copy the new `T240Combo` folder over `Hdd1:\AuroraLaunch\User\Scripts\Utility\T240Combo\`. This does not change your buttons or language.
5. Reboot the console and open **240p Dream → Options → Video**. It should say **Plugin t240.xex: Active**.

Your games, saves, settings and custom button combination are kept.

## Install for the first time (easy steps)

1. Unzip the download. Copy the **`240p Dream`** folder to `Hdd1:\Emulators\`.
2. Copy **`t240.xex`** (inside `240p Dream\plugin\`) to `Hdd1:\plugins\`. Create the `plugins` folder if it does not exist.
3. Open `launch.ini` at the root of `Hdd1:` with Notepad. In the `[Plugins]` section, add the plugin in a free slot, for example:

   ```ini
   plugin4 = Hdd:\plugins\t240.xex
   ```

   Use any free slot from `plugin1` to `plugin5`, and do not change lines that belong to other plugins.
4. Recommended: copy the **`T240Combo`** folder to `Hdd1:\AuroraLaunch\User\Scripts\Utility\T240Combo\` (or `Hdd1:\Aurora\Scripts\T240Combo\` if your Aurora is in `Hdd1:\Aurora`).
5. Put your games in `roms\<system>\` and your BIOS files in `system\` inside `Hdd1:\Emulators\240p Dream\`.
6. Reboot the console. Open Aurora, then 240p Dream. **Options → Video** should show **Plugin t240.xex: Active**.

Full guide: [`README.md`](https://github.com/Tupapa2712/xbox360-240p-plugin#readme). Spanish guide: `LEEME_v3.2.txt` inside the ZIP.

## Change the buttons (only for original Xbox 360 / XBLA games)

- **By pressing the buttons:** open **Aurora → Scripts → T240Combo → Detect from controller**, tap **A**, then hold your buttons for one second. Done.
- **From a list:** open **T240Combo → Choose from list** and pick one of 8 ready-made combinations.
- **By typing:** open **T240Combo → Create custom combo**, type the buttons (for example `START BACK` or `X+Y`) and press **Save**.
- **With Notepad:** put `combo=START+BACK` (or your buttons) in `Hdd1:\t240.ini`.
- Valid button names: `A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT`. Join them with `+`.
- The plugin reads the file again every 5 seconds. No reboot is needed.
- Inside 240p Dream, the menu keeps its own buttons.

## Good to know

- **Stealth server:** 240p Dream does not work while a stealth server is active. Turn it off first, or use the included **Toggle_xbGuard** helper. `t240.xex` itself still works with stealth in original Xbox 360 and XBLA games.
- **AnyLink360:** no setup needed; just leave it in `launch.ini`. Games you excluded in AnyLink's `exceptions.ini` stay excluded.
- **T240Combo language:** saved in `Hdd1:\t240_combo.ini`. It only changes T240Combo, not Aurora or 240p Dream.
- **Temporary files:** while detecting, T240Combo briefly creates `Hdd1:\t240_learn.ini` and `Hdd1:\t240_learn.txt`, then deletes them.

## Checksums (SHA-256)

| File | Size | SHA-256 |
|---|---|---|
| `240p-Dream-v3.2-Complete-NoROMs-NoBIOS.zip` | `471,828,036` B | `363290DC1330E40FBC2B1D4E62E449C627A5B95AC4686171CD0DAAA8D876B038` |
| `t240.xex` (v3.2) | `167,936` B | `8ABE213C0F787CE930CFC8D642FB09310718EE7DAF2CC06BB36D858196C6742D` |
| `default.xex` (240p Dream v3.1.1) | `8,232,960` B | `1DCE609858F37AA775DA33A5BC3A0F231ACF0C6BA3251ED1B357DB213B935D95` |
| `T240Combo\Main.lua` (v3.2) | `48,898` B | `EE20B5760A70D714FF5A72EEB633295654EF42C81719ABC3AD06B256E8DB5018` |
| `240pDream_Installer.exe` | `50,369,414` B | `6B9DFEBE156AB90FC9409B21F237836C024C9F5A2347BBFCD216192052244E31` |

Previous release: **v3.1.1** — `240p-Dream-v3.1.1-Complete-NoROMs-NoBIOS.zip` (`471,806,568` B) — `E9DEDDF11DEF8D0E03E3EF22F7ED5E21852AB95F3C80F1D73E8861633D52D21D`

## Support the project

If 240p Dream is useful to you, please consider supporting future updates and ports for **PlayStation 3, Wii U and original Xbox** on Ko-fi: **https://ko-fi.com/tupapa2712**

Made with the assistance of **DeepSeek**.
