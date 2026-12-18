# t240.xex - custom toggle combination

The plugin toggles native Xbox 360 / XBLA games between **2560x240** and **480i**. By default the shortcut is **LT + RT + L3 + R3**; the player chooses the combination in `Hdd1:\t240.ini`.

## Configure it

1. Run `tools\t240_combo.bat` (menu) or `tools\t240_combo.bat START+BACK` (direct). It writes a `t240.ini` next to the script and checks every button name.
2. Copy `t240.ini` to `Hdd1:\t240.ini` (internal HDD root, same partition as `launch.ini`).
3. Reboot. The plugin also re-reads the file every 5 seconds, so a change applies without rebooting.

**On the console:** run the Aurora script **T240Combo** (`T240Combo\Main.lua`). The title shows the current combination (or `(default)`), and the menu offers:

- **Choose from list / Elegir de la lista** - pick one of the 8 presets.
- **Detect from controller / Detectar desde el mando** - capture the combination by pressing the buttons on the pad. Requires the new **t240.xex v3.2** included in this release (older releases keep working for the other options).
- **Create custom combo / Crear a medida** - opens the on-screen keyboard to type any combination, separated by spaces, commas or `+` (for example `START BACK`, `X+Y`, `A B LB RB`). It checks the button names, removes duplicates and writes `Hdd1:\t240.ini`.
- **Language: English / Idioma: ...** - change the language of the script itself. The script defaults to **English** and includes 16 languages: English, Espanol, Francais, Deutsch, Italiano, Portugues, Nederlands, Norsk, Svenska, Polski, Russian, Turkce, Japanese, Korean, Chinese (Simplified) and Chinese (Traditional). The choice is saved to `Hdd1:\t240_combo.ini`; an unknown value falls back to English. It only affects this script, not Aurora or 240p Dream.

### Detect from the controller (v3.2)

Aurora's Lua API cannot read controller buttons directly, so `t240.xex` does the listening while T240Combo coordinates it:

1. T240Combo writes `Hdd1:\t240_learn.ini` with `learn=1`.
2. The plugin waits until no button is pressed, then writes `learn=2` (armed).
3. T240Combo shows the prompt; the player taps **A** to dismiss it, then presses and holds the desired buttons together for about **1 second**.
4. The plugin ignores short presses, captures the held combination (buttons, D-pad, triggers) and writes `Hdd1:\t240_learn.txt` with `combo=...`, then writes `learn=0`.
5. T240Combo reads the result, validates it with the same rules as typed input, writes `Hdd1:\t240.ini`, and deletes both temporary files.

While learning, the plugin does **not** toggle the video mode. The captured buttons are not remembered as "held" after saving, so releasing them does not trigger a toggle. If the plugin does not answer within about 5 seconds (for example, an older plugin is loaded), T240Combo shows a clear message and leaves `t240.ini` untouched. If nothing is held for 30 seconds (script side) or 80 seconds (plugin side), the attempt times out and the temporary files are cleaned up.

Example file:

```
; t240.ini
combo=START+BACK
```

## Buttons

`A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT`

Aliases: `SELECT` (BACK), `DU` / `DD` / `DL` / `DR` (D-pad up / down / left / right). Join them with `+`.
Any combination works, including a single button. Arcade sticks can use their 8 buttons in any order, for example `A+B+X+Y+LB+RB+LT+RT`, `START+BACK`, `LB+RB` or `A+B+X+Y`.

## Rules

- If `t240.ini` is missing, or has no line `combo=` with at least one valid button, the default **LT + RT + L3 + R3** is used. Nothing changes for players who do not configure it.
- Buttons are read from controller 1 first, then the next ports, same as before.
- The shortcut only acts outside 240p Dream; inside 240p Dream the menu keeps its own buttons.
- The Aurora script only writes `Hdd1:\t240.ini` (combination), `Hdd1:\t240_combo.ini` (script language) and, while detecting, the temporary `Hdd1:\t240_learn.ini` / `Hdd1:\t240_learn.txt` files. It never touches `launch.ini`, other plugins or the 240p Dream emulator settings.
