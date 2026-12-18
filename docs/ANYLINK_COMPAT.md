# t240.xex and AnyLink360 (third-party controllers)

## Symptom

With AnyLink360 loaded as a DashLaunch plugin, controllers connected through AnyLink
(Bluetooth, USB, etc.) do not respond in titles while `t240.xex` is loaded. Original
Xbox 360 controllers keep working. The problem shows up both in 240p Dream (emulator
cores) and in native Xbox 360 / XBLA games, i.e. in every title where both plugins load.

## Cause

AnyLink exposes third-party pads as virtual XInput controllers by installing hooks on
the XInput path (`xam.xex` `XamInputGetState@401`, kernel `XInputdReadState@486`, ...)
when a title starts. Right after installing `XamInputGetState@401` AnyLink validates its
own hook and rolls it back if anything faults during that window.

`t240.xex` reads the controller every 50 ms through the same `xam.xex` export to detect
its toggle combo. Because `t240.xex` is normally in an earlier `pluginN` slot than
AnyLink, its polling is already running while AnyLink is installing/validating the hook.
Calls landing in the middle of that installation make AnyLink's validation fail, so its
virtual pads are disabled for that title. Native 360 pads use the original kernel path
and are unaffected.

## Fix (`t240.xex` v3.2)

When `launch.ini` contains `AnyLink360`, `t240.xex` now waits before its first input
poll until AnyLink's hook is visible at the start of `XamInputGetState` (the first
instruction is a branch, `0x48xxxxxx`), with a 20 s ceiling in case the hook never
appears. Without AnyLink in `launch.ini` the plugin polls immediately, exactly as in
v3.1.

After the hook is in place, `t240.xex` keeps reading the pad through AnyLink's hook;
that path is safe once initialization has finished.

## Notes

- No change to AnyLink is needed.
- The AnyLink title gate (`exceptions.ini`) still applies: if a title is excluded there,
  AnyLink keeps its virtual pads off for that title by design.
- If third-party pads still fail with both plugins loaded, check AnyLink's own log
  (`Hdd1:\Apps\AnyLink 360\AnyLink360.log`) for `[XV] ...` lines; they say whether the
  hook was installed or skipped/rolled back.
