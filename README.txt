DIRT TOWN TRACKIR SUPPORT | 0.8.0-staging.2
EXPERIMENTAL BETA - Windows x64, singleplayer only.

Supported game: Staging5 d92831bb5c11 (Steam build 27700264)
Required: Dirt Town Mod Loader 4.1.7 and official TrackIR 5 software/hardware.
Do not install this version on Public or older Staging5 builds.

INSTALL
1. Close Dirt Town completely. Back up saves, mods and mod_configs outside
   the game directory. Use a disposable staging test site.
2. Remove mods/trackir_probe and any previous TrackIR ZIP/folder from the
   active mods directory. Keep mod_configs/trackir.ini to preserve settings.
3. Copy the supplied mods/trackir folder into Dirt Town's mods directory.
4. Keep other camera-event mods disabled for this first test.
5. Start official TrackIR software and Dirt Town. Enter a stationary machine
   in singleplayer cab view. Enable head tracking with Ctrl+Alt+T.
6. Verify all five movement axes: yaw, pitch, forward/back, up/down,
   and sideways. Ctrl+Alt+R recenters; Ctrl+Alt+J opens the settings menu.
7. Test menu sliders and joystick bindings, toggle off, check that normal
   mouse camera control is restored. Close and restart to verify persistence.
8. Send the relevant trackir lines from mods/modloader.log and describe the
   behavior. Review logs before posting; they may contain diagnostic head
   pose samples, controller identifiers and paths.

IMPORTANT
The Staging5 camera call address and third argument layout were observed
in 24 read-only camera samples on this exact build. The GNU beta has since been tested by Peter in-game on this exact build. Stop if the
camera acts unexpectedly, exit the game and remove this beta. Do not
disable antivirus protection.

If another mod has caused the loader to reserve the camera call, the
tracking remains disabled (the loader's refusal is respected). Settings
can still be accessed with Ctrl+Alt+J, and pressing the toggle shows
a camera unavailable message. The shared-camera conflict is NOT fixed;
we are investigating a loader-supported solution.

Movement limits: sideways and up default 15 cm, adjustable 0-40 cm;
down default 15 cm, adjustable 0-20 cm. These are mathematical limits,
not collision detection against cab geometry. Head roll is not supported.
Do not hot-reload. Use singleplayer only.

CHANGES FROM v0.7.1
- Separate, exact-build Staging5 integration.
- Settings menu stays available when the camera hook is refused.
- Start tracking is disabled in the menu when the camera is unavailable.

VALIDATION
The GNU Windows x64 PE binary passed mock-host tests for camera restoration,
all movement axes, menu sliders, two joysticks, runtime failure fallback,
refused camera hook with settings saving and no camera writes, and rejection
of Public/unknown build IDs. Peter tested the GNU beta in the game on the exact Staging5 build.
Peter also confirmed the previous native MSVC CI build worked in-game.
Validate the updated release package before publication. Broader testing
remains pending.
The published stable release is unchanged. This beta is experimental.

PRIVACY / CREDITS
The mod reads tracking data locally, stores its settings locally, and has no
network client. Diagnostics may contain head-pose samples and controller
IDs. TrackIR software is installed separately and subject to its own terms:
https://www.trackir.com/developers/
https://www.trackir.com/eula
Independent community mod; not officially supported by NaturalPoint.
Concept and testing: Peter. Code and documentation developed with ChatGPT.
Loader by veilednet (MIT); camera layout reference: MattZepolStudio Drone Cam
(MIT); UI: Dear ImGui (MIT), with its embedded fonts and STB libraries.
See LICENSES for relevant upstream notices.
