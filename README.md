# Dirt Town – TrackIR Support

**Experimental Staging5 beta.**

Hands-free, five-axis cab camera control for Dirt Town with TrackIR 5.
Look around, lean in, and keep your hands on the controls.

## Supported versions

| Branch | Mod version | Game branch and build | Mod Loader |
|---|---|---|---|
| `main` | 0.7.2 | Public 0.2.0, `8bc760ee0dcf`, Steam 27535554 | 4.1.6 or compatible later version |
| `staging` (this branch) | 0.8.0-staging.2 | Staging5, `d92831bb5c11`, Steam 27700264 | 4.1.7 or compatible later version |

Windows x64, singleplayer cab view only. New game builds are not automatically supported. **Do not use the Public build on Staging5 or vice versa.** Multiplayer is not supported at present.

## Build and validation

Native Windows/MSVC is the preferred release build method. Previous MSVC CI builds for both supported branches were tested in-game by Peter. The updated release packages still require their own in-game and security checks before publication. GNU remains available as an alternative build and mock-test route. A clean scan does not guarantee safety.

## Features

- Yaw and pitch, physical forward/backward, vertical and sideways movement.
- Mouse-operated settings with live sliders, inversion and sensitivity per axis.
- Independent sideways movement, with a configurable deadzone.
- Sideways and upward limits default to 15 cm and are adjustable up to 40 cm. These are mathematical limits, not cab collision detection.
- Joystick button learning for toggle and recenter; two Thrustmaster SimTask FarmSticks have been tested.
- Normal camera restored when tracking is disabled.

## Requirements and installation

1. Install [Dirt Town Mod Loader](https://www.nexusmods.com/dirttown/mods/87) for your game build and the official [TrackIR software](https://www.trackir.com/downloads/), with TrackIR 5 hardware.
2. Close Dirt Town and back up your existing mod files outside its mods folder. Extract the matching release archive and copy `mods/trackir` into Dirt Town's `mods` directory. The folder must contain `dt_trackir.dll` and `mod.toml`. Remove previous duplicate TrackIR folders or ZIPs.
3. Start TrackIR and confirm that it sees your reflectors. Start Dirt Town and enter a stationary vehicle in singleplayer cab view.
4. Look straight ahead and use the controls below.

| Control | Default |
|---|---|
| Toggle tracking | Ctrl+Alt+T |
| Recenter | Ctrl+Alt+R |
| Settings | Ctrl+Alt+J |

Open settings and click **Learn** beside Toggle tracking or Recenter, then press an otherwise unused joystick button. Keyboard shortcuts remain available. Your settings are saved in `mod_configs/trackir.ini`. Keep this file when updating. Restart the game for mod updates; do not hot-reload this mod.

## Known limitations

- A different camera mod (including Benks' Overhead Camera) may reserve the same camera hook. The loader can refuse the TrackIR hook. In this beta the settings menu stays available, but camera tracking is disabled and Start Tracking is unavailable. Disable the conflicting mod and restart if you choose to test TrackIR separately. A shared loader camera event is being investigated.
- No roll axis, multiplayer support, or geometry-aware cab collision detection.
- A joystick button mapped in both the game and TrackIR may operate both; assign unused buttons.

## Build and inspect the source

See [BUILDING.md](BUILDING.md) for native Windows/MSVC and Linux GNU build instructions, [CHANGELOG.md](CHANGELOG.md) for release history, and [SECURITY.md](SECURITY.md) for security reports. Source is provided for inspection; no NaturalPoint binaries, SDK headers or sample projects are bundled. The official TrackIR runtime is loaded from the installed software on the player's PC.

## Credits and notices

Concept, feature design, iterative in-game testing and maintenance: Peter (sturag). Code and documentation developed with OpenAI ChatGPT; AI generated the majority of the mod code.

- [Dirt Town Mod Loader](https://github.com/veilednet/DirtTownModLoader) by veilednet / keemm4 (MIT).
- [Drone Cam](https://github.com/MattZepolStudio/dirttown-drone-cam) by MattZepolStudio (MIT), referenced for the camera layout.
- [Dear ImGui](https://github.com/ocornut/imgui) by Omar Cornut and contributors (MIT), including embedded font and STB notices in [licenses/](licenses/).

TrackIR is a product of NaturalPoint. This independent community mod is not endorsed or supported by NaturalPoint or the Dirt Town developers. Official TrackIR software and its terms are separate. See [TrackIR developer information](https://www.trackir.com/developers/) and [EULA](https://www.trackir.com/eula). Upstream license notices apply to their respective components; no blanket license for original mod code is asserted here. The author should confirm original-code permissions and applicable third-party terms before public distribution.
