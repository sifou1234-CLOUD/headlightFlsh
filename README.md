# HeadlightFlash

A lightweight **ViceHook** plugin for GTA VI that adds realistic headlight controls while driving. It is a single `.asi` plugin with no configuration files and does not modify game archives or `.rpf` files.

## Download

- **[Download HeadlightFlash.asi](https://github.com/sifou1234-CLOUD/headlightFlsh/releases/latest/download/HeadlightFlash.asi)**
- [Browse releases](https://github.com/sifou1234-CLOUD/headlightFlsh/releases)
- [Source code](src/headlight.cpp)

## Features

| Input | Action |
|---|---|
| **Controller B** or **Keyboard H** - tap/hold | While low beams are ON, flashes the high beams while held (minimum 150 ms), then returns to low beams without turning them off. Repeated tapping is safe and does not trigger the game's stock light cycle. |
| **Controller B** or **Keyboard H** - hold 1 second | Turns the main low beams **ON** or **OFF**. Tapping while lights are OFF does nothing; hold for 1 second to turn them ON. |
| **Controller R3** (right-stick click) or **Keyboard J** | While driving, toggles **steady high beams** ON/OFF. While active, the plugin keeps `SET_VEHICLE_LIGHTS(veh, 2)` and `SET_VEHICLE_FULLBEAM(veh, true)` active every frame. |
| Exit or change vehicle | Steady high-beam mode resets to OFF automatically. |
| Phone open in a vehicle | The pad block is released so **B closes the phone normally**. The B press used to close the phone does not flash or toggle the headlights. |

### Notes

- Steady high beams take priority while enabled. Toggle them off with R3/J to return to the normal B/H flasher and low-beam toggle behavior.
- When steady high beams are turned off, the plugin returns to its existing low-beam state.
- All features operate only while the player is in a vehicle.
- If the game is running and the plugin file is replaced, press **Insert** to hot-reload plugins.

## Requirements

- **ViceHook 0.13.0** or compatible — tested with ViceHook 0.13.0 release `253970c`
- **GTA VI Xbox Series 1.0.2.1** — tested on build `1794606036`
- 64-bit Windows
- An Xbox/XInput-compatible controller for the B and R3 controls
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
- Size: `107008` bytes
- SHA-256: `027BD4E9DF03D401B73E8CF00052A71CA4ED0B4264FAC79E36248AE9EA88A760`
- No configuration files required
- Does not extract or modify `.rpf` archives or game files
