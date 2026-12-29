DIRTTOWN TRACKIR v0.7.2 - ADJUSTABLE SIDEWAYS AND UPWARD LIMITS
Target: Dirt Town 0.2.0 / build 8bc760ee0dcf / Steam 27535554
Loader: veilednet Mod Loader 4.1.6. Windows x64, singleplayer only.

INSTALL / UPGRADE
1. Close Dirt Town and the standalone TrackIR probe.
2. Copy the supplied mods\trackir folder into
   C:\Program Files (x86)\Steam\steamapps\common\Dirt Town\mods\
   Replace the previous dt_trackir.dll and mod.toml. Do not retain both
   versions as separate DLLs/zips in the mods directory.
3. Start the official TrackIR 5 software and then Dirt Town.
4. Load a singleplayer site, enter a stationary machine, select cab view.
5. Look forward with the mouse, face the screen, and press Ctrl+Alt+T.
   Move your head gently left/right and up/down; then lean forward and back, raise/lower your head, and move physically left/right. Ctrl+Alt+R recenters
   your head relative to the game's current base view.
6. Press Ctrl+Alt+T to stop. Changing machine or losing focus also stops.
   After tracking loss, the offset fades out. To resume after changing
   machine or focus, press the toggle again while seated.
7. Test a mouse movement while enabled, recenter, and verify that the
   camera returns to the ordinary view after disabling. If anything is
   wrong, stop the test or exit the game, and remove mods\trackir.
8. Send mods\modloader.log (trackir-prefixed rows) and describe the
   movement directions, smoothness and whether the mouse still works.

IN-GAME SETTINGS (mouse window from v0.6)
Open the settings window with Ctrl+Alt+J inside a loaded site.
The old Ctrl+F8 shortcut and keyboard-only menu are no longer used.
The manifest uses a new "open settings" entry so legacy Ctrl+F8 values do
not override the new default. Existing sensitivities and joystick bindings
are preserved.

The window uses the loader's shared Dear ImGui context. It has mouse
sliders for all five sensitivities, both height limits and sideways limit/deadzone, invert
checkboxes, a sideways enable checkbox, a live tracking status, Start/Stop and Recenter buttons,
two joystick learning rows, Refresh controllers, Reset movement
settings, and Close. Dragging a slider applies its value immediately;
the loader saves the change after about 350 ms of inactivity or when
closing the window. Reset movement settings does not reset bindings.
The loader frees the mouse for the window and restores game mouse control
on close, loss of focus or leaving the site.

1. Open the window while the machine is stationary.
2. Click Learn beside Toggle tracking. Release, then press a button on
   either FarmStick. The window displays the device name and button.
3. Click Learn beside Recenter, and press a different joystick button.
4. Click Close or use Ctrl+Alt+J. Test the buttons. The original
   Ctrl+Alt+T and Ctrl+Alt+R still work.
   Choose otherwise unassigned buttons: the mod does not suppress stock
   game mappings, and a joystick input might also operate the machine.
5. Refresh controllers after reconnecting a stick. DirectInput game
   controllers are supported, up to 16 controllers / 128 button objects
   per controller. The instance GUID is used, not enumeration order.
   Rebinding may be necessary if Windows gives a device a new GUID.
   Axis motions and POV hats that are not button objects are not assignable.
   If a controller cannot be opened, keyboard controls remain available.

SETTINGS
The loader's mod_configs\trackir.ini may contain:
toggle test = Ctrl+Alt+T
recenter = Ctrl+Alt+R
yaw sensitivity = 65
pitch sensitivity = 65
invert yaw = false
invert pitch = false
z sensitivity = 150
invert z = false
y sensitivity = 100
y limit up cm = 15
y limit down cm = 15
invert y = false
x enabled = true
x sensitivity = 100
x limit cm = 15
x deadzone cm = 2
invert x = false
open settings = Ctrl+Alt+J
joystick toggle = none
joystick recenter = none

Sensitivity is a percentage of the profile-shaped TrackIR angle. Use
0-200 (integer); 0 disables the respective axis. If an axis moves in the
wrong direction set its invert flag to true. Close the game before editing;
settings are read when toggling tracking on. The menu updates them live.
Defaults are used when missing.
Z sensitivity scales the physical fore/aft pose. 150 = 1.5x. The lean is
horizontal along the base camera heading, capped at 30 cm forward and
20 cm backward. Y controls camera height: default 15 cm up / 15 cm down.
The hard configurable bounds are 0-40 cm up and 0-20 cm down.
NEW IN v0.7.0: SIDEWAYS HEAD POSITION (X)
TrackIR's X position channel is independent from head yaw. Turning the
head does not by itself generate lateral camera displacement. If your
tracker reports some incidental X motion during rotation, the default
2 cm deadzone absorbs small movements; you can adjust it from 0 to 5 cm.
Sensitivity is 100% by default (0-200%) and the left/right displacement
default cap is 15 cm (0-40 cm). The deadzone is subtracted continuously rather
than jumping at the threshold. Invert X reverses the direction. Uncheck
Enable sideways movement to disable this axis instantly without affecting
yaw, pitch, forward/back or height. A 0% gain or 0 cm cap also disables X.
The menu updates these settings live; all previous settings and bindings
are preserved. Recenter calibrates the current X position as well.
X is relative to the original game camera heading, not the tracked head
yaw. If sideways motion is missing, verify that X is enabled in the
official TrackIR profile. Reported translation values are profile-shaped.

Combined X/Y/Z motion is restricted to an ellipsoidal envelope around
the normal camera. FOV and roll are unchanged. Roll is not implemented.
The envelope is not a collision check against actual cab geometry, and
no guarantee of clipping-free movement in every cab is possible. Reduce
the respective limit/sensitivity if clipping occurs; always use cab view.

VALIDATION / LIMITATIONS
v0.1 was run successfully by Peter in the live game: 82 camera samples
confirmed arg3 layout and proximity, arg4 invalid, 2344 valid SDK frames.
v0.2 yaw/pitch was confirmed working well by Peter in the live game.
v0.3 fore/aft Z was confirmed working by Peter in the live game.
v0.4 vertical Y and the combined Y/Z envelope were confirmed by Peter.
v0.6.2 mouse menu was confirmed working by Peter in the live game.
v0.5 adds an in-game card menu and nonexclusive foreground DirectInput 8.
Before each original camera update, it restores the prior offset only if
the same camera still contains exactly the angles we wrote. The original
camera update remains authoritative. It validates camera proximity to
the machine, checks for an ambiguous camera structure and refuses
writes outside supported builds. Cab position proximity is a conservative
heuristic, not a fully verified first-person-mode detector. Use cab view.
Do not hot-reload; restart the game instead. No world/vehicle/save edits.
The supplied binary is cross-built with GNU PE and the Microsoft x64 ABI.
An executable mock-host test passed: 541 camera calls, 501 valid tracking
frames. Verified unchanged yaw/pitch and Z behavior with neutral Y,
10 cm up/15 cm down clamps, combined ellipse, no accumulated offsets,
and full restoration after loss/disable. FOV and roll unchanged.
v0.6 adds the actual mouse-operated Dear ImGui window. The exact PE
DLL was mapped into the Linux mock host. It passed the previous 541
camera-call regression, initialized the bundled GUI in a headless ImGui
context, rendered the window, and received simulated mouse clicks for Learn
on both joystick rows, a sensitivity slider, and Close. It validated two
independent controller bindings, save on slider change, mouse claim/release
and persisted bindings after restart. Peter confirmed both FarmStick devices and the corrected v0.6.2 menu. The test uses a mock Windows CRT/import layer
and a context made by the same compiled ImGui, not the game's MSVC context.
v0.6.0 failed to load on Peter's Windows system (loader error 127).
v0.6.1 removes every static CRT import. It resolves the limited GUI-only
Windows CRT functions on demand and uses local memory/string and float
math adapters, with double math functions resolved from system UCRT or
MSVCRT. It uses the same static Win32 imports as the live-tested v0.5 DLL.
The PE mock tests also simulate missing runtime exports, verifying that
the GUI safely refuses to open and camera/joystick functionality continues.
Peter confirmed v0.6.1 loaded and both FarmStick devices (33 buttons each)
were recognized; the GUI could not open because it queried a nonexistent
__stdio_common_vsnprintf export. v0.6.2 resolves the actual exported
__stdio_common_vsprintf and falls back to _vsnprintf + _vscprintf if needed.
The PE mock host tests both formatting backends and missing-export handling.
v0.7.0 passed 1,634 camera calls testing independent X movement: both yaw
extremes with neutral X produced zero X/Z offset, 2 cm deadzone and
continuous onset, 15 cm left/right clamp, combined 3D ellipsoid, recenter,
invalid X handling, lost-tracker fade, inverted X at a rotated base heading,
off checkbox and zero gain. It also passed the full previous 541-call
regression and actual-PE headless UI tests for all three new sliders and
the enable checkbox. v0.7.0 was confirmed working by Peter in the live game.
v0.7.1 increases the X and upward Y limits to 40 cm, with 15 cm defaults.
Existing settings are preserved. The limits are adjustable live in the menu
or in trackir.ini while the game is closed. The actual PE passed the full
regression, new 40 cm position and combined-envelope tests, and mouse tests
for both extended sliders (40 cm). v0.7.1 was tested in the live game. The larger offsets can clip cab geometry; they are not collision tests.
Opening the menu writes runtime and first-frame status to modloader.log.
The GNU PE build uses the Microsoft x64 ABI and MS-compatible bitfields;
it has no Windows SEH unwind table.
MSVC is the preferred release build method. The previous MSVC CI build
was tested successfully by Peter; validate the updated release package.
GNU remains available for cross-builds and regression tests.

SOURCES / LICENSES
src/trackir.c, joystick.h, settings_menu.h, menu_ui.cpp, menu_ui.h, gnu_crt.c: original implementation.
third_party/imgui-1.92.9-docking: Dear ImGui 1.92.9 docking, MIT (LICENSE.txt).
include/imconfig_game.h: Mod Loader SDK configuration (MIT).
include/modloader.h: DirtTownModLoader, MIT, copyright 2026 veilednet.
licenses/: upstream notices for Mod Loader and Drone Cam.
Camera call address: Mod Loader source kit.cpp, exact game build 8bc760ee0dcf.
Camera layout reference: Drone Cam source, and verified v0.1 runtime log.
TrackIR interface based on user-supplied NaturalPoint SDK 2.0. No TrackIR
SDK source or binaries redistributed. Developer profile ID 1000 is
for SDK development/testing, not a registered public game title.
