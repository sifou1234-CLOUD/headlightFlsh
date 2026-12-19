# HeadlightFlash

A lightweight **ViceHook** plugin for GTA VI that adds realistic headlight and stop-light controls while driving. It is a single `.asi` plugin with no configuration files and does not modify game archives or `.rpf` files.

## Version 1.0.1

- **[Download HeadlightFlash.asi](https://github.com/sifou1234-CLOUD/headlightFlsh/releases/latest/download/HeadlightFlash.asi)**
- [Browse releases](https://github.com/sifou1234-CLOUD/headlightFlsh/releases)
- [Source code](src/headlight.cpp)

## Features

| Input | Action |
|---|---|
| **Controller B** or **Keyboard H** - tap/hold | While low beams are ON, flashes the high beams while held (minimum 150 ms), then returns to low beams. |
| **Controller B** or **Keyboard H** - hold 1 second | Turns the main low beams **ON** or **OFF**. Tapping while lights are OFF does nothing; hold for 1 second to turn them ON. |
| **Controller R3** (right-stick click) or **Keyboard J** | While driving, toggles **steady high beams** ON/OFF. |
| **Controller A** or **Keyboard Space** - hold | Turns on the rear red **brake/stop lights**. The controller's normal A action (handbrake / Services at a pump) is untouched, and no game input is blocked. |
| Automatic headlight fix | Forces the vehicle's headlight switch to **manual ON**, so the game no longer flips between low and high beam by itself at night. |
| Controller passthrough | A, B and the D-pad reach the game normally, so **Back/Exit works in the gas station Services menu, car customization, and other menus**. |
| Phone open in a vehicle | **B closes the phone normally** and that press does not flash or toggle the headlights. |
| Exit or change vehicle | Steady high-beam mode and the brake-light override reset automatically. |

### Notes

- Steady high beams take priority while enabled. Toggle them off with R3/J to return to normal B/H flasher behavior.
- Because B now reaches the game, holding B may also trigger the game's normal duck animation. The plugin re-applies the correct headlight state every frame.
- All features operate only while the player is in a vehicle.
- If the game is running and the plugin file is replaced, press **Insert** to hot-reload plugins.

## Requirements

- **ViceHook 0.13.0** or compatible - tested with ViceHook 0.13.0 release `253970c`
- **GTA VI Xbox Series 1.0.2.1** - tested on build `1794606036`
- 64-bit Windows
- An Xbox/XInput-compatible controller for the B, A and R3 controls
- Keyboard controls work without a controller

Other game builds and ViceHook versions may work, but are not guaranteed because native hashes are build-specific.

## Installation

1. Make sure ViceHook is already installed and working with your game.
2. Copy `HeadlightFlash.asi` into the ViceHook mods/plugins folder, next to `ViceHook.dll`:

   ```text
   <Game Folder>\mods\HeadlightFlash.asi
   ```

3. Launch the game. The plugin loads automatically.
4. If the game is already running, press **Insert** to hot-reload plugins after copying the file.

## Verify Installation

After the game starts, `ViceHook.log` in the mods folder should contain:

```text
plugin HeadlightFlash.asi loaded
```

## Uninstall

Delete `HeadlightFlash.asi` from the mods folder, then restart the game or press **Insert** to reload plugins.

## Changelog

### v1.0.1

- Added rear brake/stop lights on **Controller A** and **Keyboard Space**.
- Fixed automatic high-beam flashing at night by forcing manual low-beam mode.
- Stopped blocking controller A/B/D-pad so Back/Exit works in gas station, customization and other menus.
- Kept phone-safe B behavior, steady high beams, and the original flash/toggle controls.

### v1.0.0

- Initial release: B/H headlight flash, B/H hold low-beam toggle, R3/J steady high beams, phone handling.

## Build from Source

The source is [src/headlight.cpp](src/headlight.cpp). It requires the ViceHook 0.13.0 SDK headers and import library, plus MSVC (Visual Studio 2022 Build Tools with the x64 C++ workload).

From an x64 Native Tools command prompt:

```bat
cl /nologo /O2 /MT /std:c++17 /EHsc /LD ^
  /I"<ViceHook SDK>\SDK\inc" ^
  src\headlight.cpp ^
  /Fe:HeadlightFlash.asi ^
  /link /LIBPATH:"<ViceHook SDK>\SDK\lib" ViceHook.lib
```

Replace `<ViceHook SDK>` with the path to your ViceHook SDK checkout.

## File Details

- File: `HeadlightFlash.asi`
- Size: `107520` bytes
- SHA-256: `BC5BA4D99A516C55EF9DCD90D20FB39A2AA26E888DAA944A244B74D96BEAAB25`
- No configuration files required
- Does not extract or modify `.rpf` archives or game files
